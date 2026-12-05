/* Guru-600 1.6.0 : l'écran recopié par USB (Felucca/firmware/src/screen_mirror.c), vérifié sur le simulateur.
 * Le firmware tourne (web/emu/felucca_web.c) avec l'envoi de l'écran branché ; ses trames SysEx sont décodées ici
 * comme le fera l'application, et l'image refaite est comparée, pixel par pixel, à celle de l'écran simulé.
 * Mesure aussi le volume envoyé (à environ 235 Ko/s par l'USB du FM-1 : le temps d'envoi).
 *   cc -O2 -w -I../Felucca/build/gen -I../Felucca/firmware/src -I../Felucca/web/emu -o build/mirror_test tests/mirror_test.c -lm
 *   build/mirror_test */
#define GURU_MIRROR 1
#include <stdint.h>
static volatile uint32_t fm1_remote_btn, fm1_remote_notes;
static volatile uint8_t usb_tx_fast;                         /* (usb.c) */   /* (hal/fm1_input.h; the simulator has its own input) */
static int ota_wire_send(const uint8_t *p, uint32_t n);
#include "felucca_web.c"
#define __attribute__(x)                         /* (as felucca_web.c: no .pool section on the host) */
#include "../../firmware/src/screen_mirror.c"
#undef __attribute__

static uint16_t dec[240 * 240];          /* the picture rebuilt, as web_fb holds it (the panel's byte order) */
static uint8_t light[240 * 240];         /* 1: the pixel came last in a light picture (frame 4: approximate) */
static uint32_t light_frames, light_bytes;
static uint32_t row_chg, row_sent, theme_seen = 0xFFFFFFFFu;      /* (FPS) the times row 120 changed on the device / came to the computer */
static uint32_t sent, frames, bad_frames, power_on = 1;

static uint32_t u14(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 7; }
/* (analyse) the frames by rectangle: how many repeat the last one of the same rectangle */
static struct { uint32_t key, hash, n, bytes, dup, dupbytes; } st[512];
static uint32_t nst;
static void stat_frame(const uint8_t *p, uint32_t n)
{
    uint32_t key = (uint32_t)p[5] << 28 ^ u14(p + 6) << 21 ^ u14(p + 8) << 14 ^ u14(p + 10) << 7 ^ u14(p + 12), h = 2166136261u, i;
    for (i = 14; i < n; i++) h = (h ^ p[i]) * 16777619u;
    for (i = 0; i < nst && st[i].key != key; i++);
    if (i == nst && nst < 512u) { st[nst].key = key; st[nst].hash = 0; nst++; }
    if (i < 512u) { st[i].n++; st[i].bytes += n; if (st[i].hash == h) { st[i].dup++; st[i].dupbytes += n; } st[i].hash = h; }
}
static int ota_wire_send(const uint8_t *p, uint32_t n)        /* the computer's side: F0 .. F7 */
{
    if (n > 14u && getenv("STATS")) stat_frame(p, n);
    uint32_t x, y, w, h, i, j, k, m;
    static uint8_t raw[4096];
    sent += n;
    frames++;
    if (n < 8u || p[0] != 0xF0 || p[n - 1] != 0xF7 || p[1] != 0x7D || p[2] != 0x47 || p[3] != 0x36 || p[4] != 48u) {
        bad_frames++;
        return 0;
    }
    if (p[5] == 2u) {
        power_on = p[6];
        return 0;
    }
    if (p[5] == 8u) {                                  /* the THEME colour (checked: as the simulator's) */
        theme_seen = (uint32_t)p[6] | (uint32_t)p[7] << 7 | (uint32_t)p[8] << 14;
        if (n != 10u) bad_frames++;
        return 0;
    }
    if (p[5] == 3u) {                                  /* the LEDs: 44 bytes packed (checked: their count) */
        if (n - 7u != 44u + 7u) bad_frames++;
        return 0;
    }
    x = u14(p + 6); y = u14(p + 8); w = u14(p + 10); h = u14(p + 12);
    if (p[5] != 0u && y <= 120u && 120u < y + h) row_sent++;
    if (x + w > 240u || y + h > 240u) {
        bad_frames++;
        return 0;
    }
    if (p[5] == 0u) {
        uint32_t c = (uint32_t)p[14] | (uint32_t)p[15] << 7 | (uint32_t)p[16] << 14;
        uint16_t sw = (uint16_t)((c >> 8) | (c << 8));
        for (j = 0; j < h; j++)
            for (i = 0; i < w; i++)
                dec[(y + j) * 240u + x + i] = sw, light[(y + j) * 240u + x + i] = 0;
        return 0;
    }
    if (p[5] == 7u) {                                  /* as frame 1, with runs as the row above */
        for (i = 14, m = 0; i < n - 1u;) {
            uint32_t hb = p[i++], g = n - 1u - i < 7u ? n - 1u - i : 7u;
            for (j = 0; j < g; j++)
                raw[m++] = (uint8_t)(p[i + j] | ((hb >> j) & 1u) << 7);
            i += g;
        }
        for (i = 0, k = 0; i < m;) {
            uint32_t t = raw[i++], at;
            if (t >= 0xC0u) {
                uint32_t r = (t & 0x3Fu) + 1u;
                while (r--) { at = (y + k / w) * 240u + x + k % w; if (k < w * h && at >= 240u) { dec[at] = dec[at - 240u]; light[at] = light[at - 240u]; } k++; }
            } else if (t >= 0x80u) {
                uint32_t r = (t & 0x3Fu) + 1u, c = (uint32_t)raw[i] | (uint32_t)raw[i + 1] << 8;
                i += 2;
                while (r--) { at = (y + k / w) * 240u + x + k % w; if (k < w * h) dec[at] = (uint16_t)c, light[at] = 0; k++; }
            } else {
                uint32_t r = t + 1u;
                while (r--) { uint32_t c = (uint32_t)raw[i] | (uint32_t)raw[i + 1] << 8; i += 2; at = (y + k / w) * 240u + x + k % w; if (k < w * h) dec[at] = (uint16_t)c, light[at] = 0; k++; }
            }
        }
        if (k != w * h) bad_frames++;
        return 0;
    }
    if (p[5] == 6u) {                                  /* rows at full size, a byte a pixel */
        light_frames++;
        light_bytes += n;
        for (i = 14, m = 0; i < n - 1u;) {
            uint32_t hb = p[i++], g = n - 1u - i < 7u ? n - 1u - i : 7u;
            for (j = 0; j < g; j++)
                raw[m++] = (uint8_t)(p[i + j] | ((hb >> j) & 1u) << 7);
            i += g;
        }
        for (i = 0, k = 0; i < m;) {
            uint32_t t = raw[i++], r = (t & 0x7Fu) + 1u, c = 0;
            int lit = (t & 0x80u) != 0;
            if (lit) c = raw[i++];
            while (r--) {
                uint32_t cc = lit ? c : raw[i++], R = cc / 42u * 31u / 5u, G = cc / 6u % 7u * 63u / 6u, B = cc % 6u * 31u / 5u, v = R << 11 | G << 5 | B;
                if (k < w * h) { dec[(y + k / w) * 240u + x + k % w] = (uint16_t)((v >> 8) | (v << 8)); light[(y + k / w) * 240u + x + k % w] = 1; }
                k++;
            }
        }
        if (k != w * h) bad_frames++;
        return 0;
    }
    if (p[5] == 4u) {                                  /* a light picture: half size, a byte a pixel */
        uint32_t cw = (w + 1u) / 2u, ch = (h + 1u) / 2u;
        static uint8_t q[120 * 120];
        light_frames++;
        light_bytes += n;
        for (i = 14, m = 0; i < n - 1u;) {
            uint32_t hb = p[i++], g = n - 1u - i < 7u ? n - 1u - i : 7u;
            for (j = 0; j < g; j++)
                raw[m++] = (uint8_t)(p[i + j] | ((hb >> j) & 1u) << 7);
            i += g;
        }
        for (i = 0, k = 0; i < m;) {
            uint32_t t = raw[i++], r = (t & 0x7Fu) + 1u;
            if (t & 0x80u) { uint8_t c = raw[i++]; while (r--) { if (k < cw * ch) q[k] = c; k++; } }
            else while (r--) { if (k < cw * ch) q[k] = raw[i]; i++; k++; }
        }
        if (k != cw * ch) bad_frames++;
        for (j = 0; j < h; j++)
            for (i = 0; i < w; i++) {
                uint32_t c = q[(j / 2u) * cw + i / 2u], R = c / 42u * 31u / 5u, G = c / 6u % 7u * 63u / 6u, B = c % 6u * 31u / 5u;
                uint32_t v = R << 11 | G << 5 | B;
                dec[(y + j) * 240u + x + i] = (uint16_t)((v >> 8) | (v << 8));
                light[(y + j) * 240u + x + i] = 1;
            }
        return 0;
    }
    /* unpack7, then the RLE */
    for (i = 14, m = 0; i < n - 1u;) {
        uint32_t hb = p[i++], g = n - 1u - i < 7u ? n - 1u - i : 7u;
        for (j = 0; j < g; j++)
            raw[m++] = (uint8_t)(p[i + j] | ((hb >> j) & 1u) << 7);
        i += g;
    }
    for (i = 0, k = 0; i < m;) {
        uint32_t t = raw[i++], c, r = (t & 0x7Fu) + 1u;
        if (t & 0x80u) {
            c = (uint32_t)raw[i] | (uint32_t)raw[i + 1] << 8;
            i += 2;
            while (r--) {
                if (k < w * h) dec[(y + k / w) * 240u + x + k % w] = (uint16_t)c, light[(y + k / w) * 240u + x + k % w] = 0;
                k++;
            }
        } else
            while (r--) {
                c = (uint32_t)raw[i] | (uint32_t)raw[i + 1] << 8;
                i += 2;
                if (k < w * h) dec[(y + k / w) * 240u + x + k % w] = (uint16_t)c, light[(y + k / w) * 240u + x + k % w] = 0;
                k++;
            }
    }
    if (k != w * h)
        bad_frames++;
    return 0;
}

static uint16_t prev[240 * 240];
static uint32_t chg_ms[240 * 240];      /* when each pixel of the device's screen last changed */
static void run(double ms)
{
    uint32_t n = (uint32_t)(ms * 44.1 + 0.5), k, i;
    static uint32_t keep;
    for (k = 0; k < n; k += 128u) {
        web_render(n - k < 128u ? n - k : 128u);
        {
            uint32_t ch = 0;
            for (i = 0; i < 240u * 240u; i++)
                if (web_fb[i] != prev[i]) { prev[i] = web_fb[i]; chg_ms[i] = fm1_ms; if (i / 240u == 120u) ch = 1; }
            row_chg += ch;
        }
        if (fm1_ms - keep >= 1000u) {                 /* the app's keep-alive */
            static const uint8_t on[] = {0x7D, 0x47, 0x36, 48, 1};
            keep = fm1_ms;
            mir_frame(on, sizeof on);
        }
        mir_tick();
    }
}
static void tap(uint32_t label, double after) { web_buttons(1u << label); run(80); web_buttons(0); run(after); }
static int bad;
static void check(const char *what)
{
    uint32_t i, diff = 0, anim = 0, approx = 0, s0;
    double secs;
    run(400);                                          /* (still: a skipped strip caught up, MIR_PEND_MS) */
    s0 = sent;
    for (i = 0; i < 240u * 240u; i++)
        if (dec[i] != web_fb[i]) {
            if (fm1_ms - chg_ms[i] < 500u) anim++;   /* (changed in the last 500 ms: an animation, on its way) */
            else if (light[i]) approx++;             /* (still, in a strip that keeps changing: sent light) */
            else { diff++; if (getenv("DBG")) { static int x0=999,y0=999,x1=-1,y1=-1; int x=i%240,y=i/240; if(x<x0)x0=x;if(y<y0)y0=y;if(x>x1)x1=x;if(y>y1)y1=y; if(i==240u*240u-1u||1) {} fprintf(stderr,"\r faux: x %d..%d y %d..%d pend %u tsk %u", x0,x1,y0,y1, mir.pend, fm1_ms - mir.skip_ms);} }
        }
    secs = (double)s0 / 235000.0;
    printf("%-28s fixes %4u px faux, approchés %5u, animés %5u   envoyé %7u octets (%.2f s à 235 Ko/s), dont allégé %6u en %3u trames%s\n", what, diff, approx, anim, s0, secs, light_bytes, light_frames,
           bad_frames ? "  TRAMES FAUSSES" : "");
    light_bytes = light_frames = 0;
    bad |= diff != 0u || bad_frames;
    sent = 0;
    frames = 0;
}
int main(void)
{
    static const uint8_t on[] = {0x7D, 0x47, 0x36, 48, 1};
    web_nor_erase();
    web_boot();
    run(3000);
    sent = 0;
    mir_frame(on, sizeof on);                          /* the app connects: the whole screen once */
    run(300);
    check("connexion (écran entier)");
    tap(B_EDIT, 300); check("EDIT (POLY MOD)");
    web_enc(EN_K1, 5); run(200); check("KNOB 1 tourné");
    tap(B_EDIT, 300); check("EDIT (page suivante)");
    tap(B_EDIT, 300); tap(B_EDIT, 300); check("EDIT x2");
    tap(B_HOME, 300); check("HOME");
    run(2000); check("HOME, 2 s (oscilloscope)");
    tap(B_FX, 300); check("FX");
    tap(B_SEQ, 300); check("SEQ");
    tap(B_LFO, 300); check("LFO");
    tap(B_HOME, 300); check("HOME");
    if (getenv("SIZES")) {                            /* (analysis) HOME while a chord plays: what each way of sending costs */
        static uint16_t last[240 * 240];
        uint32_t f, tot[4] = {0}, nf = 0, y, x;
        tap(B_HOME, 1500);
        web_keys(0x91u);                               /* a chord held */
        run(1500);
        memcpy(last, web_fb, sizeof last);
        light_frames = light_bytes = 0;
        sent = 0;
        for (f = 0; f < 200u; f++) {
            run(15);
            if (!memcmp(last, web_fb, sizeof last)) continue;
            nf++;
            for (y = 0; y < 240u; y++) {
                const uint16_t *a = web_fb + y * 240u, *b = last + y * 240u;
                uint32_t rl16 = 0, rl8 = 0, i;
                if (!memcmp(a, b, 480)) continue;
                for (i = 0; i < 240u;) {                /* (rough RLE sizes: runs of 3 or more) */
                    uint32_t r = 1;
                    while (i + r < 240u && a[i + r] == a[i]) r++;
                    if (r >= 3u) { rl16 += 3; rl8 += 2; } else { rl16 += 2 * r; rl8 += r; r = r; }
                    i += r;
                }
                tot[0] += rl16 + 2; tot[1] += rl8 + 2;
                (void)x;
            }
            memcpy(last, web_fb, sizeof last);
        }
        printf("HOME joué : envoyé %u octets en 3 s, dont %u en image allégée (%u trames)\n", sent, light_bytes, light_frames);
        {
            uint32_t i, bad2 = 0;
            for (i = 0; i < 240u * 240u; i++) bad2 += dec[i] != web_fb[i];
            printf("HOME joué : à l'instant, %u px différents (en route compris)\n", bad2);
        }
        web_keys(0);
        printf("HOME joué : %u images ; par image, lignes changées seulement : exact 16 bits %u o, 8 bits %u o\n", nf, tot[0] / (nf ? nf : 1), tot[1] / (nf ? nf : 1));
    }
    if (getenv("ABOVE")) {                            /* (analysis) the graph strip, by rows: RLE, and RLE + "as the row above" */
        static const struct { const char *n; uint32_t b; } pg[] = {{"HOME", B_HOME}, {"EDIT", B_EDIT}, {"LFO", B_LFO}, {"FX", B_FX}};
        uint32_t q, y, i;
        for (q = 0; q < 4u; q++) {
            uint32_t a = 0, b = 0;
            tap(pg[q].b, 1500);
            if (q == 0u) { web_keys(0x91u); run(800); }
            for (y = 56; y < 180u; y++) {
                const uint16_t *r = web_fb + y * 240u, *u = r - 240;
                for (i = 0; i < 240u;) {             /* the RLE as sent */
                    uint32_t n = 1;
                    while (i + n < 240u && n < 128u && r[i + n] == r[i]) n++;
                    if (n >= 3u) { a += 3; i += n; } else { uint32_t s0 = i; while (i < 240u && i - s0 < 128u && !(i + 2u < 240u && r[i] == r[i + 1u] && r[i] == r[i + 2u])) i++; if (i == s0) continue; a += 1 + 2 * (i - s0); }
                }
                for (i = 0; i < 240u;) {             /* + runs of "as above" (3 or more) */
                    uint32_t n = 0, m = 1;
                    while (i + n < 240u && n < 64u && r[i + n] == u[i + n]) n++;
                    if (n >= 2u) { b += 1; i += n; continue; }
                    while (i + m < 240u && m < 64u && r[i + m] == r[i]) m++;
                    if (m >= 3u) { b += 3; i += m; continue; }
                    { uint32_t s0 = i; while (i < 240u && i - s0 < 64u && !(i + 2u < 240u && r[i] == r[i + 1u] && r[i] == r[i + 2u]) && !(i + 1u < 240u && r[i] == u[i] && r[i + 1u] == u[i + 1u])) i++; if (i == s0) i++; b += 1 + 2 * (i - s0); }
                }
            }
            web_keys(0);
            printf("%-5s bande graphique : RLE %6u o ; RLE + « comme au-dessus » %6u o\n", pg[q].n, a, b);
        }
    }
    if (getenv("FPS")) {                              /* the pace of an animation: the device's, the computer's */
        static const struct { const char *n; uint32_t b; } pg[] = {{"EDIT", B_EDIT}, {"LFO", B_LFO}, {"FX", B_FX}};
        uint32_t q;
        for (q = 0; q < 3u; q++) {
            tap(pg[q].b, 1500);
            row_chg = row_sent = 0;
            run(4000);
            printf("%-5s l'écran du FM-1 : %.1f images/s ; reçues : %.1f images/s\n", pg[q].n, row_chg / 4.0, row_sent / 4.0);
        }
    }
    if (getenv("STATS")) {
        uint32_t i, tb = 0, td = 0;
        for (i = 0; i < nst; i++) { tb += st[i].bytes; td += st[i].dupbytes; }
        printf("total %u octets, dont répétitions identiques %u (%.0f %%)\n", tb, td, 100.0 * td / tb);
        for (i = 0; i < nst; i++) if (st[i].bytes > tb / 50u)
            printf("  sub %u x %u y %u w %u h %u : %u trames, %u octets, %u identiques\n", st[i].key >> 28, st[i].key >> 21 & 127, st[i].key >> 14 & 127, st[i].key >> 7 & 127, st[i].key & 127, st[i].n, st[i].bytes, st[i].dup);
    }
    printf("couleur THEME reçue %04X (simulateur %04X)\n", theme_seen, ux.theme);
    bad |= theme_seen != ux.theme;
    printf(bad ? "ÉCHEC\n" : "tout est bon\n");
    return bad;
}
