/* SPDX-License-Identifier: GPL-3.0-only */
/* Guru-600 1.6.0 (5/12/2026, Marc): the screen on a computer (the Guru-600 Screen app), and the panel from it.
 *
 * The FM-1 has no frame buffer: the UI draws strips into the canvas (gfx.c cv_px) and lcd_blit sends each to the
 * panel; lcd_fill paints plain rectangles. While a computer asks for it (mir_on), each of those goes over USB too, as
 * Guru-600 SysEx frames, so the computer rebuilds the very picture of the panel:
 *   F0 7D 47 36 48 0  x x' y y' w w' h h'  c c' c''           a rectangle of one colour (RGB565 c, 3 x 7 bits)
 *   F0 7D 47 36 48 1  x x' y y' w w' h h'  <pack7 of the RLE>  the pixels of a rectangle, row after row
 * (x x': 7 + 1 bits.) The RLE is a byte stream of tokens: t < 0x80 then t + 1 pixels as they are, t >= 0x80 then one
 * pixel for (t & 0x7F) + 1 pixels; a pixel is two bytes, the panel's order (high byte first). pack7 is the editor's:
 * groups of a byte of the high bits (bit j: byte j of the group), then up to 7 bytes of their low 7 bits. A strip is
 * cut into frames of whole rows (MIR_RAW bytes of RLE at most).
 *   F0 7D 47 36 48 7  x x' y y' w w' h h'  <pack7 of the RLE>  as frame 1, with runs as the row above: tokens
 * t < 0x80 then t + 1 pixels as they are, 0x80 | n then one pixel for n + 1, 0xC0 | n: n + 1 pixels as the row above
 * (the computer's: the rows are sent top down, those not sent are unchanged). What the FM-1 sends now (not frame 1).
 * (Tried on 5/12 and dropped, the app still reads them: frame 4, a light picture at half size, blurred; frame 6,
 * full size at a byte a pixel, 252 colours, banded in the dark greys.)
 *   F0 7D 47 36 48 2  on                                     MENU > SCREEN OFF: the panel dark (0), lit again (1)
 *   F0 7D 47 36 48 8  c c' c''                               the palette's THEME colour (RGB565, 3 x 7 bits), at the
 *                                                            start and when it changes: the app's icon takes it
 *   F0 7D 47 36 48 3  <pack7 of 44 bytes>                     the LEDs: fm1_led, fm1_led_dim, fm1_led_breath,
 *                                                            fm1_led_mid (11 columns each, bit r = row r: FM1_KEYMAP)
 * The computer asks with F0 7D 47 36 48 on F7 (1: on, again at least every MIR_KEEP_MS, or it stops; 0: off); the
 * first asking redraws the whole screen (ui.force). It drives the panel with
 *   F0 7D 47 36 49 0  b b'  n n' n'' n'''  F7    the keys held: buttons 0..13 (2 x 7 bits), note keys 0..26 (4 x 7)
 *   F0 7D 47 36 49 1  e  c  F7                   encoder e (0..6, the matrix's) turned c - 64 clicks
 * (the button and encoder numbers are the matrix's, as the emulator's: hal/fm1_input.h). The keys go through the
 * panel's own debounce (fm1_remote_btn / fm1_remote_notes), the clicks through the MIDI knobs' (panel.c panel_mknob).
 *
 * The cost: nothing while no computer asks. While one does, the sending waits for USB (usb.c
 * usb_tx_fast, ~490 KB/s measured on the FM-1), so the UI slows down while much of the screen changes. A rectangle drawn again with the same picture
 * (the UI redraws much that does not change: the header's rows, each frame) is not sent again. A large one that
 * changes again within MIR_ANIM_MS (an animation: the graph strip while one plays) sends only its rows that changed
 * since what the computer holds (each row's checksum kept, MIR_SLOTS of them), always exactly, at most every MIR_MIN_MS and
 * within MIR_RATE bytes a millisecond on the whole; a skipped picture costs nothing later (the rows are compared
 * with what was sent). Once things are still, the whole screen is redrawn once (MIR_PEND_MS) and what changed by
 * animation goes again whole, so that the computer shows the very last picture. */

#define MIR_KEEP_MS 3000u        /* no word from the computer for this long: off, the keys let go */
#define MIR_MIN_MS 25u           /* a rectangle at most this often (40 pictures a second: the UI draws ~33) */
#define MIR_ANIM_MS 200u         /* a rectangle that changes again within this: an animation (rows only) */
#define MIR_LIGHT_PX 2000u       /* .. if it is that large (a value's digits: whole each time) */
#define MIR_RATE 180             /* the animations' share of the link: bytes a millisecond (~40 % of it) */
#define MIR_CREDIT 24000         /* .. saved up for at most this many bytes */
#define MIR_PEND_MS 250u         /* a strip skipped or sent by rows, and nothing since: the whole screen once more */
#define MIR_SEEN 48u             /* rectangles remembered (their last picture's checksum) */
#define MIR_ROWS 124u            /* the rows remembered of a large rectangle (the graph strip: gfx.c CV_MAX) */
#define MIR_SLOTS 2u             /* .. of that many (the graph, a banner)*/
#define MIR_RAW 520u             /* RLE bytes per frame (a whole row of 240 always fits: 2 + 480 + 2) */

static struct {
    uint32_t last_ms;            /* the computer's last word */
    uint32_t skip_ms;            /* when a strip was last skipped or sent light */
    uint32_t credit_ms;          /* the bytes the animations may still send (MIR_RATE), as of credit_ms */
    int32_t credit;
    uint8_t pend, busy;          /* pend: a strip skipped since; busy: a frame on its way (no nesting) */
    uint8_t stats;               /* (tests) the computer asked for the counters: frame 5, every second */
    uint32_t st_ms, st_big, st_sent, st_min, st_cred, st_us, st_bytes, st_light;   /* .. big strips drawn, sent, skipped
                                 * (MIR_MIN_MS, credit), the time spent sending (us) and the bytes, this second */
    uint8_t seen_at;             /* the next entry of seen[] to replace */
    uint16_t theme;              /* the palette's THEME colour last sent (frame 8), theme_ok: sent since asked */
    uint8_t theme_ok;
    uint8_t led[4u * FM1_NCOL + 1u];   /* the LEDs last sent: lit, dim, breathing, mid, per column (hal/fm1_input.h);
                                         * then MENU > LEDS's level (below) */
    uint32_t led_ms;
    struct { uint8_t used, sub, x, y, w, h, light; uint32_t sum, ms, chg; } seen[MIR_SEEN];   /* per rectangle, the
                                 * last picture sent (its checksum), when, whether light, and when a new picture
                                 * was last drawn there: drawn again the same, it is not sent again; changed within
                                 * MIR_MIN_MS, it waits. A rectangle sent over another one makes it forgotten (what
                                 * the computer holds there is no longer that picture) */
    struct { uint8_t used, x, y, w, h, age; uint16_t row[MIR_ROWS]; } slot[MIR_SLOTS];   /* large rectangles that
                                 * change (animations): each row's checksum as the computer holds it, so that only
                                 * the rows that changed go (16 bits: a rare miss is mended by the catch-up) */
} mir __attribute__((section(".pool")));   /* (zeroed at start, main.c; the RAM keeps its 4 KB spare) */
static uint8_t mir_raw[MIR_RAW] __attribute__((section(".pool")));
static uint8_t mir_out[14u + (MIR_RAW + 6u) / 7u * 8u + 1u] __attribute__((section(".pool")));

static uint32_t mir_head(uint32_t sub, uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    uint8_t *o = mir_out;
    o[0] = 0xF0; o[1] = 0x7D; o[2] = 0x47; o[3] = 0x36; o[4] = 48; o[5] = (uint8_t)sub;
    o[6] = (uint8_t)(x & 0x7Fu); o[7] = (uint8_t)(x >> 7);
    o[8] = (uint8_t)(y & 0x7Fu); o[9] = (uint8_t)(y >> 7);
    o[10] = (uint8_t)(w & 0x7Fu); o[11] = (uint8_t)(w >> 7);
    o[12] = (uint8_t)(h & 0x7Fu); o[13] = (uint8_t)(h >> 7);
    return 14u;
}

/* the animations' credit, brought up to now */
static int32_t mir_credit(void)
{
    uint32_t dt = fm1_ms - mir.credit_ms;
    mir.credit_ms = fm1_ms;
    if (dt > (uint32_t)MIR_CREDIT / MIR_RATE)
        dt = (uint32_t)MIR_CREDIT / MIR_RATE;
    mir.credit += (int32_t)dt * MIR_RATE;
    if (mir.credit > MIR_CREDIT)
        mir.credit = MIR_CREDIT;
    return mir.credit;
}

static void mir_send(uint32_t n)
{
    uint32_t t0 = fm1_ticks();
    mir_out[n++] = 0xF7;
    mir.st_bytes += n;
    mir_credit();
    mir.credit -= (int32_t)n;                         /* (all of it counts: the link is one) */
    if (ota_wire_send(mir_out, n) < 0)               /* (no host, or it stopped reading for 200 ms: off) */
        mir_on = 0;
    mir.st_us += (fm1_ticks() - t0) / FM1_TICKS_PER_US;
}

/* rectangle (x, y, w, h) about to get picture sum: 0 send it, 4 send it light (an animation), 1 it has it
 * already, 2 not now (changed within MIR_MIN_MS, or the animations' credit spent: the next drawing, or the
 * catch-up, sends it). Sent, it is remembered so. */
static uint32_t mir_due(uint32_t sub, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t sum)
{
    uint32_t i, at = MIR_SEEN, now = fm1_ms, light = 0, chg = now;
    for (i = 0; i < MIR_SEEN; i++)
        if (mir.seen[i].used && mir.seen[i].sub == sub && mir.seen[i].x == x && mir.seen[i].y == y &&
            mir.seen[i].w == (uint8_t)(w - 1u) && mir.seen[i].h == (uint8_t)(h - 1u)) {
            if (mir.seen[i].sum == sum) {
                if (!mir.seen[i].light || now - mir.seen[i].chg < MIR_ANIM_MS)
                    return 1;
                at = i;                              /* (sent light, and still since: now exactly) */
                chg = mir.seen[i].chg;
                break;
            }
            light = now - mir.seen[i].chg < MIR_ANIM_MS && sub == 1u && w * h >= MIR_LIGHT_PX;
            mir.seen[i].chg = now;
            if (w * h >= MIR_LIGHT_PX && (now - mir.seen[i].ms < MIR_MIN_MS || (light && mir_credit() < 0))) {
                                             /* (a small one always goes at once: it costs little, and waiting
                                              * for the catch-up would leave it wrong while anything moves) */
                if (w * h >= MIR_LIGHT_PX) {
                    if (now - mir.seen[i].ms < MIR_MIN_MS) mir.st_min++; else mir.st_cred++;
                }
                mir.pend = 1;
                mir.skip_ms = now;
                return 2;
            }
            at = i;
            break;
        }
    for (i = 0; i < MIR_SEEN; i++)                   /* (what this one covers is forgotten) */
        if (mir.seen[i].used && i != at && mir.seen[i].x < x + w && x < mir.seen[i].x + mir.seen[i].w + 1u &&
            mir.seen[i].y < y + h && y < mir.seen[i].y + mir.seen[i].h + 1u)
            mir.seen[i].used = 0;
    for (i = 0; i < MIR_SLOTS; i++)                  /* (and the rows held of another rectangle there) */
        if (mir.slot[i].used && !(mir.slot[i].x == x && mir.slot[i].y == y && mir.slot[i].w == (uint8_t)(w - 1u) &&
            mir.slot[i].h == (uint8_t)(h - 1u)) && mir.slot[i].x < x + w && x < mir.slot[i].x + mir.slot[i].w + 1u &&
            mir.slot[i].y < y + h && y < mir.slot[i].y + mir.slot[i].h + 1u)
            mir.slot[i].used = 0;
    if (at == MIR_SEEN) {
        for (i = 0; i < MIR_SEEN && mir.seen[i].used; i++)
            ;
        at = i < MIR_SEEN ? i : mir.seen_at++ % MIR_SEEN;
    }
    mir.seen[at].used = 1;
    mir.seen[at].sub = (uint8_t)sub;
    mir.seen[at].x = (uint8_t)x; mir.seen[at].y = (uint8_t)y;
    mir.seen[at].w = (uint8_t)(w - 1u); mir.seen[at].h = (uint8_t)(h - 1u);
    mir.seen[at].sum = sum;
    mir.seen[at].ms = now;
    mir.seen[at].chg = chg;
    mir.seen[at].light = (uint8_t)light;
    if (light) {                                     /* (the exact picture later: the catch-up) */
        mir.pend = 1;
        mir.skip_ms = now;
        return 4;
    }
    return 0;
}

static void mir_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t k;
    if (mir.busy || !w || !h || mir_due(0, x, y, w, h, c))
        return;
    mir.busy = 1;
    k = mir_head(0, x, y, w, h);
    mir_out[k++] = (uint8_t)(c & 0x7Fu);
    mir_out[k++] = (uint8_t)((c >> 7) & 0x7Fu);
    mir_out[k++] = (uint8_t)(c >> 14);
    mir_send(k);
    mir.busy = 0;
}

/* MENU > SCREEN OFF (lcd.c lcd_power): F0 7D 47 36 48 2 on F7, the picture dark (0) or shown again (1) */
static void mir_power(uint32_t on)
{
    if (mir.busy)
        return;
    mir.busy = 1;
    mir_out[0] = 0xF0; mir_out[1] = 0x7D; mir_out[2] = 0x47; mir_out[3] = 0x36; mir_out[4] = 48; mir_out[5] = 2;
    mir_out[6] = (uint8_t)(on != 0u);
    mir_send(7);
    mir.busy = 0;
}

/* frame 7: one row as mir_row's tokens, and "as the row above" (up: the strip's row above, 0 for its first):
 * t < 0x80 t + 1 pixels as they are; 0x80 | n: one pixel for n + 1; 0xC0 | n: n + 1 pixels as the row above */
static uint32_t mir_row7(const uint16_t *px, const uint16_t *up, uint32_t w, uint32_t k)
{
    uint32_t i = 0;
    while (i < w) {
        uint32_t n = 0, r = 1;
        if (up)
            while (i + n < w && n < 64u && px[i + n] == up[i + n])
                n++;
        if (n >= 2u) {                               /* as above */
            mir_raw[k++] = (uint8_t)(0xC0u | (n - 1u));
            i += n;
            continue;
        }
        while (i + r < w && r < 64u && px[i + r] == px[i])
            r++;
        if (r >= 3u || (r == 2u && i + r == w)) {    /* a run */
            mir_raw[k++] = (uint8_t)(0x80u | (r - 1u));
            mir_raw[k++] = (uint8_t)px[i];
            mir_raw[k++] = (uint8_t)(px[i] >> 8);
            i += r;
        } else {                                     /* pixels as they are, up to the next run or "as above" */
            uint32_t s = i, j;
            while (i < w && i - s < 128u && !(i + 2u < w && px[i] == px[i + 1u] && px[i] == px[i + 2u]) &&
                   !(up && i + 1u < w && px[i] == up[i] && px[i + 1u] == up[i + 1u]))
                i++;
            if (i == s)
                continue;
            mir_raw[k++] = (uint8_t)(i - s - 1u);
            for (j = s; j < i; j++) {
                mir_raw[k++] = (uint8_t)px[j];
                mir_raw[k++] = (uint8_t)(px[j] >> 8);
            }
        }
    }
    return k;
}

static void mir_flush(uint32_t sub, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t raw)
{
    uint32_t k = mir_head(sub, x, y, w, h), i, j;
    for (i = 0; i < raw; i += 7u) {                  /* pack7: the high bits, then 7 bytes */
        uint32_t m = 0, g = raw - i < 7u ? raw - i : 7u;
        for (j = 0; j < g; j++)
            m |= (uint32_t)(mir_raw[i + j] >> 7) << j;
        mir_out[k++] = (uint8_t)m;
        for (j = 0; j < g; j++)
            mir_out[k++] = mir_raw[i + j] & 0x7Fu;
    }
    mir_send(k);
}

/* rows r0 .. r1-1 of a strip, exactly (frames 1 of whole rows) */
static void mir_rows(uint32_t x, uint32_t y, uint32_t w, const uint16_t *px, uint32_t r0, uint32_t r1)
{
    uint32_t r, k = 0, a = r0;
    for (r = r0; r < r1 && mir_on; r++) {
        if (k && k + 2u * w + (w + 127u) / 128u + 2u > MIR_RAW) {   /* (this row might not fit: the rows so far) */
            mir_flush(7, x, y + a, w, r - a, k);
            a = r;
            k = 0;
        }
        k = mir_row7(px + r * w, r ? px + (r - 1u) * w : 0, w, k);
    }
    if (k && mir_on)
        mir_flush(7, x, y + a, w, r - a, k);
}

static void mir_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint16_t rs[MIR_ROWS];
    uint32_t r, due, sum = 2166136261u, i, sl = MIR_SLOTS, rows = h <= MIR_ROWS && w * h >= MIR_LIGHT_PX;
    if (mir.busy || !w || !h)
        return;
    /* the same picture as last time in this rectangle: nothing to send (FNV-1a over the pixels, row by row) */
    for (r = 0; r < h; r++) {                        /* (each row's own, then the rows' together) */
        uint32_t hr = 2166136261u;
        for (i = 0; i < w; i++)
            hr = (hr ^ px[r * w + i]) * 16777619u;
        if (rows)
            rs[r] = (uint16_t)(hr ^ hr >> 16);
        sum = (sum ^ hr) * 16777619u;
    }
    due = mir_due(1, x, y, w, h, sum);
    if (w * h >= MIR_LIGHT_PX) {
        mir.st_big++;
        if (due == 0u || due == 4u) mir.st_sent++;
    }
    if (due == 1u || due == 2u)
        return;
    mir.busy = 1;
    if (rows) {                                      /* a large one: its rows held (a slot) */
        for (i = 0; i < MIR_SLOTS; i++)
            if (mir.slot[i].used && mir.slot[i].x == x && mir.slot[i].y == y && mir.slot[i].w == (uint8_t)(w - 1u) &&
                mir.slot[i].h == (uint8_t)(h - 1u))
                sl = i;
        if (sl == MIR_SLOTS) {                       /* (a new one: in the slot used least lately) */
            sl = mir.slot[0].used && (!mir.slot[1].used || mir.slot[1].age < mir.slot[0].age) ? 1u : 0u;
            mir.slot[sl].used = 0;
        }
        for (i = 0; i < MIR_SLOTS; i++)
            mir.slot[i].age = (uint8_t)(i == sl ? 0u : mir.slot[i].age + (mir.slot[i].age < 255u));
    }
    if (due == 4u && sl < MIR_SLOTS && mir.slot[sl].used) {   /* an animation: only the rows that changed .. */
        for (r = 0; r < h && mir_on;) {
            uint32_t e;
            if (rs[r] == mir.slot[sl].row[r]) {
                r++;
                continue;
            }
            for (e = r + 1u; e < h && rs[e] != mir.slot[sl].row[e]; e++)
                ;
            mir_rows(x, y, w, px, r, e);
            r = e;
        }
    } else {
        mir_rows(x, y, w, px, 0, h);
    }
    if (sl < MIR_SLOTS && mir_on) {                  /* what the computer now holds there */
        mir.slot[sl].used = 1;
        mir.slot[sl].x = (uint8_t)x; mir.slot[sl].y = (uint8_t)y;
        mir.slot[sl].w = (uint8_t)(w - 1u); mir.slot[sl].h = (uint8_t)(h - 1u);
        for (r = 0; r < h; r++)
            mir.slot[sl].row[r] = rs[r];
    }
    mir.busy = 0;
}

/* ---- the panel link (Guru-600 1.6.0, 5/12/2026, Marc: the emulator « émule la machine : tout ce qu'on fait sur l'un
 * est répété sur l'autre, et vice-versa »). The Guru-600 application's emulator asks with F0 7D 47 36 50 on F7 (1,
 * again at least every MIR_KEEP_MS; 0: off); while it does, what the hands do on this panel goes to it:
 *   F0 7D 47 36 50 0  b0 b1  n0 n1 n2 n3  F7    the buttons and note keys held (as frame 49 0), on each change
 *   F0 7D 47 36 50 1  e  c  F7                  encoder e (the matrix's) turned c - 64 detents
 *   F0 7D 47 36 50 2  v0 v1  F7                 the MASTER pot, 0..1023 (when it moves)
 * and F0 7D 47 36 50 3 F7 from it, once as it links: this FM-1 keeps what it plays, then starts again (lnk_restart)
 * Only the panel's own contacts (fm1_in.raw) and detents (fm1_enc_echo), never what a computer holds (frames 49):
 * the emulator's own actions come here as frames 49, so nothing goes round. */
static int32_t master_knob;      /* (master.c, further down: the pot x16, smoothed) */
static struct {
    uint32_t last_ms;            /* the emulator's last word */
    uint32_t btn, notes;         /* the keys last sent */
    int32_t pot;                 /* the pot last sent (-1: none yet) */
    uint8_t on;
    uint8_t mute;                /* the emulator plays the sound: this FM-1 silent while linked (master.c) */
#ifdef FM1_NENC
    int32_t enc[FM1_NENC];       /* detents not sent yet (the USB busy) */
#endif
    uint32_t qb[8], qn[8];       /* (Marc, 5/12) the keys' changes not sent yet, in order: a press let go before the USB */
    uint8_t qh, qt;              /* took it (the screen going out in Screen) is still sent, then its release */
} lnk __attribute__((section(".pool")));

/* (Marc, 5/12: presses lost, the emulator out of step) a frame the USB could not take now (the screen going out too)
 * is not lost: what it said is sent again at the next pass (the keys, the detents, the pot kept until gone) */
static int lnk_send(const uint8_t *f, uint32_t n)
{
    return ota_wire_send(f, n) < 0 ? -1 : 0;
}

static void lnk_tick(void)
{
    uint32_t p, r, e, btn = 0, notes = 0;
    if (!lnk.on)
        return;
    if (fm1_ms - lnk.last_ms > MIR_KEEP_MS) {
        lnk.on = lnk.mute = 0;                        /* (the sound back: master.c, at once) */
        return;
    }
#ifdef FM1_NENC                                      /* (the FM-1's panel driver, hal/fm1_input.h: not on the host) */
    for (p = 0; p < FM1_NCOL; p++)                   /* the contacts closed, as the scan last read them */
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] >= 0 && ((fm1_in.raw[p] >> r) & 1u)) {
                uint32_t id = (uint32_t)FM1_KEYMAP[r][p];
                if (id < 14u)
                    btn |= 1u << id;
                else
                    notes |= 1u << (id - 14u);
            }
    if (btn != lnk.btn || notes != lnk.notes) {      /* a change: queued (full: the last one replaced, the state kept) */
        uint8_t i = (uint8_t)(lnk.qt - lnk.qh) < 8u ? lnk.qt++ : (uint8_t)(lnk.qt - 1u);
        lnk.qb[i & 7u] = btn;
        lnk.qn[i & 7u] = notes;
        lnk.btn = btn;
        lnk.notes = notes;
    }
    while (lnk.qh != lnk.qt) {                       /* sent in order, as the USB takes them */
        uint32_t b = lnk.qb[lnk.qh & 7u], q = lnk.qn[lnk.qh & 7u];
        uint8_t f[13] = {0xF0, 0x7D, 0x47, 0x36, 50, 0, (uint8_t)(b & 0x7Fu), (uint8_t)(b >> 7 & 0x7Fu),
                         (uint8_t)(q & 0x7Fu), (uint8_t)(q >> 7 & 0x7Fu), (uint8_t)(q >> 14 & 0x7Fu),
                         (uint8_t)(q >> 21 & 0x7Fu), 0xF7};
        if (lnk_send(f, sizeof f))
            break;
        lnk.qh++;
    }
    for (e = 0; e < FM1_NENC; e++) {
        lnk.enc[e] += fm1_enc_echo_take(e);
        while (lnk.enc[e]) {
            int32_t c = lnk.enc[e], k = c > 63 ? 63 : c < -63 ? -63 : c;
            uint8_t f[9] = {0xF0, 0x7D, 0x47, 0x36, 50, 1, (uint8_t)e, (uint8_t)(64 + k), 0xF7};
            if (lnk_send(f, sizeof f))
                break;
            lnk.enc[e] -= k;
        }
    }
#else
    (void)p; (void)r; (void)e;
#endif
    {
        int32_t v = master_knob / 16;
        if (lnk.pot < 0 || v - lnk.pot > 3 || lnk.pot - v > 3 || (v != lnk.pot && (v == 0 || v == 1023))) {
            uint8_t f[9] = {0xF0, 0x7D, 0x47, 0x36, 50, 2, (uint8_t)(v & 0x7F), (uint8_t)(v >> 7 & 0x7F), 0xF7};
            if (!lnk_send(f, sizeof f))
                lnk.pot = v;
        }
    }
}

/* (the panel link) asked by the emulator as it links (F0 7D 47 36 50 03 F7): what this FM-1 plays kept in its flash (the
 * autosave, the settings, the places), then it starts again. The emulator, starting from that same memory, then shows
 * the very same thing, menus and pages too (MENU's cursor, a page's own state: only in RAM, in no backup) */
#if FELUCCA_FLASH && defined(FM1_P3_PR_PWR)
/* (Marc, 5/12: Screen to Emulator « un peu long ») the link's restart is a quick one: main.c sees this mark (kept
 * across the chip reset), skips the splash and the LED sweep, and clears it; the link reads the memory at once */
#define LNK_QUICK 0x51C4B007u
/* (5/12, Marc: no splash at any start since the first quick one) volatile: read once at the start, then cleared and
 * read no more, so the compiler could drop « lnk_quick = 0 » (main.c): the mark stayed, every start quick */
static volatile uint32_t lnk_quick __attribute__((section(".noinit")));
#endif
static void lnk_restart(void)
{
#if FELUCCA_FLASH && defined(FM1_P3_PR_PWR)              /* (the device: not the host tests) */
    if (flash_ok) {
        project_capture(&proj_scratch);
        proj_wire_gen++;
        if (proj_pack(&proj_wire, &proj_scratch))
            (void)st_save(OBJ_AUTOSAVE, &proj_wire, sizeof proj_wire);
        persist_pending = 1;
        settings_poll();
#if FELUCCA_P600
        if (p6_dirty) {
            p6_dirty_ms = fm1_ms - 2000u;
            p600_store_poll();
        }
#endif
    }
    lnk_quick = LNK_QUICK;
    fm1_reboot();
#endif
}

/* the computer's frames (editor.c ed_service): F0 7D 47 36 48 / 49 ... */
static void mir_frame(const uint8_t *f, uint32_t n)
{
    if (f[3] == 50u && n >= 5u && f[4] == 3u) {     /* the panel link: kept, then this FM-1 started again */
        lnk_restart();
        return;
    }
    if (f[3] == 50u && n >= 5u && f[4] == 4u) {     /* (Marc, 5/12) the panel link: to HOME, as the emulator starts there */
        if (ui.menu)
            menu_close();                            /* (it goes HOME too) */
        else
            go_home();
        return;
    }
    if (f[3] == 50u) {                               /* the panel link (above): on, again, or off */
        uint32_t on = n >= 5u && f[4] == 1u, e;
        lnk.last_ms = fm1_ms;
        mir.last_ms = fm1_ms;                        /* (it keeps the keys held from it alive too) */
        if (on && !lnk.on) {                         /* (asked: everything as it is now, at once) */
            lnk.btn = lnk.notes = 0xFFFFFFFFu;
            lnk.qh = lnk.qt = 0;
            lnk.pot = -1;
#ifdef FM1_NENC
            for (e = 0; e < FM1_NENC; e++) {
                (void)fm1_enc_echo_take(e);          /* (nothing turned before) */
                lnk.enc[e] = 0;
            }
#endif
            (void)e;
        }
        lnk.on = (uint8_t)on;
        lnk.mute = (uint8_t)(on && n >= 6u && f[5] == 1u);
        if (!on)
            fm1_remote_btn = fm1_remote_notes = 0;
        return;
    }
    mir.last_ms = fm1_ms;
    if (f[3] == 48u) {
        uint32_t on = n >= 5u && f[4] == 1u;
        if (on && !mir_on) {                         /* (asked: everything once, from the top) */
            memset(mir.seen, 0, sizeof mir.seen);
            memset(mir.slot, 0, sizeof mir.slot);
            memset(mir.led, 0xFF, sizeof mir.led);   /* (the LEDs too: sent at once) */
            mir.theme_ok = 0;                        /* (and the colour) */
            mir.pend = 0;
            ui.force = 1;
        }
        if (n >= 6u && f[5] == 1u)                   /* (sticky: another program's keep-alive leaves them on) */
            mir.stats = 1;
        if (!on)
            mir.stats = 0;
        mir_on = (uint8_t)on;
        usb_tx_fast = (uint8_t)on;                   /* (usb.c: the link at full speed while it runs) */
        if (!on)
            fm1_remote_btn = fm1_remote_notes = 0;
        return;
    }
    if (n >= 11u && f[4] == 0u) {                    /* the keys held */
        fm1_remote_btn = ((uint32_t)f[5] | (uint32_t)f[6] << 7) & 0x3FFFu;
        fm1_remote_notes = ((uint32_t)f[7] | (uint32_t)f[8] << 7 | (uint32_t)f[9] << 14 | (uint32_t)f[10] << 21) & 0x7FFFFFFu;
    } else if (n >= 7u && f[4] == 1u && f[5] < NE) { /* an encoder of the matrix: to its panel role */
        uint32_t r;
        int32_t c = (int32_t)f[6] - 64;
        for (r = 0; r < NE; r++)
            if (panel.enc[r] == f[5])
                panel_mknob[r] = (int16_t)(panel_mknob[r] + c * panel.dir[r]);
    }
}

/* the LEDs, when they change (at most every 40 ms): F0 7D 47 36 48 3 <pack7 of 45 bytes> F7; the 45th (Guru-600 1.6.0,
 * Marc: the emulator's LEDs as bright as the FM-1's) MENU > LEDS's level: bits 0-2 the glow's lit frames in 10
 * (fm1_led_glow_boost: 0, 1 DIM LO / INV LO, 4 DIM HI / INV HI), bit 3 the darker pulse and mid level (DIM LO, INV LO), bit 4 always (the byte is there) */
static void mir_leds(void)
{
    uint8_t now[4u * FM1_NCOL + 1u];
    uint32_t i, j, k;
    if (mir.busy || fm1_ms - mir.led_ms < 40u)
        return;
    for (i = 0; i < FM1_NCOL; i++) {
        now[i] = fm1_led[i];
        now[FM1_NCOL + i] = fm1_led_dim[i];
        now[2u * FM1_NCOL + i] = fm1_led_breath[i];
        now[3u * FM1_NCOL + i] = fm1_led_mid[i];
    }
    for (i = 0, j = 0; i < FM1_LED_GLOW_N; i++)        /* (the glow's lit frames: no libgcc popcount here) */
        j += (uint32_t)(fm1__gb_mask >> i) & 1u;
    now[4u * FM1_NCOL] = (uint8_t)(j | (uint32_t)fm1__br_sel << 3 | 0x10u);
    if (!memcmp(now, mir.led, sizeof now))
        return;
    memcpy(mir.led, now, sizeof now);
    mir.led_ms = fm1_ms;
    mir.busy = 1;
    mir_out[0] = 0xF0; mir_out[1] = 0x7D; mir_out[2] = 0x47; mir_out[3] = 0x36; mir_out[4] = 48; mir_out[5] = 3;
    k = 6;
    for (i = 0; i < sizeof now; i += 7u) {           /* pack7 */
        uint32_t m = 0, g = sizeof now - i < 7u ? sizeof now - i : 7u;
        for (j = 0; j < g; j++)
            m |= (uint32_t)(now[i + j] >> 7) << j;
        mir_out[k++] = (uint8_t)m;
        for (j = 0; j < g; j++)
            mir_out[k++] = now[i + j] & 0x7Fu;
    }
    mir_send(k);
    mir.busy = 0;
}

/* main loop (editor.c ed_service): the computer gone quiet, a skipped strip to catch up, the LEDs */
static void mir_tick(void)
{
    if ((mir_on || fm1_remote_btn || fm1_remote_notes) && fm1_ms - mir.last_ms > MIR_KEEP_MS) {
        mir_on = 0;
        usb_tx_fast = 0;
        fm1_remote_btn = fm1_remote_notes = 0;       /* (no key left held by a computer that went away) */
    }
    lnk_tick();
    mir_mute = (uint8_t)(lnk.on && lnk.mute);
    if (mir_on)
        mir_leds();
    if (mir_on && !mir.busy && (!mir.theme_ok || mir.theme != ux.theme)) {   /* F0 7D 47 36 48 8 c c' c'' F7 */
        uint8_t f[10];
        f[0] = 0xF0; f[1] = 0x7D; f[2] = 0x47; f[3] = 0x36; f[4] = 48; f[5] = 8;
        f[6] = (uint8_t)(ux.theme & 0x7Fu); f[7] = (uint8_t)(ux.theme >> 7 & 0x7Fu); f[8] = (uint8_t)(ux.theme >> 14);
        f[9] = 0xF7;
        mir.busy = 1;
        if (ota_wire_send(f, sizeof f) >= 0) {
            mir.theme = ux.theme;
            mir.theme_ok = 1;
        }
        mir.busy = 0;
    }
    if (mir_on && mir.stats && !mir.busy && fm1_ms - mir.st_ms >= 1000u) {   /* F0 7D 47 36 48 5 <8 x 3 x 7 bits> F7 */
        uint32_t v[8], i, k = 6;
        v[0] = mir.st_big; v[1] = mir.st_sent; v[2] = mir.st_min; v[3] = mir.st_cred;
        v[4] = mir.st_us / 1000u; v[5] = mir.st_bytes; v[6] = fm1_ms - mir.st_ms; v[7] = mir.st_light;
        mir.busy = 1;
        mir_out[0] = 0xF0; mir_out[1] = 0x7D; mir_out[2] = 0x47; mir_out[3] = 0x36; mir_out[4] = 48; mir_out[5] = 5;
        for (i = 0; i < 8u; i++) {
            mir_out[k++] = (uint8_t)(v[i] & 0x7Fu); mir_out[k++] = (uint8_t)(v[i] >> 7 & 0x7Fu); mir_out[k++] = (uint8_t)(v[i] >> 14 & 0x7Fu);
        }
        mir_out[k++] = 0xF7;
        ota_wire_send(mir_out, k);
        mir.busy = 0;
        mir.st_ms = fm1_ms;
        mir.st_big = mir.st_sent = mir.st_min = mir.st_cred = mir.st_us = mir.st_bytes = mir.st_light = 0;
    }
    if (mir_on && mir.pend && fm1_ms - mir.skip_ms > MIR_PEND_MS) {
        mir.pend = 0;
        ui.force = 1;                                /* (the last picture of an animation that stopped) */
    }
}
