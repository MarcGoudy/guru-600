// The WI-FI & LINK window (guru-net.js) as the guide shows it: no FM-1 needed, made-up networks (never a real one)
(() => {
  netText(); netEl.classList.add("on");
  netEl.querySelector(".ssid").value = "Home 2.4";
  netEl.querySelector(".pass").value = "example-password";
  netJoin = { ssid: "Home 2.4", t0: Date.now() - 20000 };
  netShow({ lines: ["JOINED Home 2.4", "192.168.1.42", "LINK PEERS 1"] });
  clearInterval(netTimer); netTimer = null;
  const nets = [{ s: "Home 2.4", rssi: -48, sec: 1 }, { s: "Studio-2.4G", rssi: -61, sec: 1 }, { s: "FM1-5C3A", rssi: -66, sec: 1 },
    { s: "Guest", rssi: -72, sec: 2 }, { s: "Office", rssi: -80, sec: 0 }];
  const box = netEl.querySelector(".nets"); box.hidden = false;
  box.innerHTML = nets.map((n) => `<div class="net${n.sec ? "" : " no"}"><span></span><span class="sig">${netBars(n.rssi)}</span>` +
    `<span>${n.sec === 1 ? "🔒" : n.sec === 2 ? "" : tx("net_nosupp")}</span></div>`).join("");
  box.querySelectorAll(".net span:first-child").forEach((e, k) => { e.textContent = nets[k].s; });
})();
