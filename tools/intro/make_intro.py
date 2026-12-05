"""Guru-600 1.6.0 (5/12/2026, Marc): the application's opening: the FM-1 drawn in wire as on guru-600.com, the
guru-600 logo above it, the EMULATOR and SCREEN buttons under it. Its data, for fm1-live (src/intro.rs):
  intro_fil.bin   the wire's segments (cm, x y z x y z, f32): the site's own (Guru-600-site/site/vitrine/fil.js fm1(),
                  taken by extrait_fil.mjs in a page of the site, into fm1_fil.json)
  intro_logo.bin  the logo, Mon Rong: width, height (u16), then its coverage (a byte a pixel)
  intro_trib.bin  the tagline under it, A PROPHET-600 TRIBUTE: the same
  intro_emu.bin, intro_scr.bin   the two icons: width, height (u16), then RGBA premultiplied
  venv/bin/python p600/intro/make_intro.py
"""
import json, os, struct
import numpy as np
from PIL import Image, ImageDraw, ImageFont
H = os.path.dirname(os.path.abspath(__file__))
F = os.path.expanduser('~/Documents/FM-1')
OUT = F + '/fm1-emu-src/crates/fm1-live/src/'
v = np.array(json.load(open(H + '/fm1_fil.json')), dtype='<f4')
open(OUT + 'intro_fil.bin', 'wb').write(v.tobytes())
print('segments', len(v) // 6)
# the logo, as large as the Mac's panel buffer shows it (scale 2): about 1100 pixels wide
font = ImageFont.truetype(F + '/p600/fonts/vimongrong/MONRON1T.TTF', 300)
L = Image.new('L', (2200, 600), 0)
ImageDraw.Draw(L).text((50, 50), 'guru-600', font=font, fill=255)
L = L.crop(L.getbbox())
L = L.resize((1100, round(L.size[1] * 1100 / L.size[0])), Image.LANCZOS)
open(OUT + 'intro_logo.bin', 'wb').write(struct.pack('<HH', *L.size) + L.tobytes())
print('logo', L.size)
# (Marc, 5/12: the tagline under the logo, as on the site and on the FM-1's own splash: p600/make_splash.py, Inter
# Tight ExtraBold, its letters spaced, red; here 6x the splash's 13 px)
INTER = F + '/Felucca/assets/fonts/InterTight[wght].ttf'
tf = ImageFont.truetype(INTER, 78)
tf.set_variation_by_axes([800])
text, track = 'A PROPHET-600 TRIBUTE', 7.2
T = Image.new('L', (2000, 200), 0)
d, x = ImageDraw.Draw(T), 20.0
for c in text:
    d.text((x, 40), c, font=tf, fill=255)
    x += tf.getlength(c) + track
T = T.crop(T.getbbox())
open(OUT + 'intro_trib.bin', 'wb').write(struct.pack('<HH', *T.size) + T.tobytes())
print('tagline', T.size)
for name, f in (('emu', 'emulator'), ('scr', 'screen')):
    im = Image.open(f'{F}/p600/icone/v2/{f}_mac_1024.png').convert('RGBA').resize((300, 300), Image.LANCZOS)
    a = np.array(im).astype(np.float32)
    a[..., :3] *= a[..., 3:4] / 255.0
    open(OUT + f'intro_{name}.bin', 'wb').write(struct.pack('<HH', 300, 300) + a.round().astype(np.uint8).tobytes())
print('ok')
