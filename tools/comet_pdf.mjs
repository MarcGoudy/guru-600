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
