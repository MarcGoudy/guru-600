"""Écran d'accueil « Guru~600 » du firmware (240 x 240) : aperçu PNG + en-tête C (alpha 4 bits, rampe de couleurs).
    venv/bin/python p600/make_splash.py p600/fonts/vimongrong/MONRON1T.TTF p600/splash ../Felucca/firmware/src/p600_splash.h"""
import os
import re
import sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Felucca", "tools"))
import lz4blk                                                  # (10/11 : les images compressées sans perte, LZ4)

BG, FG, SUB = (12, 11, 10), (238, 232, 216), (214, 84, 64)    # noir du panneau, crème du logo, rouge de la mention
CREDC = (168, 162, 150)                                        # le crédit Felucca : plus discret, lisible
VERC = (206, 200, 186)                                         # le numéro de version : gris crème, lisible
HM = 6                                                         # la marge du halo autour du logo
GLOW = (255, 255, 255)                                         # sa lumière : blanche (Marc, 15/11)
WAVE = (255, 64, 48)                                           # l'onde : le rouge de l'afficheur LED du Prophet
SS = 4                                                         # suréchantillonnage
VERSION = re.search(r'#define GURU_VERSION "([^"]+)"', open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..",
                    "Felucca", "firmware", "src", "guru_version.h")).read()).group(1)   # (le seul endroit : guru_version.h)


def text_img(font_path, text, px, pad=2):
    f = ImageFont.truetype(font_path, px * SS)
    l, t, r, b = f.getbbox(text)
    im = Image.new("L", (r - l + 2 * pad * SS, b - t + 2 * pad * SS), 0)
    ImageDraw.Draw(im).text((pad * SS - l, pad * SS - t), text, font=f, fill=255)
    return im.resize((im.width // SS, im.height // SS), Image.LANCZOS)


def text_direct(font_path, text, px, pad=2):   # drawn at its size by FreeType (hinted): crisp, no resampling
    f = ImageFont.truetype(font_path, px)
    l, t, r, b = f.getbbox(text)
    im = Image.new("L", (r - l + 2 * pad, b - t + 2 * pad), 0)
    ImageDraw.Draw(im).text((pad - l, pad - t), text, font=f, fill=255)
    return im


INTER = os.path.expanduser("~/Documents/FM-1/Felucca/assets/fonts/InterTight[wght].ttf")


def tracked(text, px, weight, track):       # du texte Inter Tight à la graisse donnée, lettres espacées de track px
    f = ImageFont.truetype(INTER, px * SS)
    f.set_variation_by_axes([weight])
    w = sum(f.getlength(c) for c in text) + track * SS * (len(text) - 1)
    l, t, r, b = f.getbbox(text)
    im = Image.new("L", (int(w) + 4 * SS, b - t + 4 * SS), 0)
    d, x = ImageDraw.Draw(im), 2 * SS
    for c in text:
        d.text((x, 2 * SS - t), c, font=f, fill=255)
        x += f.getlength(c) + track * SS
    return im.resize((im.width // SS, im.height // SS), Image.LANCZOS)



def lz4_optimal(src):
    """Le même format de bloc LZ4 que lz4blk.compress (le décodeur du firmware, ui_draw.c splash_unpack, le lit tel
    quel), mais au découpage optimal (programmation dynamique) au lieu du découpage glouton : quelques dizaines
    d'octets de moins pour les mêmes pixels (11/11 : la version 1.0.2 tient ainsi dans la mémoire)."""
    n = len(src); lim = n - 12
    ext = lambda k: 0 if k < 15 else (k - 15) // 255 + 1
    pos, M, O = {}, [0] * (n + 1), [0] * (n + 1)          # la plus longue reprise possible à chaque place
    for j in range(n - 3):
        key = src[j:j + 4]
        if j < lim:
            for c in pos.get(key, ()):
                if j - c > 65535: continue
                L = 4
                while j + L < n - 5 and src[c + L] == src[j + L]: L += 1
                if L > M[j]: M[j], O[j] = L, j - c
        pos.setdefault(key, []).append(j)
    INF = float("inf"); dp = [INF] * (n + 1); dp[0] = 0; frm = [None] * (n + 1)
    g = [INF] * (n + 1)
    for j in range(n + 1):
        if dp[j] < INF: g[j] = dp[j] - j
        best, ba, k, hi = INF, 0, 0, j
        while hi >= 0:                                     # ancres à j - a < 15, puis par tranches de 255
            lo = max(0, j - 14) if k == 0 else max(0, j - 14 - 255 * k)
            seg = g[lo:hi + 1]
            if seg:
                m = min(seg)
                if m + k < best: best, ba = m + k, lo + seg.index(m)
            hi = lo - 1; k += 1
            if lo == 0: break
        lit = best + j                                      # dp[ba] + (j - ba) + ext(j - ba)
        if j == n:
            fin, fa = lit + 1, ba; break
        if M[j] >= 4 and lit < INF:
            for L in range(4, M[j] + 1):
                c = lit + 3 + ext(L - 4)
                if c < dp[j + L]: dp[j + L], frm[j + L] = c, (ba, j, L, O[j])
    seqs, e = [], fa
    while e:
        a, j, L, o = frm[e]; seqs.append((a, j, L, o)); e = a
    out = bytearray()
    def run(nb):
        r = bytearray()
        while nb >= 255: r.append(255); nb -= 255
        r.append(nb); return r
    for a, j, L, o in reversed(seqs):
        lit = src[a:j]
        out.append((min(len(lit), 15) << 4) | min(L - 4, 15))
        if len(lit) >= 15: out += run(len(lit) - 15)
        out += lit; out += bytes((o & 0xFF, o >> 8))
        if L - 4 >= 15: out += run(L - 4 - 15)
    lit = src[fa:]
    out.append(min(len(lit), 15) << 4)
    if len(lit) >= 15: out += run(len(lit) - 15)
    out += lit
    return bytes(out)


def main(font, outdir, header):
    logo = text_direct(font, "guru-600", 54)      # VI Mong Rong (VN-Fonts Team, 1994: free to use and share)
    sub = tracked("A PROPHET-600 TRIBUTE", 13, 800, 1.2)   # la typo des cadres (Inter Tight ExtraBold), espacée
    # (5/12/2026, Marc : les images du site, vidéo d'allumage et coloris, sans le numéro : pas à refaire à chaque version)
    ver = tracked("by Marc Massé" if os.environ.get("GURU_SPLASH_SANS_VERSION") else "by Marc Massé, v" + VERSION, 11, 450, 0.2)
    cred = tracked("based on Felucca by Leo Kuroshita", 9, 400, 0.3)   # le crédit du firmware de base, en petit
    W = 240
    # le halo du reflet (glow, Marc 15/11) : le logo flouté, HM px de marge autour, la lumière qui déborde des lettres
    big = Image.new("L", (logo.width + 2 * HM, logo.height + 2 * HM), 0)
    big.paste(logo, (HM, HM))
    halo = big.filter(ImageFilter.GaussianBlur(4.0))
    mx = max((halo.get_flattened_data() if hasattr(halo, "get_flattened_data") else halo.getdata())) or 1
    halo = halo.point(lambda v: min(255, round(v * 255 / mx)))
    canvas = Image.new("L", (W, 240), 0)
    canvas_sub = Image.new("L", (W, 240), 0)
    y = (240 - logo.height) // 2 - 8
    canvas.paste(logo, ((W - logo.width) // 2, y))
    canvas_sub.paste(sub, ((W - sub.width) // 2, y + logo.height + 18))
    prev = Image.new("RGB", (W, 240), BG)
    prev.paste(Image.new("RGB", (W, 240), FG), mask=canvas)
    prev.paste(Image.new("RGB", (W, 240), SUB), mask=canvas_sub)
    prev.resize((W * 3, 720), Image.NEAREST).save(f"{outdir}/splash_preview.png")

    # en-tête : les deux zones (logo, mention) en alpha 4 bits, rangées de pixels
    def ramp(fg):
        out = []
        for k in range(16):
            c = [round(BG[i] + (fg[i] - BG[i]) * k / 15) for i in range(3)]
            v = ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3)
            out.append(((v & 255) << 8) | (v >> 8))            # octets inversés : l'écran prend le RGB565 gros-boutiste
        return out

    def packed(im):
        a = [round(p * 15 / 255) for p in (im.get_flattened_data() if hasattr(im, "get_flattened_data") else im.getdata())]
        if len(a) % 2:
            a.append(0)
        return [a[i] | a[i + 1] << 4 for i in range(0, len(a), 2)]

    L = ["/* SPDX-License-Identifier: GPL-3.0-only */",
         "/* The power-on screen « Guru~600 » (ui_draw.c draw_splash): made by p600/make_splash.py, do not edit. Alpha 4 bits a",
         " * pixel (two a byte, low nibble first), coloured through a 16-step ramp from the panel's black (byte-swapped RGB565).",
         " * Each area's alpha is kept LZ4-compressed (SPL_x_Z, lossless; its size unpacked SPL_x_N) and unpacked at power-on",
         " * into the canvas, free while the splash runs (ui_draw.c splash_unpack): SPL_x_A points there */"]
    Z = []
    v = ramp(FG)[0]
    L.append("static const uint16_t SPL_BG = 0x%04X;   /* (lcd_fill takes it as the theme's colours: in order) */" %
             (((v & 255) << 8) | (v >> 8)))
    for name, im, col, x, yy in (("LOGO", logo, FG, (W - logo.width) // 2, y),
                                 ("SUB", sub, SUB, (W - sub.width) // 2, y + logo.height + 18),
                                 ("VER", ver, VERC, (W - ver.width) // 2, y + logo.height + 18 + sub.height + 6),
                                 ("CRED", cred, CREDC, (W - cred.width) // 2,
                                  y + logo.height + 18 + sub.height + 6 + ver.height + 4),
                                 ("HALO", halo, GLOW, (W - logo.width) // 2 - HM, y - HM)):   # (Marc, 15/11 : le glow)
        L.append("#define SPL_%s_X %d\n#define SPL_%s_Y %d\n#define SPL_%s_W %d\n#define SPL_%s_H %d" %
                 (name, x, name, yy, name, im.width, name, im.height))
        if name == "HALO":                                 # (calculé à l'allumage depuis le logo : ui_draw.c splash_unpack)
            L.append("#define SPL_HALO_M %d   /* the logo HM px in from its corner */\n#define SPL_HALO_N %d   /* a byte a pixel */"
                     % (HM, im.width * im.height))
            continue
        L.append("static const uint16_t SPL_%s_RAMP[16] = {%s};" % (name, ", ".join("0x%04X" % v for v in ramp(col))))
        if name == "LOGO":                                 # le reflet qui passe sur les lettres (animation)
            L.append("static const uint16_t SPL_GLINT_RAMP[16] = {%s};" %
                     ", ".join("0x%04X" % v for v in ramp((255, 255, 255))))
            L.append("static const uint16_t SPL_WAVE_RAMP[16] = {%s};" % ", ".join("0x%04X" % v for v in ramp(WAVE)))
        d = packed(im)
        z = min(lz4blk.compress(bytes(d)), lz4_optimal(bytes(d)), key=len)
        assert lz4blk.decompress(z) == bytes(d)                # (sans perte : vérifié)
        Z.append((name, len(d), len(z)))
        L.append("#define SPL_%s_N %d" % (name, len(d)))
        L.append("static const uint8_t SPL_%s_Z[%d] = {" % (name, len(z)))
        for i in range(0, len(z), 24):
            L.append("    " + ", ".join(str(b) for b in z[i:i + 24]) + ",")
        L.append("};")
    L.append("static const uint8_t *const SPL_Z[%d] = {%s};" % (len(Z), ", ".join("SPL_%s_Z" % n for n, _, _ in Z)))
    L.append("static const uint16_t SPL_ZN[%d][2] = {%s};   /* packed, unpacked */" %
             (len(Z), ", ".join("{%d, %d}" % (b, a) for _, a, b in Z)))
    L.append("static const uint8_t *spl_a[%d];   /* the unpacked areas (in the canvas, during the splash) */" % len(Z))
    L.append("static uint8_t *spl_halo;   /* the glow's halo, made from the logo at the splash's start (in the canvas) */")
    L.append("#define SPL_HALO_A spl_halo")
    for k, (n, _, _) in enumerate(Z):
        L.append("#define SPL_%s_A (spl_a[%d])" % (n, k))
    open(header, "w").write("\n".join(L) + "\n")
    print("compressé :", ", ".join("%s %d -> %d" % z for z in Z))
    print("logo", logo.size, "mention", sub.size, "->", header)


if __name__ == "__main__":
    main(*sys.argv[1:4])
