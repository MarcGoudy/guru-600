// Comet (profil à part, port de débogage) : imprime une page en PDF par le protocole DevTools, comme --print-to-pdf
// usage : node cdp-pdf.mjs PORT URL SORTIE.pdf
import fs from "node:fs";
const [port, url, out] = process.argv.slice(2);
const t = await (await fetch(`http://127.0.0.1:${port}/json/new?${encodeURIComponent(url)}`, { method: "PUT" })).json();
const ws = new WebSocket(t.webSocketDebuggerUrl); let id = 0; const wait = new Map(); const ev = [];
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && wait.has(d.id)) { wait.get(d.id)(d); wait.delete(d.id); } else ev.push(d); };
await new Promise((r) => (ws.onopen = r));
const send = (method, params = {}) => new Promise((r) => { const i = ++id; wait.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
await send("Page.enable"); await send("Runtime.enable");
for (let i = 0; i < 200; i++) {                         // la page chargée, ses polices prêtes
  const r = await send("Runtime.evaluate", { expression: "document.readyState==='complete' && document.fonts.status==='loaded'", returnByValue: true });
  if (r.result?.result?.value) break; await new Promise((s) => setTimeout(s, 100));
}
// (15/12/2026) puis les polices réellement chargées, chaque image décodée et la hauteur de la page stable : sans cela
// la notice ne sortait pas deux fois avec le même nombre de pages (son sommaire ne se stabilisait pas)
await send("Runtime.evaluate", { expression: "document.fonts.ready.then(()=>Promise.all([...document.images].map(i=>i.decode().catch(()=>0)))).then(()=>1)", awaitPromise: true });
for (let i = 0, last = -1, same = 0; i < 100 && same < 3; i++) {
  await new Promise((s) => setTimeout(s, 300));
  const h = (await send("Runtime.evaluate", { expression: "document.documentElement.scrollHeight", returnByValue: true })).result?.result?.value;
  same = h === last ? same + 1 : 0; last = h;
}
await new Promise((s) => setTimeout(s, 500));
// (un gros document : le PDF lu par morceaux, IO.read, et non d'un bloc)
ws.onclose = () => { if (!fini) { console.error("connexion fermée"); process.exit(1); } };
let fini = false;
const r = await send("Page.printToPDF", { preferCSSPageSize: true, displayHeaderFooter: false, printBackground: false, transferMode: "ReturnAsStream" });
if (!r.result) { console.error(JSON.stringify(r.error)); process.exit(1); }
const parts = [];
for (;;) {
  const c = await send("IO.read", { handle: r.result.stream, size: 1 << 20 });
  if (!c.result) { console.error(JSON.stringify(c.error)); process.exit(1); }
  parts.push(Buffer.from(c.result.data, c.result.base64Encoded ? "base64" : "utf8"));
  if (c.result.eof) break;
}
await send("IO.close", { handle: r.result.stream }); fini = true;
fs.writeFileSync(out, Buffer.concat(parts));
await fetch(`http://127.0.0.1:${port}/json/close/${t.id}`); ws.close(); console.log("ok", out);
