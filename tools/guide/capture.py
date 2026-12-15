"""Captures du guide : l'éditeur (p600/editeur) hors connexion, ses valeurs de démonstration, à 1536 x 1024 (la taille de
sa maquette : une page = un pixel par point), dans Chrome sans fenêtre et un profil neuf à chaque prise (sans lui, une
page restée en mémoire d'une prise précédente peut s'afficher). Usage : capture.py [nom ...] (sans nom : toutes).
Une prise : nom, onglet, recadrage (x0, y0, x1, y1 en points de la page ; None : toute la page)."""
import os, subprocess, sys, tempfile, shutil
from PIL import Image
H = os.path.dirname(os.path.abspath(__file__))
ED = os.path.join(os.path.dirname(H), "editeur", "index.html")
# (1/12/2026, Marc : jamais Google Chrome) Comet, un profil neuf à chaque prise, en mode débogage (son coupé, fenêtre
# hors de l'écran) ; ../comet_shot.mjs prend la capture à 1536 x 1024
C = "/Applications/Comet.app/Contents/MacOS/Comet"
import time, urllib.request
SHOTS = [("cover", "sound", None), ("sound", "sound", None), ("header", "sound", (0, 0, 1536, 150)),
         ("keyboard", "sound", (0, 776, 1536, 1024)), ("morph", "sound", (0, 650, 1214, 780)),
         ("sounds", "sound&listat=254", (1316, 150, 1536, 780)), ("seq", "seq", None), ("song", "song", None), ("arp", "arp", None),
         ("fx", "fx", None), ("mod", "mod", None), ("tracks", "tracks", None), ("projects", "projects", None),
         ("samples", "samples", None), ("backup", "backup", None), ("settings", "settings", None),
         ("wifi", "settings", (486, 190, 1050, 826))]   # (1.7: the WI-FI & LINK window, opened in demonstration by DEMO["wifi"])
DEMO = {"wifi": os.path.join(H, "demo_wifi.js")}
NAMES = {n for n, _, _ in SHOTS}                     # (a shot's name first: "fx" is a name, not a language)
want = set(a for a in sys.argv[1:] if a in NAMES)
LANGS = [a for a in sys.argv[1:] if len(a) == 2 and a not in NAMES] or ["en", "fr", "de", "es", "it", "zh", "ja"]   # (shots/xx/: one series per language)
for name, tab, crop in SHOTS:
  for lg in LANGS:
    if want and name not in want:
        continue
    prof = tempfile.mkdtemp()
    os.makedirs(os.path.join(H, "shots", lg), exist_ok=True)
    out = os.path.join(H, "shots", lg, name + ".png")
    cm = subprocess.Popen([C, f"--user-data-dir={prof}", "--remote-debugging-port=9334", "--no-first-run",
                           "--no-default-browser-check", "--mute-audio", "about:blank"]   # (15/12/2026, Marc : Comet visible, jamais invisible),
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(60):
        try: urllib.request.urlopen("http://127.0.0.1:9334/json/version", timeout=1); break
        except Exception: time.sleep(.5)
    try:
        base = os.environ.get("G6_ED_URL") or f"file://{ED}"   # (8/12: http://127.0.0.1:8600/index.html, the editor served)
        subprocess.run(["node", os.path.join(os.path.dirname(H), "comet_shot.mjs"), "9334", f"{base}?tab={tab}&lang={lg}",
                        out, "1536", "1024", "6000"] + ([DEMO[name]] if name in DEMO else []), stdout=subprocess.DEVNULL, check=True)
    finally:
        cm.terminate(); cm.wait(); shutil.rmtree(prof, ignore_errors=True)
    im = Image.open(out)
    if crop:
        im = im.crop(crop)
    im.convert("RGB").save(out[:-4] + ".jpg", quality=88, optimize=True)   # (JPEG: the PDF stays light)
    os.remove(out)
    print(lg, name, im.size)
