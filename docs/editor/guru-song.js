// SPDX-License-Identifier: GPL-3.0-only
// Guru-600 editor: the SONG page (1.8): each track's list of 16 entries (A..P), each naming a pattern of the pool
// (001..126), a rest or nothing, with its REPS (1x..16x) or CHAIN (on into the next); the entry each track is on, the one
// staged to come in while playing; SONG OFF / ON / ONCE (PLAY / STOP: the editor's own, at the top). The FM-1's SONG command (33): ops 8 GET, 9 ENTRY,
// 10 LAUNCH, 11 SONG, 12 EDIT (NEW COPY CLEAR); 6 PLAY, 7 STOP. A FM-1 before 1.8 answers none of 8..12: the page says so.
"use strict";

const NENT = 16, NPAT = 126, ENT_REST = 127, REPS_CHAIN = 16;   // (1.8: 126 patterns in the pool, a rest 127)
const TRKC = ["var(--osc)", "var(--lfo)", "var(--env)", "var(--pm)", "var(--vce)", "var(--fx)"];   // (1.10: T5 green, T6 blue)
const SONGS = ["OFF", "ON", "ONCE"];
let lists = mockLists();   // the mockup's while no FM-1 is there
let lsSel = { t: 0, e: 0 }, lsOld = false;

function mockLists() {
  const pat = [[7, 12, ENT_REST, 7], [3, 4], [0, 21], [9], [30, 31], [40]].map((r) => [...r, ...Array(NENT - r.length).fill(0)]);
  const reps = [[1, 0, 0, 0], [REPS_CHAIN, 3], [0, 0], [0], [2, 2], [0]].map((r) => [...r, ...Array(NENT - r.length).fill(0)]);
  const used = Array(NPAT).fill(false); [3, 4, 7, 9, 12, 21, 30, 31, 40].forEach((n) => (used[n - 1] = true));
  return { song: 1, launch: 0, cur: [1, 0, 1, 0, 0, 0], staged: [16, 16, 16, 16, 16, 16], pat, reps, used };
}

(function buildSong() {
  const sec = h("div", "sec"); sec.id = "songsec"; sec.dataset.page = "song"; sec.style.setProperty("--c", "var(--snd)");
  sec.innerHTML = `<div class="ttl">LISTS</div><div class="bd"><div id="songtab"></div></div>`;
  abs(sec, 12, 155, 1314, 773);
  const col = h("div", "sec"); col.id = "songcol"; col.dataset.page = "song"; col.style.setProperty("--c", "var(--snd)");
  col.innerHTML = `<div class="ttl">SONG</div>` +
    `<div class="songmode">${SONGS.map((t, i) => `<div class="btn" data-m="${i}">${t}</div>`).join("")}</div>` +
    `<div class="songst"><div id="sg-ent">T1 · A</div><div id="sg-pat">–</div></div>` +
    `<div class="songpick"><select id="sg-sel"></select></div>` +
    `<div class="songreps"><div class="btn" data-r="-1">◀</div><div id="sg-reps">1×</div><div class="btn" data-r="1">▶</div></div>` +
    `<div class="songops">${["GO HERE", "NEW", "COPY", "CLEAR"].map((t, i) => `<div class="btn" data-op="${i}">${t}</div>`).join("")}</div>` +
    `<div class="hint" id="sg-hint"></div>`;
  abs(col, 1322, 155, 1524, 773);
  for (const e of stage.querySelectorAll('[data-page="song"]')) e.style.display = "none";
  document.head.insertAdjacentHTML("beforeend", `<style>
#songtab { display: grid; grid-template-columns: 56px repeat(${NENT}, 1fr); grid-template-rows: 26px repeat(6, 1fr); gap: 6px; height: 100%; }
#songtab .lh { display: flex; align-items: center; justify-content: center; font: 600 16px/1 "Barlow C"; color: var(--cream); }
#songtab .lh.sel { color: var(--sel); }
#songtab .tn { display: flex; align-items: center; justify-content: center; font: 700 66px/1 "Barlow C"; color: var(--tc); text-shadow: 0 0 12px color-mix(in srgb, var(--tc) 80%, transparent); }   /* (Marc 9/12: the digit alone, no frame) */
#songtab .ce { position: relative; border-radius: 4px; background: #161616; border: 1.5px solid #262626; display: flex; flex-direction: column;
  align-items: center; justify-content: center; font: 700 20px/1 "Barlow C"; color: var(--cream); cursor: pointer; box-sizing: border-box; }
#songtab .ce.empty { color: #3a3832; background: #0b0b0b; border-color: #1a1a1a; }
#songtab .ce.on { background: var(--tc); color: #000; border-color: var(--tc); }
#songtab .ce.staged { box-shadow: inset 0 0 0 2px var(--tc); }
#songtab .ce.sel { outline: 2px solid var(--sel); outline-offset: 1px; }
#songtab .ce .rp { font: 600 13px/1 "Barlow C"; opacity: .8; margin-top: 3px; }
#songtab .ce.chain::after { content: ""; position: absolute; right: -8px; top: 50%; width: 10px; height: 4px; margin-top: -2px; background: var(--cream); opacity: .6; }
#songcol { display: flex; flex-direction: column; gap: 10px; }
#songcol .songmode, #songcol .songops, #songcol .songreps { display: flex; gap: 6px; justify-content: center; flex-wrap: wrap; padding: 0 8px; }
#songcol .songmode { flex-wrap: nowrap; padding: 14px 8px 0; }   /* (Marc 9/12: OFF ON ONCE on one line, the same width each, the column's whole width) */
#songcol .songmode .btn { flex: 1 1 0; min-width: 0; height: 34px; font-size: 17px; }
#songcol .songmode .btn.on { background: var(--sel); color: #000; }
#songcol .songst { text-align: center; font: 600 18px/1.3 "Barlow C"; color: var(--cream); }
#songcol .songpick { display: flex; justify-content: center; }
#songcol .songpick select { width: 170px; font: 600 17px "Barlow C"; background: #111; color: var(--cream); border: 1px solid #333; border-radius: 4px; padding: 4px; }
#songcol .songreps #sg-reps { min-width: 64px; text-align: center; font: 700 20px/34px "Barlow C"; color: var(--cream); }
#songcol .hint { text-align: center; font: 500 14px/1.3 "Barlow C"; color: #8a877f; padding: 0 8px; }
</style>`);
})();

const songTab = document.getElementById("songtab");
const patTxt = (p) => (p >= 1 && p <= NPAT ? String(p).padStart(2, "0") : p === ENT_REST ? "–" : "·");
function drawSong() {
  const L = lists;
  let html = `<div></div>`;
  const nt = Math.min(ntrk, L.pat.length);   // (1.10: six tracks; four on a FM-1 before 1.10)
  if (lsSel.t >= nt) lsSel = { t: 0, e: lsSel.e };
  const t0 = lsSel.t, e0 = lsSel.e;
  songTab.style.gridTemplateRows = `26px repeat(${nt}, 1fr)`;
  for (let e = 0; e < NENT; e++) html += `<div class="lh${e === e0 ? " sel" : ""}">${String.fromCharCode(65 + e)}</div>`;
  for (let t = 0; t < nt; t++) {
    html += `<div class="tn" style="--tc:${TRKC[t]}">${t + 1}</div>`;   // (Marc 9/12: as the PROJECTS page's A..D: the digit in the track's colour, outlined)
    for (let e = 0; e < NENT; e++) {
      const p = L.pat[t][e], r = L.reps[t][e], cls = ["ce"];
      if (!p) cls.push("empty");
      if (L.cur[t] === e) cls.push("on");
      if (L.staged[t] === e) cls.push("staged");
      if (t === t0 && e === e0) cls.push("sel");
      if (p && r >= REPS_CHAIN && e + 1 < NENT) cls.push("chain");
      const rp = p && r < REPS_CHAIN && r ? `<span class="rp">×${r + 1}</span>` : "";
      html += `<div class="${cls.join(" ")}" data-t="${t}" data-e="${e}" style="--tc:${TRKC[t]}">${patTxt(p)}${rp}</div>`;
    }
  }
  songTab.innerHTML = html;
  const p = L.pat[t0][e0], r = L.reps[t0][e0];
  document.getElementById("sg-ent").textContent = `T${t0 + 1} · ${String.fromCharCode(65 + e0)}`;
  document.getElementById("sg-pat").textContent = p >= 1 && p <= NPAT ? `PATTERN ${patTxt(p)}` : p === ENT_REST ? "REST" : "EMPTY";
  document.getElementById("sg-reps").textContent = !p ? "–" : r >= REPS_CHAIN ? "CHAIN" : `${r + 1}×`;
  const sel = document.getElementById("sg-sel");
  let opts = `<option value="0"${!p ? " selected" : ""}>EMPTY</option><option value="${ENT_REST}"${p === ENT_REST ? " selected" : ""}>REST</option>`;
  for (let n = 1; n <= NPAT; n++) if (L.used[n - 1]) opts += `<option value="${n}"${p === n ? " selected" : ""}>PATTERN ${patTxt(n)}</option>`;
  sel.innerHTML = opts;
  document.querySelectorAll("#songcol .songmode .btn").forEach((b) => b.classList.toggle("on", +b.dataset.m === L.song));
  document.getElementById("sg-hint").textContent = lsOld ? tx("songold") : tx("songhint");
}
songTab.addEventListener("pointerdown", (ev) => {
  const c = ev.target.closest(".ce"); if (!c) return;
  lsSel = { t: +c.dataset.t, e: +c.dataset.e };
  drawSong();
});
songTab.addEventListener("dblclick", (ev) => {   // a double click: the track goes there
  const c = ev.target.closest(".ce"); if (!c) return;
  lsAsk([10, +c.dataset.t, +c.dataset.e]);
});
document.getElementById("sg-sel").addEventListener("change", (ev) => {
  const { t, e } = lsSel, pat = +ev.target.value;
  lsAsk([9, t, e, pat, lists.reps[t][e] > REPS_CHAIN ? 0 : lists.reps[t][e]]);
});
document.querySelectorAll("#songcol .songreps .btn").forEach((b) => b.addEventListener("click", () => {
  const { t, e } = lsSel, p = lists.pat[t][e]; if (!p) return;
  let r = lists.reps[t][e] >= REPS_CHAIN ? -1 : lists.reps[t][e];
  r = Math.max(e + 1 < NENT ? -1 : 0, Math.min(15, r + +b.dataset.r));
  lsAsk([9, t, e, p, r < 0 ? REPS_CHAIN : r]);
}));
document.querySelectorAll("#songcol .songmode .btn").forEach((b) => b.addEventListener("click", () => lsAsk([11, +b.dataset.m])));
document.querySelectorAll("#songcol .songops .btn").forEach((b) => b.addEventListener("click", async () => {
  const { t, e } = lsSel, op = +b.dataset.op;
  if (op === 0) return lsAsk([10, t, e]);
  if (op === 3 && (!lists.pat[t][e] || !await uiConfirm(tx("songclr")))) return;
  lsAsk([13, t, e, op - 1]);   // (13: 0 NEW, 1 COPY, 2 CLEAR)
}));
// (1.8, Marc 9/12) no PLAY / STOP on this page: the editor's own, at the top, do the same

/* ------------------------------------------------------------------------------------ the FM-1 --- */
// 8..13's reply: op, rc, SONG, LAUNCH, NT x (entry, staged, pattern), NT x 16 x (pat, reps), 18 x 7 bits of the pool's
// patterns; NT the FM-1's tracks (1.10: 6; 1.8, 1.9: 4), from the reply's length
function lsReply(a) {
  let i = 4;
  const nt = Math.max(1, Math.round((a.length - 4 - Math.ceil(NPAT / 7)) / (3 + 2 * NENT)));
  const cur = [], staged = [], pat = Array.from({ length: nt }, () => []), reps = Array.from({ length: nt }, () => []), used = [];
  for (let t = 0; t < nt; t++) { cur.push(a[i]); staged.push(a[i + 1]); i += 3; }
  for (let t = 0; t < nt; t++) for (let e = 0; e < NENT; e++) { pat[t].push(a[i]); reps[t].push(a[i + 1]); i += 2; }
  for (let k = 0; k < Math.ceil(NPAT / 7); k++) for (let b = 0; b < 7 && k * 7 + b < NPAT; b++) used.push(!!((a[i + k] >> b) & 1));
  lists = { song: a[2], launch: a[3], cur, staged, pat, reps, used };
  return a[1];
}
const LS_RC = { 1: "songfull", 2: "songstop", 3: "songnone" };
let lsBusy = null;
function lsAsk(args, transport) {   // one request at a time, then the state again
  if (!dev) return toast(tx("offline"));
  if (lsOld) return toast(tx("songold"));
  lsBusy = (lsBusy || Promise.resolve()).then(async () => {
    if (transport && args[0] === 7) await stopSure();   // (1.8: STOP made sure, over Wi-Fi too: guru-app.js)
    else if (transport) await dev.link.ask(false, 33, args, (r) => r[0] === args[0]);
    const rc = transport ? 0 : lsReply(await dev.link.ask(false, 33, args, (r) => r[0] === args[0]));
    if (rc && args[0] !== 10) toast(tx(LS_RC[rc] || "songbad"));
    else if (rc === 1) toast(tx("songfull"));
    if (transport) lsReply(await dev.link.ask(false, 33, [8], (r) => r[0] === 8));
    drawSong();
  }).catch(() => toast(tx("noreply")));
}
async function songRead() {
  if (!dev) return;
  try { lsReply(await dev.link.ask(false, 33, [8], (r) => r[0] === 8)); lsOld = false; }
  catch (e) { lsOld = true; }   // (a FM-1 before 1.8: no lists)
  drawSong();
}
let songPoll = 0;
pageOpen.song = () => {
  drawSong();
  clearInterval(songPoll);
  if (dev) { songRead(); songPoll = setInterval(() => {   // (the poll: quiet; a FM-1 that stops answering is the WATCH's to tell)
    if (page !== "song" || !dev || lsOld) return clearInterval(songPoll);
    dev.link.ask(false, 33, [8], (r) => r[0] === 8).then((a) => { lsReply(a); drawSong(); }).catch(() => {});
  }, 500); }
};

Object.assign(TX.en, { songclr: "Clear this entry? Its pattern goes too when nothing else uses it.", songbad: "The FM-1 refused this.",
  songfull: "Patterns full: clear some first.", songstop: "Stop the FM-1 to do this.", songnone: "Nothing to do on this entry.",
  songhint: "Click an entry, double-click to send the track there.", songold: "Update the FM-1 to Guru-600 1.8 for the lists." });
Object.assign(TX.fr, { songclr: "Vider cette entrée ? Son pattern part aussi si rien d'autre ne l'utilise.", songbad: "Le FM-1 a refusé.",
  songfull: "Patterns pleins : videz-en d'abord.", songstop: "Arrêtez le FM-1 pour faire cela.", songnone: "Rien à faire sur cette entrée.",
  songhint: "Cliquez une entrée, double-cliquez pour y envoyer la piste.", songold: "Mettez le FM-1 à jour en Guru-600 1.8 pour les listes." });

// (Marc 10/12/2026) SEQUENCER says which pattern it writes: its first section's title is the pattern (its steps, LEN, DIV,
// SWING, GATE, QUANTIZE and automation are the pattern's), the selected track's entry's, in the track's colour (as its row
// on SONG); a new one until the FM-1 gives it its number (at STOP). A FM-1 before 1.8 (no lists): SEQUENCE as before
document.head.insertAdjacentHTML("beforeend", "<style>#sq.pt > .ttl { font-size: 0; } #sqpat { position: absolute; top: 0; left: 0; padding: 3px 0 0 10px; height: 31px; font: 400 21px/34px \"Guru600\"; letter-spacing: .03em; -webkit-text-stroke: .6px currentColor; paint-order: stroke fill; color: var(--c); pointer-events: none; white-space: nowrap; } #sqpat b { font-weight: 400; color: var(--tc); -webkit-text-stroke: 1.5px currentColor; text-shadow: 0 0 8px color-mix(in srgb, var(--tc) 55%, transparent); } #sqpat i { display: inline-block; width: 0; height: 0; border-top: 6px solid transparent; border-bottom: 6px solid transparent; border-left: 10px solid var(--c); margin: 0 9px 0 8px; vertical-align: 1px; }</style>");   /* (Marc 10/12: PATTERN in white, a white triangle towards its number, the number in the track's colour, bold) */
const sqPatEl = h("div", "", ""); sqPatEl.id = "sqpat"; document.getElementById("sq").appendChild(sqPatEl);
// (Marc 10/12) a click on the title: the patterns of the pool, and NEW; the one chosen goes on the entry the track is on
// (SONG's case changes with it; the pattern it held stays in the pool), its steps read again. Stopped: at once; playing:
// at the LAUNCH moment. An invisible list over the title, the system's own menu.
document.head.insertAdjacentHTML("beforeend", "<style>#sqsel { position: absolute; top: 0; left: 0; width: 240px; height: 34px; opacity: 0; cursor: pointer; }</style>");   /* (Marc 10/12: no underline on hover) */
const sqSel = document.createElement("select"); sqSel.id = "sqsel"; document.getElementById("sq").appendChild(sqSel);
function sqSelFill() {
  if (document.activeElement === sqSel) return;   // (open: left as it is)
  const t = track, e = lists.cur[t], p = e < NENT ? lists.pat[t][e] : 0;
  let o = `<option value="200"${p >= 1 && p <= NPAT ? "" : " selected"}>${tx("sqnew")}</option>`;
  for (let n = 1; n <= NPAT; n++) if (lists.used[n - 1] || n === p) o += `<option value="${n}"${n === p ? " selected" : ""}>PATTERN ${patTxt(n)}</option>`;
  sqSel.innerHTML = o;
}
sqSel.addEventListener("pointerdown", sqSelFill);
sqSel.addEventListener("change", async () => {
  const t = track, e = lists.cur[t], v = +sqSel.value;
  sqSel.blur();
  if (!dev) { toast(tx("offline")); seqPatShow(); return; }
  if (e >= NENT) return seqPatShow();
  lsAsk(v === 200 ? [13, t, e, 0] : [9, t, e, v, lists.reps[t][e] > REPS_CHAIN ? 0 : lists.reps[t][e]]);   // (as SONG's NEW button / its list)
  try { await lsBusy; } catch (x) {}
  seqPatShow();
  if (page === "seq") seqOpen0();                      // (its steps, LEN .. read again: the pattern now there)
});
function seqPatShow() {
  const t = track, e = lists.cur[t], p = e < NENT ? lists.pat[t][e] : 0;
  sqPatEl.style.setProperty("--tc", TRKC[t]);
  document.getElementById("sq").classList.toggle("pt", !lsOld);
  sqSel.style.display = lsOld ? "none" : ""; sqSelFill();
  sqPatEl.innerHTML = lsOld ? "" : p >= 1 && p <= NPAT ? `PATTERN<i></i><b>${patTxt(p)}</b>` : p === ENT_REST ? tx("sqrest") : tx("sqnew");
}
let seqPatPoll = 0;
const seqOpen0 = pageOpen.seq;
pageOpen.seq = () => {
  seqOpen0(); seqPatShow();
  clearInterval(seqPatPoll);
  if (dev) { songRead().then(seqPatShow); seqPatPoll = setInterval(() => {   // (the track moves through its list while playing)
    if (page !== "seq" || !dev || lsOld) return clearInterval(seqPatPoll);
    dev.link.ask(false, 33, [8], (r) => r[0] === 8).then((a) => { lsReply(a); seqPatShow(); }).catch(() => {});
  }, 1000); }
};
const showTrack0 = showTrack;
showTrack = function () { showTrack0.apply(this, arguments); seqPatShow(); };   // (another track: its pattern)
Object.assign(TX.en, { sqnew: "NEW PATTERN", sqrest: "REST" });
Object.assign(TX.fr, { sqnew: "NOUVEAU PATTERN", sqrest: "SILENCE" });
seqPatShow();
