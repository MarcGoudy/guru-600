// Comet (profil à part, port de débogage) : la capture d'une page à une taille donnée, par le protocole DevTools.
// (1/12/2026, Marc : jamais Google Chrome) remplace « Chrome --headless --screenshot » de guide/capture.py
// usage : node comet_shot.mjs PORT URL SORTIE.png LARGEUR HAUTEUR [ATTENTE_MS] [SCRIPT.js]
// (8/12/2026) SCRIPT.js : exécuté dans la page avant la capture (une fenêtre ouverte en démonstration), puis 1,5 s
import fs from "node:fs";
const [port, url, out, w, h, wait = "6000", js] = process.argv.slice(2);
const t = await (await fetch(`http://127.0.0.1:${port}/json/new?about:blank`, { method: "PUT" })).json();
const ws = new WebSocket(t.webSocketDebuggerUrl); let id = 0; const pend = new Map();
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && pend.has(d.id)) { pend.get(d.id)(d); pend.delete(d.id); } };
await new Promise((r) => (ws.onopen = r));
const send = (method, params = {}) => new Promise((r) => { const i = ++id; pend.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
await send("Page.enable");
await send("Emulation.setDeviceMetricsOverride", { width: +w, height: +h, deviceScaleFactor: 1, mobile: false });
await send("Emulation.setScrollbarsHidden", { hidden: true });
await send("Page.navigate", { url });
await new Promise((s) => setTimeout(s, +wait));            // (la page, ses polices et ses valeurs de démonstration)
// (8/12/2026) puis la page entièrement chargée (tous ses scripts, ses polices) : 6 s ne suffisaient pas toujours,
// des captures du guide sortaient en anglais, des onglets gris, la page SOUND au lieu de SETTINGS
for (let i = 0; i < 60; i++) {
  const e = await send("Runtime.evaluate", { expression: "document.readyState", returnByValue: true });
  if (e.result && e.result.result && e.result.result.value === "complete") break;
  await new Promise((s) => setTimeout(s, 500));
}
await send("Runtime.evaluate", { expression: "document.fonts.ready.then(() => 1)", awaitPromise: true });
await new Promise((s) => setTimeout(s, 1500));
if (js) {
  const e = await send("Runtime.evaluate", { expression: fs.readFileSync(js, "utf8"), awaitPromise: true });
  if (e.result && e.result.exceptionDetails) console.error(JSON.stringify(e.result.exceptionDetails));
  await new Promise((s) => setTimeout(s, 1500));
}
const r = await send("Page.captureScreenshot", { format: "png", clip: { x: 0, y: 0, width: +w, height: +h, scale: 1 } });
if (!r.result) { console.error(JSON.stringify(r.error)); process.exit(1); }
fs.writeFileSync(out, Buffer.from(r.result.data, "base64"));
await fetch(`http://127.0.0.1:${port}/json/close/${t.id}`); ws.close(); console.log("ok", out);
