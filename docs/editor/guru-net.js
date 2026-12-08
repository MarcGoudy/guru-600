// SPDX-License-Identifier: GPL-3.0-only
// Guru-600 editor (1.7): the FM-1's Wi-Fi and Ableton Link, from SETTINGS > SYSTEM > WI-FI. The FM-1 has no keyboard
// for a network's name and password: they are typed here and go down the USB cable (firmware radio_guru.c nw_frame,
// F0 7D 4E 57 cmd .. F7): 1 join (SSID 0 PASSWORD 0), 2 forget the networks kept, 3 the hotspot's password, 4 the
// status, 5 the mode (0 OFF, 1 JOIN, 2 HOTSPOT). Each answer: cmd, 0 done / 1 refused, then three lines of status.
// The FM-1 keeps the WPA2 key made from the password, never the password itself.
"use strict";

const NW = [0x7D, 0x4E, 0x57];
document.head.insertAdjacentHTML("beforeend", "<style>" +
  "#netdlg { position: fixed; inset: 0; z-index: 1900; display: none; align-items: center; justify-content: center; background: rgba(0,0,0,.62); }" +
  "#netdlg.on { display: flex; }" +
  "#netdlg .box { width: min(540px, 92vw); max-height: 92vh; overflow-y: auto; box-sizing: border-box; background: #0b0b0b; border: 2px solid var(--cream, #EDEBE6); border-radius: 10px; padding: 16px 20px;" +
  " box-shadow: 0 10px 40px rgba(0,0,0,.8); color: #EDEBE6; font: 600 18px/1.35 'Barlow C', sans-serif; }" +
  "#netdlg h3 { margin: 0 0 8px; font-size: 20px; letter-spacing: .04em; }" +
  "#netdlg .st { min-height: 2.8em; margin-bottom: 10px; padding: 8px 12px; border: 1px solid #5a574f; border-radius: 6px; color: #f2f0ea; white-space: pre-line; }" +
  "#netdlg .row { display: grid; grid-template-columns: 120px 1fr; align-items: center; gap: 8px; margin-bottom: 8px; }" +
  "#netdlg .modes { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }" +
  "#netdlg input { width: 100%; box-sizing: border-box; height: 38px; padding: 0 10px; background: #000; color: #fff;" +
  " border: 2px solid #8f8b80; border-radius: 6px; font: 600 18px 'Barlow C', sans-serif; outline: none; }" +
  "#netdlg input:focus { border-color: var(--cream, #EDEBE6); }" +
  "#netdlg .btn { height: 38px; font-size: 17px; padding: 0 12px; }" +
  "#netdlg .btn.on { background: var(--cream, #EDEBE6); color: #000; }" +
  "#netdlg .hint { font-size: 15px; line-height: 1.35; color: #d2cec4; margin: 2px 0 8px; }" +
  "#netdlg .bts { display: flex; justify-content: space-between; gap: 10px; margin-top: 10px; }" +
  "#netdlg .bts .btn { flex: 1; }" +
  "#netdlg .row.sc { grid-template-columns: 120px 1fr auto; } #netdlg .scan { min-width: 96px; }" +
  "#netdlg .nets { margin: -2px 0 10px 128px; max-height: 168px; overflow-y: auto; border: 1px solid #45433d; border-radius: 6px; font-size: 16px; }" +
  "#netdlg .net { display: grid; grid-template-columns: 1fr auto auto; gap: 10px; padding: 5px 10px; cursor: pointer; }" +
  "#netdlg .net:hover { background: #22211e; } #netdlg .net.no { color: #a8a499; cursor: default; } #netdlg .net .sig { letter-spacing: -1px; color: #9be38f; }" +
  "#netdlg .nets .msg { padding: 6px 10px; color: #d2cec4; }" +
  "#netdlg .pw { position: relative; } #netdlg .pw input { padding-right: 44px; }" +
  "#netdlg .eye { position: absolute; right: 6px; top: 50%; transform: translateY(-50%); width: 32px; height: 28px; display: flex;" +
  " align-items: center; justify-content: center; cursor: pointer; opacity: .65; } #netdlg .eye:hover { opacity: 1; }" +
  "#netdlg .eye svg { width: 22px; height: 22px; fill: none; stroke: #EDEBE6; stroke-width: 2; }" +
  "#netdlg .prog { margin: -4px 0 12px; } #netdlg .prog .lab { font-size: 16px; margin-bottom: 5px; }" +
  "#netdlg .prog .bar { height: 8px; border-radius: 4px; background: #2a2925; overflow: hidden; }" +
  "#netdlg .prog .bar i { display: block; height: 100%; width: 0; border-radius: 4px; background: #3a8fd9; transition: width .6s; }" +
  "#netdlg .prog.run .bar i { background: repeating-linear-gradient(45deg, #3a8fd9 0 10px, #5aa7ea 10px 20px); background-size: 28px 28px;" +
  " animation: netmove .8s linear infinite; } @keyframes netmove { to { background-position: 28px 0; } }" +
  "#netdlg .prog.ok .bar i { background: #2e9e5b; } #netdlg .prog.ok .lab { color: #7fd99d; }" +
  "#netdlg .prog.ko .bar i { background: #d65440; } #netdlg .prog.ko .lab { color: #f08a78; }</style>");
const netEl = document.createElement("div"); netEl.id = "netdlg";
netEl.innerHTML = `<div class="box"><h3>WI-FI &amp; LINK</h3><div class="st"></div><div class="prog" hidden><div class="lab"></div><div class="bar"><i></i></div></div>
  <div class="row"><div data-n="mode"></div><div class="modes"><div class="btn" data-m="0">OFF</div><div class="btn" data-m="1">JOIN</div><div class="btn" data-m="2">HOTSPOT</div></div></div>
  <div class="row sc"><div data-n="ssid"></div><input class="ssid" spellcheck="false" autocomplete="off" maxlength="32"><div class="btn scan"></div></div>
  <div class="nets" hidden></div>
  <div class="row"><div data-n="pass"></div><div class="pw"><input class="pass" type="password" spellcheck="false" autocomplete="off" maxlength="63"><div class="eye"></div></div></div>
  <div class="hint" data-n="hint"></div>
  <div class="bts"><div class="btn forget"></div><div class="btn join"></div><div class="btn close"></div></div></div>`;
document.body.appendChild(netEl);

// one network request at a time, answered by the frame with the same cmd (guru-link.js Link only knows FL and G6)
let netWait = null, netTimer = null;
function netRx(data) {
  if (data.length < 7 || data[0] !== 0xF0 || data[1] !== NW[0] || data[2] !== NW[1] || data[3] !== NW[2]) return false;
  const w = netWait; if (!w || data[4] !== w.cmd) return true;
  netWait = null; clearTimeout(w.t);
  const a = Array.from(data.slice(5, -1)), lines = [];
  let s = ""; for (const b of a.slice(1)) { if (b) s += String.fromCharCode(b); else { lines.push(s); s = ""; } }
  w.ok({ refused: a[0] === 1, lines, raw: a });
  return true;
}
function netAsk(cmd, args = [], timeout = 2500) {
  if (!dev) return Promise.reject(new Error("offline"));
  return new Promise((ok, ko) => {
    if (netWait) { clearTimeout(netWait.t); netWait.ko(new Error("again")); }
    netWait = { cmd, ok, ko, t: setTimeout(() => { netWait = null; ko(new Error("timeout")); }, timeout) };
    dev.link.out.send([0xF0, ...NW, cmd, ...args, 0xF7]);
  });
}
const ascii = (s) => Array.from(s, (c) => c.charCodeAt(0) & 0x7F);
const EYE_ON = '<svg viewBox="0 0 24 24"><path d="M1 12s4-7 11-7 11 7 11 7-4 7-11 7S1 12 1 12z"/><circle cx="12" cy="12" r="3"/></svg>';
const EYE_OFF = '<svg viewBox="0 0 24 24"><path d="M1 12s4-7 11-7 11 7 11 7-4 7-11 7S1 12 1 12z"/><circle cx="12" cy="12" r="3"/><path d="M3 3l18 18"/></svg>';
function netEye(show) {                                      // (the password readable while it is typed, to check it)
  netEl.querySelector(".pass").type = show ? "text" : "password";
  const e = netEl.querySelector(".eye"); e.innerHTML = show ? EYE_OFF : EYE_ON; e.title = tx(show ? "net_hide" : "net_show");
}
// (1.7) a join under way: what the FM-1 is doing, from its status (looking for the network, joining, joined, or not)
let netJoin = null;                                          // {ssid, t0}
function netProgress(L) {
  const p = netEl.querySelector(".prog");
  if (!netJoin) { p.hidden = true; return; }
  const a = L[0] || "", secs = (Date.now() - netJoin.t0) / 1000, n = netJoin.ssid;
  let k = "run", w = Math.min(30, 8 + secs), lab = tx("net_p_search").replace("%s", n);
  if (/^JOINED /.test(a)) { k = "ok"; w = 100; lab = tx("net_p_ok").replace("%s", (L[1] || "").trim()); }
  else if (/^JOINING /.test(a)) { w = Math.min(92, 40 + secs); lab = tx("net_p_join").replace("%s", n); }
  else if (/^NOT JOINED/.test(a)) { k = "ko"; w = 100; lab = tx("net_p_fail").replace("%s", L[1] || ""); }
  if (k === "run" && secs > 90) lab += " " + tx("net_p_slow");
  p.hidden = false; p.className = "prog " + k;
  p.querySelector(".lab").textContent = lab; p.querySelector(".bar i").style.width = w + "%";
  if (k !== "run") { netJoin = null; clearInterval(netTimer); netTimer = setInterval(netStatus, 2000); }
}
function netShow(r) {
  const L = r.lines.filter(Boolean);
  netProgress(L);
  // (the firmware's own diagnostics after the first words of a line: kept off the editor's screen)
  netEl.querySelector(".st").textContent = L.map((x) => x.replace(/ \| .*$/, "")).join("\n") || "—";
  const m = /^HOTSPOT/.test(L[0] || "") ? 2 : /^WIFI OFF/.test(L[0] || "") ? 0 : 1;
  netEl.querySelectorAll(".modes .btn").forEach((b) => b.classList.toggle("on", +b.dataset.m === m));
}
// (1.7) the networks the FM-1 hears (it scans: a browser cannot), strongest first: 7 answers the scans done, then
// each one's name 0, -dBm, its security (0 not joinable: WPA3 only, enterprise; 1 WPA2; 2 open)
let netBusy = false;
function netParse(a) {
  const out = [];
  for (let i = 1; i < a.length;) {
    let s = ""; while (i < a.length && a[i]) s += String.fromCharCode(a[i++]);
    i++; const rssi = -a[i++], sec = a[i++];
    if (s && !out.some((x) => x.s === s)) out.push({ s, rssi, sec });
  }
  return out;
}
const netBars = (r) => "▂▄▆█".slice(0, r > -55 ? 4 : r > -67 ? 3 : r > -78 ? 2 : 1).padEnd(4, " ");
async function netScan() {
  const box = netEl.querySelector(".nets");
  box.hidden = false; box.innerHTML = `<div class="msg">${tx("net_scanning")}</div>`;
  netBusy = true;
  try {
    const s0 = (await netAsk(7)).raw[0];
    await netAsk(6);
    let nets = [];
    for (let t = 0; t < 14; t++) {
      await new Promise((z) => setTimeout(z, 1000));
      const r = await netAsk(7);
      nets = netParse(r.raw);
      if (r.raw[0] !== s0 && nets.length) break;
    }
    box.innerHTML = nets.length ? nets.map((n) => `<div class="net${n.sec ? "" : " no"}" data-s="${n.s.replace(/"/g, "&quot;")}" data-sec="${n.sec}">` +
      `<span></span><span class="sig">${netBars(n.rssi)}</span><span>${n.sec === 1 ? "🔒" : n.sec === 2 ? "" : tx("net_nosupp")}</span></div>`).join("")
      : `<div class="msg">${tx("net_nonefound")}</div>`;
    box.querySelectorAll(".net span:first-child").forEach((e, k) => { e.textContent = nets[k].s; });   // (a name as text, never markup)
  } catch (e) { box.innerHTML = `<div class="msg">${tx(e.message === "offline" ? "offline" : "netnone")}</div>`; }
  netBusy = false;
}
async function netStatus() {
  if (netBusy) return;
  try { netShow(await netAsk(4)); }
  catch (e) { if (e.message === "timeout") netEl.querySelector(".st").textContent = tx("netnone"); }
}
function netText() {
  for (const e of netEl.querySelectorAll("[data-n]")) e.textContent = tx("net_" + e.dataset.n);
  netEl.querySelector(".forget").textContent = tx("net_forget");
  netEl.querySelector(".scan").textContent = tx("net_scan");
  netEl.querySelector(".join").textContent = tx("net_join");
  netEl.querySelector(".close").textContent = tx("net_close");
  netEye(false);
}
function netOpen() {
  if (!dev) return toast(tx("offline"));
  netText();
  netEl.querySelector(".st").textContent = "…";
  netEl.classList.add("on"); window.netPause = true;   // (the editor's own polls wait: their answers drowned the network's)
  netStatus();
  clearInterval(netTimer); netTimer = setInterval(netStatus, 2000);
}
function netClose() {
  netEl.classList.remove("on"); clearInterval(netTimer); netTimer = null; window.netPause = false;
  netEl.querySelector(".pass").value = "";                   // (the password is not kept in the page)
  netEl.querySelector(".nets").hidden = true;
  netEl.querySelector(".prog").hidden = true; netJoin = null;
}
netEl.addEventListener("pointerdown", async (ev) => {
  if (ev.target === netEl || ev.target.closest(".close")) return netClose();
  const m = ev.target.closest(".modes .btn");
  if (ev.target.closest(".scan")) return netScan();
  if (ev.target.closest(".eye")) { ev.preventDefault(); return netEye(netEl.querySelector(".pass").type === "password"); }
  const nt = ev.target.closest(".net");
  if (nt) {
    if (nt.classList.contains("no")) return;
    netEl.querySelector(".ssid").value = nt.dataset.s;
    netEl.querySelector(".pass").value = "";
    if (nt.dataset.sec === "1") netEl.querySelector(".pass").focus();
    return;
  }
  try {
    if (m) return netShow(await netAsk(5, [+m.dataset.m]));
    if (ev.target.closest(".forget")) {
      if (!await uiConfirm(tx("net_forgetq"))) return;
      return netShow(await netAsk(2));
    }
    if (ev.target.closest(".join")) {
      const ssid = netEl.querySelector(".ssid").value.trim(), pass = netEl.querySelector(".pass").value;
      if (!ssid || ssid.length > 32 || !/^[\x20-\x7E]*$/.test(ssid + pass) || (pass && (pass.length < 8 || pass.length > 63)))
        return toast(tx("net_bad"));
      const r = await netAsk(1, [...ascii(ssid), 0, ...ascii(pass), 0], 4000);
      netEl.querySelector(".pass").value = ""; netEye(false);
      if (!r.refused) { netJoin = { ssid, t0: Date.now() }; clearInterval(netTimer); netTimer = setInterval(netStatus, 1000); }
      netShow(r);
      if (r.refused) toast(tx("net_refused"));
    }
  } catch (e) { toast(tx(e.message === "offline" ? "offline" : "netnone")); }
});
addEventListener("keydown", (e) => { if (netEl.classList.contains("on")) { if (e.key === "Escape") netClose(); e.stopPropagation(); } }, true);
// the FM-1's answers: before the editor's own reader (guru-link.js Link.rx)
function netHook() {
  if (!dev || !dev.link || dev.link.netHooked) return;
  const rx = dev.link.rx.bind(dev.link);
  dev.link.rx = (data) => { if (!netRx(data)) rx(data); };
  dev.link.netHooked = true;
}
setInterval(netHook, 500);

Object.assign(TX.en, { net_mode: "WI-FI", net_ssid: "NETWORK", net_pass: "PASSWORD",
  net_hint: "Only 2.4 GHz networks (WPA2). The password goes to the FM-1 over USB; it keeps only the key made from it. HOTSPOT: the FM-1 is the network (its name and password show here and in MENU > NETWORK).",
  net_forget: "FORGET NETWORKS", net_join: "JOIN", net_close: "CLOSE", net_forgetq: "Forget every network the FM-1 keeps?",
  net_bad: "A network name (1 to 32 characters) and a password of 8 to 63 characters, without accents.",
  net_sent: "Sent: the FM-1 is joining the network.", net_refused: "The FM-1 refused: is its Wi-Fi started?",
  netnone: "No answer from the FM-1: is it switched on and connected? Its firmware must be Guru-600 1.7 or later.",
  net_scan: "SCAN", net_scanning: "The FM-1 is listening for networks…", net_nonefound: "No network heard. The FM-1 hears only 2.4 GHz networks.",
  net_nosupp: "not supported", net_show: "Show the password", net_hide: "Hide the password",
  net_p_search: "Looking for %s…", net_p_join: "Connecting to %s…", net_p_ok: "Connected: %s", net_p_fail: "Not connected: %s",
  net_p_slow: "Still trying: check the password. Some boxes take a minute or two to let a new device in." });
Object.assign(TX.fr, { net_mode: "WI-FI", net_ssid: "RÉSEAU", net_pass: "MOT DE PASSE",
  net_hint: "Réseaux 2,4 GHz seulement (WPA2). Le mot de passe part au FM-1 par l'USB ; il n'en garde que la clé. HOTSPOT : le FM-1 crée son propre réseau (son nom et son mot de passe s'affichent ici et dans MENU > NETWORK).",
  net_forget: "OUBLIER LES RÉSEAUX", net_join: "REJOINDRE", net_close: "FERMER", net_forgetq: "Oublier tous les réseaux gardés par le FM-1 ?",
  net_bad: "Un nom de réseau (1 à 32 caractères) et un mot de passe de 8 à 63 caractères, sans accents.",
  net_sent: "Envoyé : le FM-1 rejoint le réseau.", net_refused: "Le FM-1 a refusé : son Wi-Fi est-il démarré ?",
  netnone: "Pas de réponse du FM-1 : est-il allumé et branché ? Son firmware doit être le Guru-600 1.7 ou plus récent.",
  net_scan: "SCANNER", net_scanning: "Le FM-1 cherche les réseaux…", net_nonefound: "Aucun réseau entendu. Le FM-1 n'entend que les réseaux 2,4 GHz.",
  net_nosupp: "non pris en charge", net_show: "Afficher le mot de passe", net_hide: "Masquer le mot de passe",
  net_p_search: "Recherche de %s…", net_p_join: "Connexion à %s…", net_p_ok: "Connecté : %s", net_p_fail: "Non connecté : %s",
  net_p_slow: "Toujours en cours : vérifiez le mot de passe. Certaines box mettent une à deux minutes à accepter un nouvel appareil." });
