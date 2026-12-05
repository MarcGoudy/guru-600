"""Guru-600 Screen (5/12/2026): the SCREEN icon, from the EDITOR one (Marc's family: a coloured frame, "guru 600", a label).
Its frame takes the FM-1's THEME colour (Marc: « la couleur s'adapte à celle du Guru-600 »): the app redraws its Dock
icon from screen_icon.bin (the icon without the frame's colour, and the frame's shade); the files below (Finder, Windows,
site, tablets) are violet: Marc, 5/12, « une autre couleur du logo que le même rouge que le Guru-600 éditeur ».
  venv/bin/python p600/icone/v2/make_screen_icon.py
"""
import os, subprocess, numpy as np
from PIL import Image, ImageDraw, ImageFont
H = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.expanduser('~/Documents/FM-1/fm1-emu-src/crates/fm1-live/src/screen_icon.bin')
FONT = '/System/Library/Fonts/Supplemental/Arial Bold.ttf'
VIOLET = (150, 60, 255)                         # (the family: EDITOR red, EMULATOR green, FIRMWARE blue, FM-1 yellow)

def template(name):
    """(the icon with SCREEN for EDITOR, its frame's shade t 0..1, the frame's mask) at 1024"""
    a = np.array(Image.open(f'{H}/editor_{name}_1024.png').convert('RGBA')).astype(float)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mask = (r > g + 40) & (r > b + 40)
    t = np.where(mask, np.clip(r / 255., 0, 1), 0.)
    im = Image.fromarray(a.clip(0, 255).astype('uint8'), 'RGBA')
    # the label: EDITOR's place (measured on the "mac" icon; the "plein" one is scaled from it)
    m = np.argwhere((r > 200) & (g > 200) & (b > 200) & (np.arange(1024)[:, None] > 600))
    y0, x0 = m.min(0); y1, x1 = m.max(0)
    d = ImageDraw.Draw(im)
    d.rectangle([x0 - 30, y0 - 18, x1 + 30, y1 + 18], fill=(0, 0, 0, 255))
    L = Image.new('L', (1000, 300), 0)
    ImageDraw.Draw(L).text((10, 10), 'SCREEN', font=ImageFont.truetype(FONT, 176), fill=255)
    L = L.crop(L.getbbox()).resize((x1 - x0 + 1, y1 - y0 + 1), Image.LANCZOS)
    im.paste(Image.new('RGBA', L.size, (255, 255, 255, 255)), (int(x0), int(y0)), L)
    return np.array(im).astype(float), t, mask

def coloured(name, c):
    a, t, mask = template(name)
    for i in range(3):
        a[..., i] = np.where(mask, t * c[i], a[..., i])
    return Image.fromarray(a.clip(0, 255).astype('uint8'), 'RGBA')

for name in ('mac', 'plein'):
    coloured(name, VIOLET).save(f'{H}/screen_{name}_1024.png')
# the Finder's icon
S = f'{H}/screen.iconset'; os.makedirs(S, exist_ok=True)
mac = Image.open(f'{H}/screen_mac_1024.png')
for px in (16, 32, 128, 256, 512):
    mac.resize((px, px), Image.LANCZOS).save(f'{S}/icon_{px}x{px}.png')
    mac.resize((2 * px, 2 * px), Image.LANCZOS).save(f'{S}/icon_{px}x{px}@2x.png')
subprocess.run(['iconutil', '-c', 'icns', S, '-o', f'{H}/screen.icns'], check=True)
# Windows
Image.open(f'{H}/screen_plein_1024.png').save(f'{H}/screen.ico', sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
# the Dock's, redrawn by the app: 256 x 256, RGBA with the frame black, then t (0..255)
a, t, mask = template('mac')
a = np.array(Image.fromarray(a.clip(0, 255).astype('uint8'), 'RGBA').resize((256, 256), Image.LANCZOS))
tt = np.array(Image.fromarray((t * 255).astype('uint8'), 'L').resize((256, 256), Image.LANCZOS))
mm = np.array(Image.fromarray((mask * 255).astype('uint8'), 'L').resize((256, 256), Image.LANCZOS))
with open(BIN, 'wb') as f:
    f.write(a.astype('uint8').tobytes()); f.write(tt.astype('uint8').tobytes()); f.write(mm.astype('uint8').tobytes())
print('ok', os.path.getsize(BIN))
