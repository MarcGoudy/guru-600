/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca UI drawing: the header, the four knob cards, the footer (steps + engine / preset / page)
 * and the frame; the panel between the cards and the footer is ui_graph.c. The layout:
 * flat SURF cards and panels on BG,
 * rounded corners, no rules (MENU > STYLE LINE: no SURF, 1 px rules between the areas instead: draw_gaps), colours from the theme tokens only (gfx.c T_*).
 * Type, by role: M (15 px) what is read: values, titles, messages, every list's rows, the
 * selected item's detail; S (12 px) what describes it: labels, units, key hints (a keycap's word), the footer, map
 * and layer cells, graph annotations, document text; L (28 px) the one big readout of a screen. Where M cannot fit
 * (a card value with its unit wider than the card, a dialog question or a header message too long) it is set in S;
 * free text (names) is ellipsised at its size. */
static void draw_menu(void);
static int name_on(void);                              /* NAME (ui_name.c) */
static uint64_t lock_held(void);                       /* parameter locks: the steps held on STEP (ui_input.c) */
static void name_draw(void);
#include "ui_help.c"                                   /* 1.5: HELP's hints (draw_foot, ui_layer.c draw_layer) */

/* --------------------------------------------------------- drawing --- */
#define COL_W CARD_W                                  /* a card: 57 x 44 at x 3 + 59 c, y 28 */
#define COL_H CARD_H

static int32_t batt_level(void)                         /* thresholds 531 / 561 / 591 on ADC ch3 */
{
    return song.batt_raw >= 591 ? 3 : song.batt_raw >= 561 ? 2 : song.batt_raw >= 531 ? 1 : 0;
}
/* A USB host powers us; there is no separate charger status line.
 * 4 means external power (a steady bolt inside the battery), otherwise its level. */
static int32_t batt_shown(void)
{
    if (usb.config && !usb.suspended)
        return 4;
    return batt_level();
}

/* REC: filled, the selected track armed; outlined, another track armed */
static void draw_rec_mark(int32_t x, uint16_t bg)
{
    if (song.rec)
        cv_icon_mid(x, H_HEAD / 2, 16, (song.rec >> song.sel) & 1u ? ICON_X_REC : ICON_X_REC_O, T_REC, bg);
}

/* the battery: a 16 px Fukiai icon. The stock thresholds give 0..3 bars of 3; the font has 0..4 bars of 4:
 * each level takes the nearest share, 0 -> battery_0 (empty), 1 (1/3) -> battery_1 (1/4), 2 (2/3) ->
 * battery_3 (3/4), 3 (full) -> battery_4 (battery_2 is not used); USB power: battery_charging.
 * Colours as the drawn battery had them: one bar left the accent, empty MID (its outline), else THEME */
static uint32_t batt_icon(int32_t lvl)
{
    static const uint8_t I[5] = {ICON_X_BAT0, ICON_X_BAT1, ICON_X_BAT3, ICON_X_BAT4, ICON_X_BAT_CHG};
    return I[clamp(lvl, 0, 4)];
}
static void draw_battery(int32_t bx)
{
    int32_t lvl = batt_shown();
    cv_icon_mid(bx, H_HEAD / 2, 24, batt_icon(lvl), lvl == 1 ? T_ACCENT : lvl == 0 ? T_MID : T_THEME, T_BG);   /* 24 px: the glyph is wide and short */
}

/* ---------------------------------------------------- rolling digits --- */
/* A number that changes rolls its changed digits like a slot machine; only the drawing: the value, the gauge,
 * the hot colour and the sound change at once. Up: the old digit leaves upward and the new one comes from below;
 * down: the reverse. ROLL_FRAMES UI frames (ui.frame, ~135 ms) on an integer ease-out (ROLL_EASE: cubic, over
 * half-way in a quarter of the time, no overshoot); the ones digit first, each place one frame later, all ending
 * together on a frame equal to the static render. Clipped to the value strip, which alone is redrawn while it
 * rolls (a card: rows ROLL_Y.., the header: the BPM's columns). Characters other than digits never roll.
 * A change during a roll retargets it: it restarts from the value it was going to. Shown at once (no roll):
 * a change within ROLL_SNAP frames of the last one (a fast turn reads better as plain numbers), another
 * shape (length, sign, a non-digit, a name or an enum, a value set in S), another label or unit, a track /
 * engine / palette change (ui.roll[].sig), ui.force (a page change), a card's first draw; MENU > ANIM OFF (#46). */
#define ROLL_FRAMES 9u
#define ROLL_SNAP 3u                                    /* frames (~45 ms) */
#define ROLL_BPM 4u                                     /* ui.roll[]: the four cards, then the header BPM */
#define ROLL_Y 18                                       /* a card's value strip: rows 18..34, its figures (21..31) in the middle, */
#define ROLL_H 17                                       /* the label (MONO's chip: to row 17) above it, the gauge (38) below */
static const uint8_t ROLL_EASE[17] = {0, 45, 84, 118, 147, 172, 193, 210, 223, 234, 242, 247, 251, 253, 254, 255, 255};

static int roll_digit(char c) { return c >= '0' && c <= '9'; }
/* +1 / -1: b rolls in from a (same length, digits where a has digits, the rest equal and one of + - .),
 * the sign of b - a; 0: b is shown at once */
static int roll_dir(const char *a, const char *b)
{
    uint32_t i;
    int d = 0, neg = 0;
    for (i = 0; a[i] || b[i]; i++) {
        if (i + 1u >= sizeof ui.roll[0].from || roll_digit(a[i]) != roll_digit(b[i]))
            return 0;
        if (!roll_digit(a[i]) && (a[i] != b[i] || (a[i] != '-' && a[i] != '+' && a[i] != '.')))
            return 0;
        neg |= a[i] == '-';
        if (!d && a[i] != b[i])
            d = b[i] > a[i] ? 1 : -1;
    }
    return neg ? -d : d;
}
/* field k now shows b instead of a: roll (a retarget mid-roll), or snap */
static void roll_note(uint32_t k, const char *a, const char *b, int snap)
{
    uint32_t el = (uint8_t)(ui.frame - ui.roll[k].t0);
    int d = roll_dir(a, b);
    ui.roll[k].t0 = (uint8_t)ui.frame;
    ui.roll[k].from[0] = 0;
    if (snap || !d || el < ROLL_SNAP || (ui_prefs & PREF_ANIM_OFF))
        return;
    str_cpy(ui.roll[k].from, a, sizeof ui.roll[k].from);
    ui.roll[k].dir = (int8_t)d;
}
/* s (M) at x, y with field k's roll: each character at its pen in s (the digits are tabular and never kerned,
 * so the old value has the same pens); a rolling digit has moved o of the strip's h rows (ROLL_EASE, one frame
 * later per place from the right), clipped to the strip. The roll's last frame clears it: the static text. */
static int32_t roll_text(uint32_t k, int32_t x, int32_t y, const char *s, uint16_t fg)
{
    const aafont_t *f = &AF_M;
    uint32_t e = (uint8_t)(ui.frame - ui.roll[k].t0) + 1u, i, p = 0;
    const char *a = ui.roll[k].from;
    int32_t cy = k < ROLL_BPM ? ROLL_Y : 0, h = k < ROLL_BPM ? ROLL_H : H_HEAD;
    uint16_t bg = k < ROLL_BPM ? T_SURF : T_BG;
    char t[8], ch[2] = {0, 0};
    if (e >= ROLL_FRAMES)
        ui.roll[k].from[0] = 0;
    if (!a[0])
        return cv_text_on(x, y, f, s, fg, bg);
    str_cpy(t, s, sizeof t);
    for (i = 0; s[i]; i++)
        p += (uint32_t)roll_digit(s[i]);
    cv_cy0 = (int16_t)(cy + cv_oy);                     /* the strip (the static characters lie inside it) */
    cv_cy1 = (int16_t)(cy + cv_oy + h);
    cv_scroll = 1;                                      /* (the lint: rolling digits are cut on purpose) */
    for (i = 0; s[i]; i++) {
        int32_t px, ny = y;
        t[i] = 0;
        px = x + text_w(f, t);                          /* (its pen: no digit kerns) */
        t[i] = s[i];
        p -= (uint32_t)roll_digit(s[i]);
        if (s[i] != a[i]) {                             /* p: the places right of it */
            int32_t o = 0, dir = ui.roll[k].dir;
            if (e > p)                                  /* (e < ROLL_FRAMES: the LUT index stays in 1..16) */
                o = (int32_t)((ROLL_EASE[((e - p) * 32u / (ROLL_FRAMES - p) + 1u) >> 1] * (uint32_t)h + 128u) >> 8);
            ch[0] = a[i];
            cv_text_on(px, y - dir * o, f, ch, fg, bg);
            ny = y + dir * (h - o);
        }
        ch[0] = s[i];
        cv_text_on(px, ny, f, ch, fg, bg);
    }
    cv_cy0 = 0;
    cv_cy1 = (int16_t)cv_h;
    cv_scroll = 0;
    return x + text_w(f, s);
}

/* the header (y 0..24), three calm slots (1.2):
 *   left    the selected track's cushion (ink 4..20), the PROJECT slot letter of its pattern ("1 A", head_slot), the REC
 *           mark attached (filled: it is armed; outlined: another). A message centred hides the letter (its room)
 *   centre  the play state (stop, play, the song's disc), the metronome and the BPM (BPM LOCK ON: a lock right of
 *           it), the group's ink centred on x 120 (head_geo). The metronome swings on the click's beats (seq.c click_beat_now): mirrored
 *           on the bar's 2nd and 4th, the accent's on its 1st; stopped, still and MID
 *   right   the octave, or the song row while a song plays (ending at 208), and the battery (ink 216..236; its bolt
 *           says USB power: no separate USB icon)
 * A message or a layer's label replaces the centre and the octave, centred on x 120, up to
 * 166 px; while the BPM is being changed (a SELECT turn: bpm_t) or in the GLO layer the centre stays and the message
 * goes right of the BPM (over the right slot). Every element's ink centred on row 12 (H_HEAD / 2; ui_test.c
 * test_head_centres): icons by cv_icon_mid, text by its capitals' band (CAP_IN; the odd row left over above it, as
 * everywhere): M (BPM, the song row, the octave, a message: capitals rows 6..16) from y 2, S (OCT, a key hint: rows 7..15)
 * from y 4 */
#define HEAD_SY CAP_IN(S, H_HEAD)
#define HEAD_MY CAP_IN(M, H_HEAD)
#define HEAD_TRK_X 4                                   /* the track cushion's cell */
#define HEAD_REC_X 20                                  /* the REC mark's cell (ink 23..33), after the slot letter if any */
#define HEAD_SLOT_X 23                                 /* the slot letter's pen (ui_draw.c head_slot) */
#define HEAD_BAT_X 214                                 /* the battery's cell */
#define HEAD_GRP_R 208                                 /* the octave / song row ends here */
#define HEAD_MSG_W 166                                 /* a message centred on x 120: 37..203 (after the REC mark) */
#define HEAD_GAP 4                                     /* ink to ink: the metronome -> the BPM -> the lock */
#define HEAD_PLAY_GAP 6                                /* the play state -> the metronome */
/* the header's centre (1.5.6): the play state, the metronome and the BPM (BPM LOCK ON: its lock) as one group, its
 * ink (gx0 .. gx1, past it) centred on x 120 (before: the BPM's alone, the rest hanging off to the left). The play
 * state's slot (px0 .. px1) is as wide as the wider of stop and play, so the group stays put on PLAY / STOP (the
 * narrower ink right-aligned in it, its gap to the metronome kept; a song's disc reaches a few px further left). The
 * digits are placed by as many 0s as the BPM has digits (tabular figures: the same advance), so nothing moves while
 * the tempo changes, only with a digit more or less (or BPM LOCK turned). bx: the pen of the BPM, b: its ink; the
 * metronome's ink (mx0 .. mx1, past it); the BPM's rolling strip (sx0 .. sx1: between the metronome's cell, either
 * way round, and the lock's) */
typedef struct { int32_t bx, b[4], mx0, mx1, sx0, sx1, px0, px1, gx0, gx1; } head_geo_t;
static void head_geo(head_geo_t *g, const char *bpm)
{
    int32_t ib[4], lb[4], pb[4], c = 16, pw, lw = 0;
    uint32_t sz = 16;
    char z[8] = "0000000";
    z[str_len(bpm) < 7u ? str_len(bpm) : 7u] = 0;
    text_ink(&AF_M, z, g->b);
    icon_ink(16, ICON_TEMPO, ib);
    if (icon_cell(&sz, ICON_TEMPO) >= 0)
        c = (int32_t)sz;
    icon_ink(16, ICON_X_STOP, pb);                     /* the play state's slot: the wider of stop and play */
    pw = pb[2] - pb[0];
    icon_ink(16, ICON_X_PLAY, pb);
    if (pb[2] - pb[0] > pw)
        pw = pb[2] - pb[0];
    icon_ink(16, ICON_X_LOCK, lb);
    if (ui_prefs & PREF_BPM_LOCK)
        lw = HEAD_GAP + lb[2] - lb[0];
    g->gx0 = HALF_UP(240 - (pw + HEAD_PLAY_GAP + (ib[2] - ib[0]) + HEAD_GAP + (g->b[2] - g->b[0]) + lw));
    g->px0 = g->gx0;
    g->px1 = g->px0 + pw;
    g->mx0 = g->px1 + HEAD_PLAY_GAP;
    g->mx1 = g->mx0 + (ib[2] - ib[0]);
    g->bx = g->mx1 + HEAD_GAP - g->b[0];
    g->gx1 = g->bx + g->b[2] + lw;
    g->sx0 = g->mx1 + (ib[0] > c - ib[2] ? ib[0] : c - ib[2]);
    g->sx1 = g->bx + g->b[2] + HEAD_GAP - lb[0];
}
/* the metronome with its ink at x0 (beat: click_beat_now; the 2nd and 4th mirrored, the same ink box; the 1st the
 * accent's). Mirrored by cv_flip: the cell's alpha drawn right to left, no second glyph */
static void head_metro(int32_t x0, int32_t beat)
{
    int32_t ib[4], c = 16;
    uint32_t sz = 16;
    icon_ink(16, ICON_TEMPO, ib);
    if (icon_cell(&sz, ICON_TEMPO) >= 0)
        c = (int32_t)sz;
    cv_flip = (uint8_t)(beat > 0 && (beat & 1));
    cv_icon_mid(x0 - (cv_flip ? c - ib[2] : ib[0]), H_HEAD / 2, 16, ICON_TEMPO, beat == 0 ? T_ACCENT : T_MID, T_BG);
    cv_flip = 0;
}
/* the width cv_free_hint(x, .., s, .., maxw) draws (its word, keycap and the ellipsised rest) */
static int32_t head_hint_w(const char *s, int32_t maxw)
{
    uint32_t n, i;
    int32_t id = kc_tag(s, &n), w = 0;
    char b[48];
    for (i = 0; id < 0 && i < 7u && s[i] && s[i] != ' '; i++)
        ;
    if (id < 0 && i && s[i] == ' ' && (id = kc_tag(s + i + 1u, &n)) >= 0) {
        char wd[8] = {0};
        uint32_t j;
        for (j = 0; j < i; j++)
            wd[j] = s[j];
        w = text_w(&AF_S, wd) + KH_GAP;
        s += i + 1u;
    }
    if (id >= 0 && kc_w((uint32_t)id) + KH_GAP < maxw - w) {
        w += kc_w((uint32_t)id) + KH_GAP;
        s += n;
        while (*s == ' ')
            s++;
        if (!*s)
            return w - KH_GAP;
    }
    text_fit(b, sizeof b, s, &AF_S, maxw - w);
    return w + text_w(&AF_S, b);
}
/* a key hint: a keycap first, or after the first word ("[SAVE] HOLD TO UNDO", "HOLD [GLO] QUICK"; cv_free_hint) */
static int head_is_hint(const char *s)
{
    uint32_t n, i;
    if (kc_tag(s, &n) >= 0)
        return 1;
    for (i = 0; i < 7u && s[i] && s[i] != ' '; i++)
        ;
    return i && s[i] == ' ' && kc_tag(s + i + 1u, &n) >= 0;
}
/* a message / a layer's label at x, or centred on x 120 (x < 0), at most maxw px with its
 * icon (ui.c MSG_NOFILE: the accent's) and a locked layer's lock. A message in M (as the panel's titles), a key hint
 * (a layer's label, "[SAVE] HOLD TO UNDO") in S as every keycap's word; a message M cannot hold in maxw (right of the
 * BPM; a long name) in S, ellipsised there if it must be */
static void head_msg(int32_t x, int32_t maxw)
{
    const char *m = layer_head();                     /* (Guru-600: a message is the banner's, draw_banner) */
    int lock = layer_locked();   /* #83: locked open (a double tap): the lock after its name */
    int icon = m[0] == MSG_NOFILE[0];
    int32_t lw = lock ? 15 : 0, iw = icon ? 16 + KH_GAP : 0;   /* the lock: its cell 6 px on, its ink to 15 */
    int big = !head_is_hint(m + icon) && text_w(&AF_M, m + icon) <= maxw - lw - iw;
    if (x < 0)
        x = 120 - HALF_UP(iw + (big ? text_w(&AF_M, m + icon) : head_hint_w(m + icon, maxw - lw - iw)) + lw);
    if (icon)
        x += cv_icon_mid(x, H_HEAD / 2, 16, ICON_X_NOFILE, T_ACCENT, T_BG) + KH_GAP;
    if (big) {
        GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        x = cv_text(x, HEAD_MY, &AF_M, m + icon, T_TEXT);
    } else {
        x = cv_free_hint(x, HEAD_SY, m + icon, T_TEXT, T_BG, maxw - lw - iw);   /* (may start with a keycap) */
    }
    if (lock)
        cv_icon_mid(x + 6, H_HEAD / 2, 16, ICON_X_LOCK, T_THEME, T_BG);
}
/* the slot letter after the track's cushion (1.2): the PROJECT slot of the pattern the selected track plays or edits.
 * Guru-600 1.8: a track on an entry of its list: that entry (A..P, "-" a rest); else the slot the working pattern came from
 * (ui.c pat_from: the last PROJECT load or save), with a mark ("A*") once it was edited since (its steps, LEN DIV SWING
 * GATE, QUANTIZE or automation: ui.c pat_from_sig); none at power-on, after a PHRASES pattern or the editor's restore.
 * b: the letter (b[1] '*' or 0); 0 = none */
static int head_slot(char *b)
{
    uint32_t k = song.sel % NTRK, s;
    b[1] = b[2] = 0;
    if (lists.pat[k][lists.cur[k] % NENT]) {          /* (Guru-600 1.8: a track on an entry of its list: that entry, */
        s = lists.cur[k] % NENT;                       /* A..P, "-" a rest; the PROJECT slot otherwise) */
        b[0] = lists.pat[k][s] == ENT_REST ? '-' : (char)('A' + s);
        return 1;
    }
    if (!pat_from[k] || pat_from[k] > PJ_N)
        return 0;
    b[0] = (char)('A' + pat_from[k] - 1u);
    if (pat_from_sig(TSEL) != pat_from_h[k])
        b[1] = '*';
    return 1;
}
/* the octave, or the song row while a song plays, its right end at HEAD_GRP_R */
/* (Guru-600 1.7) the radio's icons left of the battery, as a phone's: Wi-Fi joined (its arcs as the signal) or the
 * hotspot up (full), Bluetooth MIDI connected (its rune, drawn). Returns where they begin (the octave / song row ends
 * there) */
static int32_t head_net(uint32_t n)
{
    int32_t x = HEAD_GRP_R + 4, cx, t = H_HEAD / 2 - 6;   /* (Marc: close to the battery, as a phone's) */
    if (n & 8u) {                                   /* the Bluetooth rune: 12 px high, its two arrows */
        cx = x - 5;
        cv_line_t(cx, t, cx, t + 12, T_THEME, 2);
        cv_line_t(cx, t, cx + 4, t + 3, T_THEME, 2);
        cv_line_t(cx + 4, t + 3, cx - 4, t + 9, T_THEME, 2);
        cv_line_t(cx - 4, t + 3, cx + 4, t + 9, T_THEME, 2);
        cv_line_t(cx + 4, t + 9, cx, t + 12, T_THEME, 2);
        x -= 12;
    }
    if (n & 7u) {
        static const uint16_t W[4] = {ICON_X_WIFI1, ICON_X_WIFI1, ICON_X_WIFI2, ICON_X_WIFI};
        x -= 16;
        cv_icon_mid(x, H_HEAD / 2, 16, W[(n & 7u) > 3u ? 3u : n & 3u], T_THEME, T_BG);
    }
    return x;
}
static void head_group(int32_t r)
{
    char b[8];
    int32_t x;
    if (chain.running) {
        fmt_int(b, (int32_t)chain.row + 1);
        x = r - (16 + 4 + text_w(&AF_M, b));
        x += cv_icon_mid(x, H_HEAD / 2, 16, ICON_X_SONG, T_MID, T_BG);   /* SONG: the disc */
    } else {
        str_cpy(b, song.octave > 0 ? "+" : "", sizeof b);
        fmt_int(b + str_len(b), song.octave);
        x = r - (text_w(&AF_S, "OCT") + 4 + text_w(&AF_M, b));
        GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        x = cv_text(x, HEAD_SY, &AF_S, "OCT", T_MID);
    }
    GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
    cv_text(x + 4, HEAD_MY, &AF_M, b, T_THEME);
}
static void draw_head(void)
{
    if (big.bon && !big.kon && !ui.force)              /* (1.3: the tempo's digits big over it: not drawn small meanwhile) */
        return;
    static int16_t metro_x = -1;                       /* the metronome's ink as drawn (-1: hidden), its beat */
    static int8_t metro_beat;
    char b[16];
    head_geo_t g;
    int32_t beat = -1;                                 /* the metronome stands still (its swing removed in 1.1.5) */
    uint32_t rec = (song.rec >> song.sel) & 1u ? 2u : song.rec != 0u;   /* 2 the selected track armed, 1 another */
    char sl[3];
    int slot = head_slot(sl);
    uint32_t sig = (uint32_t)song.playing * 3u + rec * 5u + (uint32_t)(song.octave + 8) * 11u + song.sel * 13131u +
                   (ui.layer * 7919u + (uint32_t)layer_locked() * 3u) + (uint32_t)song.g[G_BPM] * 101u + (ui.bpm_t != 0) * 31u +
                   (uint32_t)seq_counting() * 7u + (ui_prefs & PREF_BPM_LOCK) * 4099u +
                   (uint32_t)batt_shown() * 7777u + (chain.running ? (chain.row + 1u) * 104729u : 0u) + (lists.song != SONG_OFF) * 611953u +
                   (slot ? str_hash(11u, sl) : 0u) + (uint32_t)midi_lit(song.sel) * 15485863u +   /* (1.5.5) */
                   nw_head() * 2654435761u;                    /* (1.7: the radio's icons) */
    int msg = ui.layer != 0;                           /* (Guru-600: no message here: draw_banner) */
    int centre = !msg || ui.bpm_t || ui.layer == LAYER_GLO;   /* the BPM being changed: it stays, the message right */
    int32_t rx = HEAD_REC_X;
    if (song.g[G_BPM] != ui.roll_bpm) {
        char a[8];
        fmt_int(a, ui.roll_bpm);
        fmt_int(b, song.g[G_BPM]);
        roll_note(ROLL_BPM, a, b, ui.force);
        ui.roll_bpm = song.g[G_BPM];
    } else if (ui.force) {
        ui.roll[ROLL_BPM].from[0] = 0;
    }
    if (!centre)                                       /* (a message over the BPM: no roll there to finish; CLOCK's */
        ui.roll[ROLL_BPM].from[0] = 0;                 /* BPM knob turned while one shows) */
    fmt_int(b, song.g[G_BPM]);
    head_geo(&g, b);
    if (!ui.force && sig == ui.head_sig) {
        if (ui.roll[ROLL_BPM].from[0] && centre) {     /* rolling: the BPM's strip only */
            cv_begin((uint32_t)(g.sx1 - g.sx0), H_HEAD, T_BG);
            roll_text(ROLL_BPM, g.bx - g.sx0, HEAD_MY, b, ui.bpm_t ? T_ACCENT : T_THEME);
            cv_blit((uint32_t)g.sx0, Y_HEAD);
        }
        if (metro_x >= 0 && beat != metro_beat) {      /* a beat: the metronome's cell only (either way round) */
            int32_t cx = g.mx0 - (g.sx0 - g.mx1);
            metro_beat = (int8_t)beat;
            cv_begin((uint32_t)(g.sx0 - cx), H_HEAD, T_BG);
            head_metro(g.mx0 - cx, beat);
            cv_blit((uint32_t)cx, Y_HEAD);
        }
        return;
    }
    ui.head_sig = sig;
    metro_x = -1;
    cv_begin(240, H_HEAD, T_BG);
    cv_icon_mid(HEAD_TRK_X, H_HEAD / 2, 16, trk_icon(song.sel, 1), midi_lit(song.sel) ? T_TEXT : T_ACCENT, T_BG);   /* (1.5.5:
                                                       * a MIDI IN note into it, #208: lit) */
    if (slot && (centre || !msg)) {                    /* the slot letter (not under a message centred: its room) */
        char l[2] = {sl[0], 0};
        GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        rx = cv_text(HEAD_SLOT_X, HEAD_MY, &AF_M, l, sl[0] == '-' ? T_MID : T_THEME);
        if (sl[1])                                     /* edited since: the mark, up by the letter's top */
            rx = cv_text(rx, HEAD_MY, &AF_M, "*", T_MID);
        rx += 1;                                       /* (the REC mark's cell after it, its ink 3 px on) */
    }
    draw_rec_mark(rx, T_BG);
    if (centre) {
        int32_t ib[4], lx = g.bx + g.b[2];             /* lx: the right end of the BPM (and its lock) */
        uint32_t id = song.playing ? (lists.song != SONG_OFF ? ICON_X_SONG : ICON_X_PLAY) : seq_counting() ? ICON_X_PLAY : ICON_X_STOP;   /* (1.8: the lists' SONG ON / ONCE) */
        icon_ink(16, id, ib);                          /* the play state: the song's disc, play (counting in: the
                                                        * accent's, about to play), stop */
        cv_icon_mid(g.px1 - ib[2], H_HEAD / 2, 16, id, /* (right-aligned in its slot) */
                    song.playing ? T_THEME : seq_counting() ? T_ACCENT : T_MID, T_BG);
        head_metro(g.mx0, beat);
        metro_x = (int16_t)g.mx0;
        metro_beat = (int8_t)beat;
        if (!ui.roll[ROLL_BPM].from[0])
            GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        roll_text(ROLL_BPM, g.bx, HEAD_MY, b, ui.bpm_t ? T_ACCENT : T_THEME);
        if (ui_prefs & PREF_BPM_LOCK) {                /* BPM LOCK ON (#58): the lock right of the BPM */
            icon_ink(16, ICON_X_LOCK, ib);
            cv_icon_mid(lx + HEAD_GAP - ib[0], H_HEAD / 2, 16, ICON_X_LOCK, T_MID, T_BG);
            lx += HEAD_GAP + ib[2] - ib[0];
        }
        if (msg) {                                     /* right of the BPM, over the right slot */
            int32_t x = lx + 9 > 142 ? lx + 9 : 142;
            head_msg(x, 236 - x);
        }
    } else {
        head_msg(-1, HEAD_MSG_W);
    }
    if (!msg && (chain.running || song.octave))        /* (1.7: the octave or the song's row first: the radio's icons */
        head_group(HEAD_GRP_R);                        /* stand aside meanwhile, the room is not there for both) */
    else if (!msg)
        (void)head_net(nw_head());
    if (!(msg && centre))
        draw_battery(HEAD_BAT_X);
    cv_blit(0, Y_HEAD);
}
/* LINE: 1 px dividers in the BG gaps between the strips, not around them: under the header, above and
 * below the panel, and between the four columns over rows y .. y + h (the cards; the mixer's strips too) */
#define RULE_X0 CARD_X(0)
#define RULE_W (CARD_X(3) + CARD_W - CARD_X(0))
static void lcd_rule(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    lcd_fill(x, y, w, h, T_RULE);
    GFX_HOOK_RULE(x, y, w, h);
}
/* The gaps are filled around the rules, never over them (#181: a rule filled BG, then drawn again, flashed on every
 * redraw). Rows y0 .. y1 - 1 across the screen; LINE: the rule on its middle row */
static void gap_rows(uint32_t y0, uint32_t y1)
{
    uint32_t r = (y0 + y1) / 2u;
    if (!ux.style) {
        lcd_fill(0, y0, 240, y1 - y0, T_BG);
        return;
    }
    lcd_fill(0, y0, 240, r - y0, T_BG);
    lcd_fill(0, r, RULE_X0, 1, T_BG);
    lcd_rule(RULE_X0, r, RULE_W, 1);
    lcd_fill(RULE_X0 + RULE_W, r, 240u - RULE_X0 - RULE_W, 1, T_BG);
    lcd_fill(0, r + 1u, 240, y1 - r - 1u, T_BG);
}
/* the BG beside the four columns (the cards; MIXER's strips) over rows y .. y + h - 1; LINE: the dividers */
static void draw_gaps(uint32_t y, uint32_t h)
{
    uint32_t i;
    lcd_fill(0, y, (uint32_t)CARD_X(0), h, T_BG);
    for (i = 0; i < 4u; i++) {                          /* right of each column */
        uint32_t x = (uint32_t)(CARD_X(i) + CARD_W), w = i < 3u ? (uint32_t)CARD_X(i + 1u) - x : 240u - x;
        if (ux.style && i < 3u) {
            lcd_rule(x, y, 1, h);
            lcd_fill(x + 1u, y, w - 1u, h, T_BG);
        } else {
            lcd_fill(x, y, w, h, T_BG);
        }
    }
}
/* full redraw: the strips (header, cards, panel, footer) cover the rest; only the BG between them is filled */
static void draw_frame(void)
{
    uint32_t ch = card_h(), gy = graph_y(), gh = graph_h();   /* (MENU > LARGE: tall cards, a strip) */
    gap_rows(H_HEAD, Y_LABEL);
    gap_rows(Y_LABEL + ch, gy);
    gap_rows(gy + gh, Y_FOOT);
    draw_gaps(Y_LABEL, ch);
}

#ifndef CARD_HOOK
#define CARD_HOOK(v, u) ((void)0)                       /* host: a card value set in S (M too wide with its unit) */
#endif
/* MOTION on the cards (#63: values that move on their own): the selected track's motion-driven parameters
 * (motion.c motion_mask: PLAY ON and an event for the id), once per draw_columns; card_mot_next is set just
 * before a draw_column of a track parameter (card_mot_of) and taken by it; card_mot: the cards drawn with it. */
static uint32_t card_mot_mask[(P_COUNT + 31u) / 32u];
static uint8_t card_mot_next, card_mot;
static void card_mot_of(const int16_t *vp)
{
    uintptr_t id = ((uintptr_t)vp - (uintptr_t)TSEL->p) / sizeof *vp;   /* (not the track's: huge) */
    card_mot_next = (uint8_t)(id < P_COUNT && ((card_mot_mask[id / 32u] >> (id % 32u)) & 1u));
}

/* #251, MENU > LARGE: a tall card sets its value in one face over everything its knob can show (L where every value
 * fits L, else M, else S), so turning it never changes the value's size. card_span (what the knob shows: fn's text
 * of each value lo..hi) is set just before a draw_column (card_span_of / card_span_by) and taken by it; none: the
 * value's own face. The face is worked out when what the card is of changes (span_face's key), not every frame. */
typedef struct card_span {
    void (*fn)(const struct card_span *sp, int32_t v, char *val);   /* value v as the card shows it (val: 16) */
    const void *p;                                       /* fn's: a param_desc_t, a name list .. */
    int32_t lo, hi, ctx;
} card_span_t;
static card_span_t card_span;
static void span_param(const card_span_t *sp, int32_t v, char *val)
{
    const char *u;
    uint8_t named = fmt_named;                           /* (param_format sets it: the card's own, kept) */
    param_format((const param_desc_t *)sp->p, v, val, &u);
    fmt_named = named;
}
static void span_names(const card_span_t *sp, int32_t v, char *val)
{
    str_cpy(val, ((const char *const *)sp->p)[v], 16);
}
static void span_mod_dst(const card_span_t *sp, int32_t v, char *val)   /* MOD's DST: the track's (its engine's) names */
{
    str_cpy(val, mod_dst_name((const track_t *)sp->p, v), 16);
}
static void span_fop(const card_span_t *sp, int32_t v, char *val)       /* FM6's operator pages: card ctx's byte = v */
{
    const char *l, *u;
    int32_t r;
    uint32_t ic;
    (void)fop_card_at((uint32_t)sp->ctx, v, &l, val, &u, &r, &ic);
}
static void card_span_by(void (*fn)(const card_span_t *, int32_t, char *), const void *p, int32_t lo, int32_t hi, int32_t ctx)
{
    card_span.fn = fn;
    card_span.p = p;
    card_span.lo = lo;
    card_span.hi = hi;
    card_span.ctx = ctx;
}
static void card_span_of(const param_desc_t *d)          /* a parameter: its whole range */
{
    card_span_by(span_param, d, d->min, d->max, (int32_t)d->fmt);
}
/* the face of a tall card's value s (0 L, 1 M, 2 S): L where the sparse L face has its glyphs and it fits with 3 px
 * either side, M where it fits with 2 (52 px: "THUMB"), else S (cut by cv_text_fit when even S is too wide) */
static uint32_t tall_face(const char *s)
{
    return large_face_has(s) && ink_w(&AF_L, s) <= COL_W - 6 ? 0u : ink_w(&AF_M, s) <= COL_W - 4 ? 1u : 2u;
}
static uint32_t span_face(uint32_t c, const card_span_t *sp, const char *label)
{
    static uint32_t key[4], face[4] = {3u, 3u, 3u, 3u};   /* (3: none yet) */
    uint32_t k = str_hash((uint32_t)(uintptr_t)sp->fn * 31u + (uint32_t)(uintptr_t)sp->p * 7u + (uint32_t)sp->lo * 131u +
                          (uint32_t)sp->hi * 8191u + (uint32_t)sp->ctx * 524287u + song.sel + TSEL->eng_req * 4u, label);
    int32_t v;
    char t[16];
    c &= 3u;
    if (k == key[c] && face[c] <= 2u)
        return face[c];
    key[c] = k;
    face[c] = 0;
    for (v = sp->lo; v <= sp->hi && face[c] < 2u; v++) {   /* (a few hundred values at most, once) */
        uint32_t f;
        sp->fn(sp, v, t);
        if ((f = tall_face(t)) > face[c])
            face[c] = f;
    }
    return face[c];
}

/* MENU > LARGE, a tall card (ui.c LK_TALL; 57 x LG_CARD_H): which knob it is (a "K1" pill in M, the keycap's colours,
 * the accent while it turns, DIM when the knob does nothing here) and the icon at the right of it; the label in M
 * centred (S when M is too wide); the value centred in L, its figures twice the height of M (M, then S, when L is too
 * wide or the sparse L face lacks a glyph: gen_aa_font.py L_CHARS; #251: for any value the knob shows, sp: one face
 * for all of them, span_face); the unit (S) centred under it; the gauge. The value snaps (no rolling digits). MONO,
 * the knob just turned: the label inverted as on the small cards. */
#ifndef LARGE_HOOK
#define LARGE_HOOK(s, why) ((void)0)                    /* host: a tall card's value and its face (0 L, 1 M: a glyph not
                                                         * in L, 2 M: L too wide, 3 S) */
#endif
#define LG_MY 4                                         /* the K pill: rows 4..21 */
#define LG_MH 18
#define LG_LY 24                                        /* the label's line: M capitals rows 28..38 */
#define LG_VB 49                                        /* the value's band: L capitals rows 49..69 */
#define LG_UY 73                                        /* the unit's line (S capitals rows 76..84) */
#define LG_GY 92                                        /* the gauge, 3 px */
static void draw_column_tall(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc, int32_t ratio,
                             uint32_t icon, int hot, int mot, int32_t kid, const card_span_t *sp)
{
    uint16_t lc = hot ? T_ACCENT : mot ? T_THEME : T_MID;
    const aafont_t *lf = &AF_M, *vf = &AF_L;
    int32_t ly = LG_LY, vy, lw = 0, mw;
    char k[3] = {'K', (char)('1' + c), 0};
    uint32_t ic = mot ? ICON_X_MOTION : icon, isz = 16u;
    cv_begin(COL_W, LG_CARD_H, T_BG);
    cv_rrect(0, 0, COL_W, LG_CARD_H, 4, T_SURF, T_BG);
    {   /* the knob: "K1" .. "K4" on a pill */
        uint16_t fill = hot ? T_ACCENT : label[0] || val[0] ? T_KEY : T_DIM;
        mw = ink_w(&AF_M, k) + 10;
        cv_rrect(5, LG_MY, mw, LG_MH, 5, fill, T_SURF);
        GFX_HOOK_ALIGN(5, LG_MY, 5 + mw, LG_MY + LG_MH, AL_HV, "large card knob pill");
        cv_text_in(5, LG_MY + CAP_IN(M, LG_MH), mw, &AF_M, k, T_INK, fill);
    }
    if (!label[0] && !val[0]) {                         /* a knob that does nothing on this page */
        cv_blit((uint32_t)CARD_X(c), Y_LABEL);
        return;
    }
    if (FELUCCA_ICONS && ic != ICON_NONE && label[0] && (ic - ICON_TRK < NTRK || icon_cell(&isz, ic) >= 0)) {
        GFX_HOOK_ALIGN(0, LG_MY, 0, LG_MY + LG_MH, AL_V, "large card icon on its pill's line");
        cv_icon_in(COL_W - 5 - 16, LG_MY, 16, LG_MH, 16, ic, mot ? (hot ? T_ACCENT : T_THEME) : lc, T_SURF);
    }
    if (label[0]) {
        if ((lw = ink_w(lf, label)) > COL_W - 6) {      /* M too wide: S, on the same capitals' middle */
            lf = &AF_S;
            ly = LG_LY + AF_M_CAP_Y + HALF_UP(AF_M_CAP_H - AF_S_CAP_H) - AF_S_CAP_Y;
            lw = ink_w(lf, label);
        }
        if (hot && T_ACCENT == T_MID) {                 /* MONO: the label inverted, the chip 2 px round its ink */
            int32_t cy = ly + (lf == &AF_M ? AF_M_CAP_Y : AF_S_CAP_Y), chh = lf == &AF_M ? AF_M_CAP_H : AF_S_CAP_H;
            int32_t x0 = HALF_UP(COL_W - lw) - 2;
            cv_rrect(x0, cy - 3, lw + 4, chh + 6, 3, T_ACCENT, T_SURF);
            GFX_HOOK_ALIGN(x0, cy - 3, x0 + lw + 4, cy + chh + 3, AL_HV, "large card label chip (MONO hot)");
            cv_text_in(0, ly, COL_W, lf, label, T_INK, T_ACCENT);
        } else {
            GFX_HOOK_ALIGN(0, 0, COL_W, 0, AL_H, "large card label centred");
            cv_text_in(0, ly, COL_W, lf, label, lc, T_SURF);
        }
    }
    if (kid >= 0) {                                     /* "[OCT+]": the keycap, centred */
        GFX_HOOK_ALIGN(0, LG_VB, COL_W, LG_VB + AF_L_CAP_H, AL_HV, "large card keycap centred");
        cv_keycap(HALF_UP(COL_W - kc_w((uint32_t)kid)), LG_VB + HALF_UP(AF_L_CAP_H - KC_H), (uint32_t)kid,
                  vc == T_ACCENT || vc == T_DIM ? vc : T_KEY, T_INK, T_SURF);
    } else if (val[0]) {
        uint32_t f = tall_face(val), fs = sp->fn ? span_face(c, sp, label) : 0u;
        int why;
        if (fs > f)
            f = fs;                                     /* (the value's own where it needs a smaller one) */
        vf = f == 0u ? &AF_L : f == 1u ? &AF_M : &AF_S;
        why = f == 2u ? 3 : f == 1u ? (!large_face_has(val) ? 1 : 2) : 0;
        LARGE_HOOK(val, why);
        vy = vf == &AF_L ? LG_VB - AF_L_CAP_Y : vf == &AF_M ? LG_VB + HALF_UP(AF_L_CAP_H - AF_M_CAP_H) - AF_M_CAP_Y
                                                          : LG_VB + HALF_UP(AF_L_CAP_H - AF_S_CAP_H) - AF_S_CAP_Y;
        if (vf == &AF_S && ink_w(vf, val) > COL_W - 4) {   /* (a value always fits: the lint reports one cut) */
            cv_text_fit(2, vy, vf, val, vc, T_SURF, COL_W - 4);
        } else {
            GFX_HOOK_ALIGN(0, LG_VB, COL_W, LG_VB + AF_L_CAP_H, AL_HV, "large card value centred");
            cv_text_in(0, vy, COL_W, vf, val, vc, T_SURF);
        }
    }
    if (unit[0]) {
        GFX_HOOK_ALIGN(0, 0, COL_W, 0, AL_H, "large card unit centred");
        cv_text_in(0, LG_UY, COL_W, &AF_S, unit, T_MID, T_SURF);
    }
    if (ratio >= 0) {
        int32_t gw = COL_W - 10, fx = ratio * gw / 1000;
        cv_rrect(5, LG_GY, gw, 3, 1, ux.style ? T_LINE : T_BG, T_SURF);
        cv_rrect(5, LG_GY, fx < 3 ? 3 : fx, 3, 1, hot ? T_ACCENT : vc == T_DIM ? T_DIM : T_THEME, T_BG);
    }
    cv_blit((uint32_t)CARD_X(c), Y_LABEL);
}

/* one card = one knob: [icon] LABEL / value unit / gauge on a SURF card, redrawn only when it changed.
 * The value is M, or S when M is too wide (engine names, long ENUMs); the unit S after it. The gauge is
 * a 3 px rounded bar: BG track, THEME fill. The knob just turned (hot): icon, label, value and gauge in
 * the accent. ratio: 0..1000 for the gauge, -1 = no gauge. icon: ICON_* (icons.c), ICON_AUTO = by label;
 * a label too long to share the card with its icon goes without it. A parameter MOTION drives (card_mot_next):
 * the motion icon in place of its own, in the theme colour; a long label moves it left, up to the card's edge;
 * a label with no room for it at all (or FELUCCA_ICONS=0): the label in the theme colour.
 * vc: the value's colour (T_THEME, T_DIM inactive, T_ACCENT the knob just turned) */
static void draw_column(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc,
                        int32_t ratio, uint32_t icon)
{
    char key[48];
    int hot = c == ui.hot_col && ui.hot_t, named = fmt_named, mot = card_mot_next && label[0], strip, snap;
    uint32_t kind = large_kind();                       /* MENU > LARGE: tall (draw_column_tall), or the label in M */
    uint8_t sig;
    uint16_t lc = hot ? T_ACCENT : T_MID;
    int32_t x, lx = 5, uw, room = COL_W - 8;
    const aafont_t *vf = &AF_M;
    uint32_t n, kn;
    int32_t kid = kc_tag(val, &kn);
    card_span_t sp = card_span;                         /* (#251: what the knob shows, this card only) */
    ann_col(c, label, val, unit);                       /* (Guru-600 1.1: the screen reader, ui_announce.c) */
    if (c < 4u) {                                       /* (1.3: where its value shows big, and not small meanwhile:
                                                         * the two in turn would flicker) */
        big.kx[c] = (int16_t)CARD_X(c);
        big.ky[c] = Y_LABEL;
        big.kw[c] = COL_W;
        big.kh[c] = (int16_t)card_h();
        big.kbg[c] = T_SURF;
        big.kr[c] = 4;
        if (big.kon >> c & 1u) {
            card_span.fn = 0;
            fmt_named = 0;
            card_mot_next = 0;
            return;
        }
    }
    card_span.fn = 0;
    fmt_named = 0;                                      /* (params.c: a name, for this card only) */
    card_mot_next = 0;                                  /* (the same: MOTION, this card only) */
    card_mot = (uint8_t)((card_mot & ~(1u << c)) | (uint32_t)mot << c);
    if (str_eq(unit, label))
        unit = "";                                      /* "BPM 124 BPM", "USB OFF USB": the label says it */
    if (icon == ICON_AUTO)
        icon = icon_for_label(label);
    str_cpy(key, label, 12);                            /* cache key: texts + colour + gauge */
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), val, 14);
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), unit, 8);
    n = str_len(key);
    /* every RGB565 bit: status colours can change with identical text */
    key[n] = (char)('A' + (vc & 15u));
    key[n + 1] = (char)('A' + ((vc >> 4) & 15u));
    key[n + 2] = (char)('A' + ((vc >> 8) & 15u));
    key[n + 3] = (char)('A' + (vc >> 12));
    key[n + 4] = (char)(' ' + (ratio < 0 ? 0 : 1 + ratio * (COL_W - 10) / 1000));   /* the gauge's own pixel (as
                                                        * drawn: gw; ratio / 20 missed a pixel inside a step, #63 soak) */
    key[n + 5] = (char)(icon == ICON_NONE ? '~' : '!' + icon % 90u);
    key[n + 6] = (char)('0' + hot + 2 * mot + 4 * (int)kind);
    key[n + 7] = 0;
    uw = unit[0] ? text_w(&AF_S, unit) + 3 : 0;
    if (text_w(vf, val) + uw > room) {
        vf = &AF_S;
        CARD_HOOK(val, unit);                           /* (host: the values set in S) */
    }
    sig = (uint8_t)str_hash(str_hash(song.sel + TSEL->eng_req * 4u + ux.gen * 64u, label), unit);
    snap = ui.force || sig != ui.roll[c].sig;           /* what the value is of: label, unit, track, engine, palette */
    if (kind == LK_TALL)
        ui.roll[c].from[0] = 0;                         /* (a tall card: no rolling digits) */
    strip = !snap && str_eq(key, ui.col[c]);
    if (strip && !ui.roll[c].from[0])
        return;
    if (strip) {                                        /* rolling: the value strip only */
        cv_begin(COL_W, ROLL_H, T_SURF);
        cv_oy = -ROLL_Y;
    } else {
        char ov[16];                                    /* the value drawn before (in the cache key) */
        const char *k = ui.col[c];
        uint32_t i = 0;
        while (*k && *k != '|')
            k++;
        while (*k && k[1] && k[1] != '|' && i + 1u < sizeof ov)
            ov[i++] = *++k;
        ov[i] = 0;
        ui.roll[c].sig = sig;
        if (!str_eq(ov, val))
            roll_note(c, ov, val, snap || named || vf != &AF_M || kid >= 0 || kind == LK_TALL);
        else if (snap)
            ui.roll[c].from[0] = 0;
        str_cpy(ui.col[c], key, sizeof ui.col[c]);
        if (kind == LK_TALL) {
            draw_column_tall(c, label, val, unit, vc, ratio, icon, hot, mot, kid, &sp);
            return;
        }
        cv_begin(COL_W, COL_H, T_BG);
        cv_rrect(0, 0, COL_W, COL_H, 4, T_SURF, T_BG);
    }
    if (label[0] || val[0]) {
        if (!strip && label[0]) {
            /* MENU > LARGE on a list / graph page or a layer (LK_LABEL): the label in M where it fits the card (its
             * capitals rows 5..15, the icon on them when it fits too), else in S as without LARGE */
            const aafont_t *lf = kind == LK_LABEL && 5 + text_w(&AF_M, label) <= COL_W - 2 ? &AF_M : &AF_S;
            int32_t lw = text_w(lf, label), ix = 5, ly = lf == &AF_M ? 1 : 3;
            int32_t cy = ly + (lf == &AF_M ? AF_M_CAP_Y : AF_S_CAP_Y), chh = lf == &AF_M ? AF_M_CAP_H : AF_S_CAP_H;
            uint32_t ic = mot ? ICON_X_MOTION : icon;
            if (mot && ix + ICON_CELL + ICON_GAP + lw > COL_W - 2)
                ix = COL_W - 2 - lw - ICON_GAP - ICON_CELL;   /* a long label: MOTION's icon moves left */
            if (FELUCCA_ICONS && ic != ICON_NONE && ix >= 1 && ix + ICON_CELL + ICON_GAP + lw <= COL_W - 2) {
                GFX_HOOK_ALIGN(ix, cy, ix, cy + chh, AL_V, "card icon on its label's line");
                lx = ix + cv_icon_in(ix, cy, 0, chh, ICON_CELL, ic,   /* its ink on the label's line */
                                     mot ? (hot ? T_ACCENT : T_THEME) : lc, T_SURF) + ICON_GAP;
            }
            else if (mot)                               /* the label from x 19 (5 + 12 + 2) */
                lc = hot ? T_ACCENT : T_THEME;          /* no room for MOTION's icon: the label says it */
            if (hot && T_ACCENT == T_MID) {             /* MONO: no colour tells the hot knob: its label inverted, */
                int32_t b[4], w;                        /* the chip 2 px round its ink (M: 3 above, 2 below) */
                text_ink(lf, label, b);
                w = b[2] - b[0] + 4;
                if (w > COL_W + 1 - lx - b[0]) w = COL_W + 1 - lx - b[0];
                cv_rrect(lx + b[0] - 2, cy - 3, w, lf == &AF_M ? chh + 5 : 15, 3, T_ACCENT, T_SURF);
                GFX_HOOK_ALIGN(lx + b[0] - 2, cy - 3, lx + b[0] - 2 + w, lf == &AF_M ? cy + chh + 2 : 18, AL_HV,
                               "card label chip (MONO hot)");
                cv_text_fit(lx, ly, lf, label, T_INK, T_ACCENT, COL_W - 2 - lx);
            } else
                cv_text_fit(lx, ly, lf, label, lc, T_SURF, COL_W - 2 - lx);
        }
        if (kid >= 0)                                   /* "[OCT+]": the keycap (accent: it would act; DIM: it would not) */
            x = cv_keycap(5, 20, (uint32_t)kid, vc == T_ACCENT || vc == T_DIM ? vc : T_KEY, T_INK, T_SURF);
        else if (vf == &AF_M) {
            if (!ui.roll[c].from[0] && val[0])
                GFX_HOOK_ALIGN(0, ROLL_Y, COL_W, ROLL_Y + ROLL_H, AL_V, "card value in its roll window");
            x = roll_text(c, 5, 17, val, vc);
        } else
            x = cv_text_fit(5, 20, vf, val, vc, T_SURF, room - uw);
        if (unit[0]) {
            GFX_HOOK_ALIGN(0, 0, 0, vf == &AF_M ? 17 + AF_M.asc : 20 + AF_S.asc, AL_B, "card unit on its value's baseline");
            cv_text_on(x + 3, 20, &AF_S, unit, T_MID, T_SURF);     /* on the value's baseline (S) */
        }
        if (!strip && ratio >= 0) {
            int32_t gw = COL_W - 10, fx = ratio * gw / 1000;
            cv_rrect(5, 38, gw, 3, 1, ux.style ? T_LINE : T_BG, T_SURF);   /* (LINE: no card to cut it from) */
            cv_rrect(5, 38, fx < 3 ? 3 : fx, 3, 1, hot ? T_ACCENT : vc == T_DIM ? T_DIM : T_THEME, T_BG);
        }
    }
    cv_oy = 0;
    cv_blit((uint32_t)CARD_X(c), Y_LABEL + (strip ? ROLL_Y : 0));
}

/* an action's column (act_cols): picked, the OCT+ keycap (accent while it would do something); else "--" */
static void draw_act_column(uint32_t c, const char *label, uint16_t vc, uint32_t icon)   /* icon: ICON_AUTO = by label */
{
    int picked = act_col() == c + 1u;
    draw_column(c, label, picked ? "[OCT+]" : "--", "", picked ? (act_ready() ? T_ACCENT : T_DIM) : vc, -1, icon);
}

/* action pages: the footer's first row says what OCT+ and OCT- do ("OCT+ LOAD   OCT- BACK") */
static void foot_hint(char *a, char *b)
{
    uint32_t c = act_col();
    str_cpy(a, "OCT+ ", 8);
    str_cpy(a + 5, c ? act_name(c - 1u) : "--", 8);
    str_cpy(b, ui.act && cur_page()->graph != GR_PATS ? "OCT- CANCEL" : "OCT- BACK", 16);
}

/* SAVE > USER / PROJECT: EDIT renames the selected slot (ui_name.c); SEQ > AUTOMATION: EDIT deletes the row's
 * record (ui_events.c); 0 = not such a page, 1 an empty slot (PLAY, QUANTIZE, + ADD), 2 used */
static uint32_t foot_rename(void)
{
    uint32_t g = ui.home ? GR_NONE : cur_page()->graph;
    if (g == GR_EVENTS) {
        uint16_t rw[EV_ROWS];
        uint32_t k = ev_cur(rw, 0) >> 8;
        return k == EVK_TOP || k == EVK_QNT || k == EVK_ADD ? 1u : 2u;
    }
    if (g == GR_USER)
        return 1u + (uint32_t)up_used(ui.uslot);
    if (g == GR_SLOTS)
        return 1u + (uint32_t)graph_project_used((uint32_t)song.g[G_SLOT] - 1u);
    return 0;
}

/* the sound's name on the track: a user preset or the engine's preset (b holds 16) */
static void sound_name(const track_t *t, char *b)
{
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    b[0] = 0;
    if (user_of(t) < UP_SLOTS)
        up_name(user_of(t), b);
    else if (e->npresets)
        str_cpy(b, e->presets[t->preset % e->npresets].name, 16);
}

static void draw_foot(void)
{
    char s[48], pn[16], ti[20], ln[24];
    const track_t *t = TSEL;
    uint32_t sig;
    const page_t *pg = cur_page();
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    const char *ename = e->name, *help;
    int32_t x;
    sound_name(t, pn);
    if (ui.home)
        str_cpy(ti, "HOME", sizeof ti);
    else                                               /* page title + number in its family: "ENV DEST 2/2" */
        page_title(ti);
    str_cpy(s, ename, sizeof s);
    s[str_len(s) + 1u] = 0;
    s[str_len(s)] = (char)('1' + song.sel);
    str_cpy(s + str_len(s), pn, 16);
    str_cpy(s + str_len(s), ti, sizeof ti);
    {   /* step markers: the playhead only when it is in the shown bank, the cursor only in SEQ */
        uint32_t ph = song.playing && t->seq_idx / 16u == ui.bank ? t->seq_idx : 0xFFu;
        sig = str_hash(0x9E3779B9u, s) + ph * 97u + (song.seq_mode ? ui.cursor : 0xFFu) * 3001u + steps_hash(t) +
              (ui.home ? 0u : page_icon(pg)) * 7121u +
              ui.bank * 7u + (uint32_t)t->p[P_SLEN] * 13u;
    }
    if (act_cols()) {                                  /* the hint, and whether OCT+ would act */
        char ha[16], hb[16];
        foot_hint(ha, hb);
        sig += str_hash(str_hash(act_ready() ? 7u : 3u, ha), hb) + foot_rename() * 7717u;
    }
    if (grid_on())
        sig += 0x51EDu + (uint32_t)black_held(GK_ACC) * 977u;
    help = ui.help_t && !ui.ml.on ? help_page() : 0;   /* 1.5, HELP ON: the page's hint for ~2 s after it was entered
                                                       * (not while MIDI LEARN shows its line) */
    if (help)
        sig = str_hash(sig + 0x4E1Bu, help);
    if (ui.ml.on && !act_cols()) {                        /* MIDI LEARN (midi_learn.c): what is picked, its CC */
        ml_line(ln);
        sig += str_hash(0x1EA2u, ln);
    }
    sig += (uint32_t)big.son * 0x3C3Bu;               /* (1.3: the name big, or back) */
    if (!ui.force && sig == ui.foot_sig)
        return;
    ui.foot_sig = sig;
    cv_begin(240, H_FOOT, T_BG);
    if (big.son) {                                    /* (1.3: the steps' row empty under the name's big capitals) */
    } else if (help) {                                       /* row 1: the hint in place of the steps or the OCT+ / OCT- hint */
        help_row(help, 2);
    } else if (act_cols()) {                          /* row 1: the OCT+ / OCT- hint in place of the steps */
        char ha[16], hb[16];
        khint_t kh[3];
        uint32_t rn = foot_rename();
        foot_hint(ha, hb);                            /* "OCT+ LOAD", "OCT- BACK": keycaps and their words */
        kh[0] = (khint_t){KC_OCTUP, ha + 5};
        kh[1] = (khint_t){KC_OCTDN, hb + 5};
        if (rn) {                                     /* USER / PROJECT: "EDIT NAME" between them */
            kh[2] = kh[1];
            kh[1] = (khint_t){KC_EDIT, cur_page()->graph == GR_EVENTS ? "DELETE" : "NAME"};
            cv_key_row(8, 232, 2, kh, 3, (act_ready() ? 1u : 0u) | (rn == 2u ? 2u : 0u) | 4u, T_BG);
        } else {
            cv_key_row(8, 232, 2, kh, 2, act_ready() ? 3u : 2u, T_BG);
        }
    } else if (ui.ml.on) {                               /* row 1: MIDI LEARN's line, OCT+ DONE at the right */
        khint_t kh = {KC_OCTUP, "DONE"};
        int32_t kw = kh_w(KC_OCTUP, "DONE");
        cv_free_text(8, 2, &AF_S, ln, T_ACCENT, T_BG, 232 - kw - 8 - 8);
        cv_key_row(232 - kw, 232, 2, &kh, 1, 1u, T_BG);
    } else if (grid_on() && !detail_on()) {          /* row 1: the page, and what the keys do (DETAIL: the steps) */
        char b[16];
        uint32_t len = (uint32_t)t->p[P_SLEN];
        str_cpy(b, "PAGE ", sizeof b);
        fmt_int(b + 5, (int32_t)ui.bank + 1);
        str_cpy(b + str_len(b), "/", 4);
        fmt_int(b + str_len(b), (int32_t)((len + 15u) / 16u));
        cv_text(8, 2, &AF_S, b, T_THEME);
        if (black_held(GK_ACC))
            cv_text_r(232, 2, &AF_S, "ACCENT", T_ACCENT, T_BG);
        else
            cv_key_hint(232 - kh_w(KC_KEYS, "STEPS"), 2, KC_KEYS, "STEPS", 1, T_BG);   /* the keys are the steps */
    } else {
        uint32_t i;
        if ((ui.bank + 1u) * 16u <= (uint32_t)t->p[P_SLEN])
            GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H | AL_CELLS | AL_N(16), "footer step bars centred");
        for (i = 0; i < 16u; i++) {                   /* row 1: the cursor's bank, 16 bars in 4 groups */
            uint32_t si = ui.bank * 16u + i;
            int32_t sx = bar_x(i);                    /* (centred: x 12 .. 228) */
            const step_t *st = &seq_steps(t)[si];
            if (si >= (uint32_t)t->p[P_SLEN])
                continue;
            if (step_on(st))                          /* a note: a bar (accented: the accent) */
                cv_rrect(sx, 1, 9, 11, 2, (st->flags & SF_ACCENT) ? T_ACCENT : T_THEME, T_BG);
            else                                      /* empty: a stub (a tie: brighter) */
                cv_rrect(sx, 9, 9, 3, 1, st->time == ST_TIE ? T_MID : T_RAISE, T_BG);
            if (song.seq_mode && si == ui.cursor)
                cv_rect(sx, 14, 9, 2, T_ACCENT);        /* the step edited */
            else if (song.playing && si == t->seq_idx)
                cv_rect(sx, 14, 9, 2, T_TEXT);          /* the step sounding */
        }
    }
    {   /* row 2: engine icon + name, sound, page title at the right with its icon before it (MIXER, PHRASES, SONG,
         * AUTOMATION); icons: their ink on the names' capitals */
        uint32_t pi = ui.home ? ICON_NONE : page_icon(pg), ei = FELUCCA_ICONS ? engine_icon(ename) : ICON_NONE;
        int32_t r = 232, tx, ex, need = text_w(&AF_S, pn), ew = text_w(&AF_S, ename);
        ex = 8 + (FELUCCA_ICONS ? 12 + 5 : 0) + (ew < 80 ? ew : 80);   /* (where the engine's name ends) */
        tx = r - text_w(&AF_S, ti) - (pi != ICON_NONE ? 16 : 0);
        if (!ui.home && pg->graph == GR_EVENTS && tx - 12 - (ex + 10) < need) {
            str_cpy(ti + 4, ti + 10, sizeof ti - 4);    /* #93: "AUTOMATION 6/6" -> "AUTO 6/6" where the sound's name */
            tx = r - text_w(&AF_S, ti) - (pi != ICON_NONE ? 16 : 0);   /* would be cut (MENU > LARGE) */
        }
        x = 8;
        if (FELUCCA_ICONS) {
            if (ei != ICON_NONE)
                GFX_HOOK_ALIGN(0, 19 + AF_S_CAP_Y, 0, 19 + AF_S_CAP_Y + AF_S_CAP_H, AL_V,
                               "footer icons on the names' line");
            x += cv_icon_in(x, 19 + AF_S_CAP_Y, 0, AF_S_CAP_H, 12, ei, T_MID, T_BG) + 5;
        }
        if (big.son) {                                /* 1.3: the sound just picked, its name big on its own line, */
            int32_t nx = 8, by;                       /* from the line's start (Marc: left, the engine not needed) */
            const aafont_t *bf = large_face_has(pn) && ink_w(&AF_L, pn) <= 224 ? &AF_L : &AF_M;
            const char *nm = pn;
            char num[8];
            uint32_t k = 0;
            while (pn[k] >= '0' && pn[k] <= '9' && k < sizeof num - 1)   /* Guru-600 (24/11/2026, Marc): a P600 sound's */
                num[k] = pn[k], k++;                  /* number always small (S), the name big (L): "251 UNI MONSTER" */
            num[k] = 0;                               /* did not fit in L whole; every number the same size (Marc) */
            if (k && pn[k] == ' ' && large_face_has(pn + k + 1)) {
                nm = pn + k + 1;
                nx = 6;
                bf = ink_w(&AF_S, num) + 4 + ink_w(&AF_L, nm) <= 240 - nx ? &AF_L : &AF_M;
            } else {
                num[0] = 0;
            }
            cv_rect(0, 0, 240, H_FOOT, T_BG);
            by = 19 + AF_S_CAP_Y + AF_S_CAP_H - (bf == &AF_L ? AF_L_CAP_Y + AF_L_CAP_H : AF_M_CAP_Y + AF_M_CAP_H);
            if (num[0]) {                             /* (the number on the name's baseline) */
                cv_text(nx, 19, &AF_S, num, T_MID);
                nx += ink_w(&AF_S, num) + 4;
            }
            cv_text(nx, by, bf, nm, T_TEXT);
            cv_blit(0, Y_FOOT);
            return;
        }
        x = cv_text_fit(x, 19, &AF_S, ename, T_THEME, T_BG, 80);
        cv_free_text(x + 10, 19, &AF_S, pn, T_TEXT, T_BG, tx - 12 - (x + 10));
        if (pi != ICON_NONE) {
            GFX_HOOK_ALIGN(0, 19 + AF_S_CAP_Y, 0, 19 + AF_S_CAP_Y + AF_S_CAP_H, AL_V,
                           "footer icons on the names' line");
            cv_icon_in(tx, 19 + AF_S_CAP_Y, 0, AF_S_CAP_H, 12, pi, T_MID, T_BG);
        }
        cv_text_r(r, 19, &AF_S, ti, T_MID, T_BG);
    }
    cv_blit(0, Y_FOOT);
}
/* the EDIT layer's cards (ui_layer.c): ENG (the engine), No. (its sounds: KNOB 2's list), FAV, an empty card */
static void engine_columns(void)
{
    uint32_t total, cur = eng_list_pos(&total), e = TSEL->eng_req % NENGINES;
    char val[8], u[8];
    fmt_int(val, (int32_t)cur + 1);
    str_cpy(u, "/", 8);
    fmt_int(u + 1, (int32_t)total);
    draw_column(0, "ENG", ENGINES[e]->name, "", VAL(0u), (int32_t)eng_rank(e) * 1000 / (NENG_SHOWN > 1 ? NENG_SHOWN - 1 : 1),
                engine_icon(ENGINES[e]->name));
    draw_column(1, "No.", val, u, VAL(1u), total > 1u ? (int32_t)(cur * 1000u / (total - 1u)) : 0, ICON_NONE);
    draw_column(2, "FAV", preset_favorite() ? "ON" : "OFF", "", VAL(2u), -1, ICON_X_STAR);
    draw_column(3, "", "", "", T_THEME, -1, ICON_NONE);
}
#if FELUCCA_P600
/* P600's look (on a P600 track, its sound pages): each page a section of the Prophet-600's panel, a thin frame with
 * its title set into the top rule, four black knobs with a cream index over the dots of a 0..10 scale, the value's
 * arc, the label and the value; one colour per family (oscillators orange, filter red, envelopes pink, POLY-MOD
 * violet, LFO cyan, voice green). It takes the cards' and the panel's place (y 26 .. 198): draw_columns draws it,
 * draw_graph leaves it. A knob is redrawn when what it shows changes; the frame when the page or the palette does */
typedef struct { const char *page, *title; uint8_t fam; } p6pg_t;
enum { P6F_OSC, P6F_FLT, P6F_ENV, P6F_PM, P6F_LFO, P6F_VCE, P6F_EXT, P6F_MPH };
static const uint16_t P6_FAM_C[] = {RGB(244, 150, 56), RGB(255, 80, 70), RGB(250, 124, 196), RGB(168, 132, 255),
                                    RGB(80, 200, 232), RGB(140, 216, 108), RGB(255, 228, 40), RGB(64, 224, 180)};   /* (Guru-600 MORPH: aqua) */   /* EXTRAS (not on the
                                                                     * Prophet-600): a vivid lemon, apart from the orange */   /* orange, red, pink, violet, cyan,
                                                                               * green: six apart */
static const p6pg_t P6_PAGES[] = {
    {"EDIT 1", "OSCILLATORS", P6F_OSC}, {"OSC 2", "OSCILLATORS 2", P6F_OSC}, {"MIXER", "MIXER  GLIDE  UNISON", P6F_OSC},
    {"FILTER", "FILTER", P6F_FLT}, {"FLT ENV", "FILTER ENVELOPE", P6F_ENV}, {"ENV", "AMPLIFIER", P6F_ENV},
    {"POLY MOD", "POLY-MOD", P6F_PM}, {"LFO", "LFO", P6F_LFO}, {"LFO 2", "LFO 2", P6F_LFO},
    {"LFO DEST", "LFO DESTINATION", P6F_LFO}, {"VOICE", "VOICE", P6F_VCE}, {"VOICE 2", "VOICE 2", P6F_VCE},
    {"VOICE 3", "VOICE 3", P6F_VCE}, {"EXTRAS", "EXTRAS", P6F_EXT}, {"EXTRAS 2", "EXTRAS 2", P6F_EXT}, {"LFO B", "LFO B", P6F_LFO}, {"MORPH", "MORPH", P6F_MPH},
};
/* the panel's words for the short labels (when they fit a knob's 57 px) */
static const char *const P6_LONG[][2] = {
    {"A WAV", "SHAPE A"}, {"B WAV", "SHAPE B"}, {"A FRQ", "FREQ A"}, {"B FRQ", "FREQ B"}, {"CUT", "CUTOFF"},
    {"RES", "RESONANCE"}, {"MIX", "MIXER"}, {"FENV", "ENV AMT"}, {"ATK", "ATTACK"}, {"DEC", "DECAY"},
    {"SUS", "SUSTAIN"}, {"REL", "RELEASE"}, {"A PW", "PW A"}, {"B PW", "PW B"}, {"B FIN", "FINE B"},
    {"PM EN", "FIL ENV"}, {"PM B", "OSC B"}, {"PM DS", "DEST"}, {"KBD", "KEYBOARD"},
    {"GLD", "GLIDE"}, {"VCE", "VOICES"}, {"VINT", "VINTAGE"}, {"AMT4", "WHEEL"}, {"AMT3", "VEL>FLT"},
    {"DTUNE", "DETUNE"}, {"HPF", "HIGH-PASS"}, {"POLY", "POLYPHONY"},
};
static const p6pg_t *p6ui_page(void)                   /* the P600 look's page shown, 0 = Felucca's own */
{
    uint32_t i;
    if (ui.home || TSEL->eng_req % NENGINES != ENGI_P600)
        return 0;
    if (g3_kind())                                   /* (MENU > DISPLAY > 3D: the cards and the curve, ui_graph3d.c) */
        return 0;
    if (cur_page()->graph == GR_TRK)                 /* (the tracks' MIXER, HOME's second page: Felucca's, not the panel's) */
        return 0;
    for (i = 0; i < NELEM(P6_PAGES); i++)
        if (str_eq(cur_page()->title, P6_PAGES[i].page))
            return &P6_PAGES[i];
    return 0;
}
static uint32_t p6_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v)
        b >>= 2;
    while (b) {
        if (v >= r + b) {
            v -= r + b;
            r = (r >> 1) + b;
        } else {
            r >>= 1;
        }
        b >>= 2;
    }
    return r;
}
static uint32_t p6_atan(int32_t y, int32_t x)          /* the angle of (x, y), y down: 0..1023 a turn, clockwise */
{
    int32_t ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, z, u;
    if (!ax && !ay)
        return 0;
    z = ax >= ay ? ay * 256 / ax : ax * 256 / ay;      /* 0..256 */
    u = (z >> 1) + ((44 * z * (256 - z)) >> 16);       /* atan(z) in 1/1024 turn (0..128) */
    if (ax < ay)
        u = 256 - u;
    return (uint32_t)(x >= 0 ? (y >= 0 ? u : 1024 - u) : (y >= 0 ? 512 - u : 512 + u)) & 1023u;
}
/* a knob of radius r at (cx, cy) on the canvas: ratio 0..1000 (-1: none), col the family's; bip: the arc from the
 * middle (a bipolar value: 0 at the top) */
static void p6_knob(int32_t cx, int32_t cy, int32_t r, int32_t ratio, uint16_t col, int bip)
{
    const uint16_t body = RGB(20, 19, 18), cap = RGB(34, 32, 30), rim = RGB(78, 74, 68), dot = RGB(140, 134, 122);
    uint32_t sweep = ratio < 0 ? 0u : (uint32_t)ratio * 853u / 1000u;  /* 300 deg = 853 / 1024 */
    uint32_t a0 = bip ? (sweep < 426u ? sweep : 426u) : 0u, a1 = bip ? (sweep < 426u ? 426u : sweep) : sweep;
    int32_t x, y, k;
    for (y = -r - 2; y <= r + 2; y++)
        for (x = -r - 2; x <= r + 2; x++) {
            int32_t d4 = (int32_t)p6_isqrt((uint32_t)(x * x + y * y) * 16u);   /* the distance, 1/4 px */
            if (d4 <= r * 4 + 2) {                     /* the knob: its cap, its rim, its body */
                uint16_t c = d4 <= r * 3 ? cap : d4 >= r * 4 - 4 ? rim : body;
                if (d4 >= r * 4 - 9 && a1 > a0) {      /* the value's arc, on the knob's edge (2 px of it) */
                    uint32_t a = (p6_atan(y, x) + 1024u - 341u) & 1023u;       /* from 120 deg */
                    if (a >= a0 && a <= a1)
                        c = d4 <= r * 4 - 8 ? ux_mix(c, col, 50) : col;
                }
                if (d4 > r * 4 - 2)
                    c = ux_mix(cv_bg, c, (r * 4 + 2 - d4) * 25);
                cv_pset(cx + x, cy + y, c);
            }
        }
    for (k = 0; k <= 10; k++) {                        /* the scale's dots, 0..10 over 300 deg */
        uint32_t ph = (341u + (uint32_t)k * 85u + 1u) << 22;
        int32_t dx = (sine_i(ph + 0x40000000u) * (r + 4)) >> 15, dy = (sine_i(ph) * (r + 4)) >> 15;   /* close round
                                                                                     * the knob */
        cv_pset(cx + dx, cy + dy, dot);
        cv_pset(cx + dx + 1, cy + dy, ux_mix(cv_bg, dot, 50));
        cv_pset(cx + dx, cy + dy + 1, ux_mix(cv_bg, dot, 50));
    }
    if (ratio >= 0) {                                  /* the index, cream */
        uint32_t ph = (341u + sweep) << 22;
        int32_t c0 = sine_i(ph + 0x40000000u), s0 = sine_i(ph);
        cv_line(cx + ((c0 * r / 4) >> 15), cy + ((s0 * r / 4) >> 15), cx + ((c0 * r * 9 / 10) >> 15),
                cy + ((s0 * r * 9 / 10) >> 15), T_TEXT);
        cv_line(cx + ((c0 * r / 4) >> 15) + 1, cy + ((s0 * r / 4) >> 15), cx + ((c0 * r * 9 / 10) >> 15) + 1,
                cy + ((s0 * r * 9 / 10) >> 15), T_TEXT);
    }
}
#define P6_Y0 26                                       /* the section: y 26 .. 198 */
#define P6_Y1 198
#define P6_KW 57                                       /* a knob's column */
#define P6_KH 124
#define P6_KY 64                                       /* its top: the knob, label and value (~95 px)
                                                        * centred in the frame's inside (42 .. 190) */
#define P6_R 6                                         /* the frame's corners */
/* a quarter of a 2 px circle (radii P6_R - 1 .. P6_R, the rules' 2 px inward) centred at (cx, cy), anti-aliased:
 * qx, qy (+-1) its quadrant */
static void p6_arc(int32_t cx, int32_t cy, int32_t qx, int32_t qy, uint16_t col)
{
    int32_t dx, dy;
    for (dy = 0; dy <= P6_R + 1; dy++)
        for (dx = 0; dx <= P6_R + 1; dx++) {
            int32_t e = (int32_t)p6_isqrt((uint32_t)(dx * dx + dy * dy) * 16u) - (P6_R * 4 - 2);   /* 1/4 px */
            if (e < 0)
                e = -e;
            if (e <= 3)
                cv_pset(cx + qx * dx, cy + qy * dy, col);
            else if (e < 6)
                cv_pset(cx + qx * dx, cy + qy * dy, ux_mix(cv_bg, col, (6 - e) * 33));
        }
}
static void p6ui_text_c(int32_t cx, int32_t ymid, const aafont_t *f, const char *str, uint16_t c)
{
    int32_t capy = f == &AF_M ? AF_M_CAP_Y : AF_S_CAP_Y, caph = f == &AF_M ? AF_M_CAP_H : AF_S_CAP_H;
    cv_text(cx - text_w(f, str) / 2, ymid - capy - caph / 2, f, str, c);
}
/* Guru-600, MORPH in the panel's frame: its three values as small knobs (MUTATE's amount, B's place, MORPH), then A
 * and B by name, the slider and the bars; drawn again every other frame (the bars glide) */
static void p6ui_morph(uint16_t col)
{
    static const char *const LB[4] = {"SOUND A", "SOUND B", "MORPH", "MUTATE"};
    int32_t v[4], c;
    char t[8];
    if (ui.mph_trk && (TSEL->preset != ui.mph_apre || TSEL->user != ui.mph_auser)) {  /* (another sound A loaded, PRESETS: the morph where it was, */
        uint32_t at = ui.mph_pos;                     /* from it) */
        ui.mph_pos = 0;
        ui.mph_trk = 0;
        if (at)
            mph_set(ui.mph_b, at);
    }
    if (!ui.force && (ui.frame & 1u))
        return;
    v[0] = (int32_t)mph_a_code() * 1000 / (254 + UP_SLOTS);
    v[1] = (int32_t)ui.mph_b * 1000 / (254 + UP_SLOTS);
    v[2] = (int32_t)ui.mph_pos * 10;
    v[3] = (int32_t)ui.mph_amt * 1000 / 127;
    cv_begin(228, 60, T_BG);                          /* (two strips: a canvas holds less than the whole inside) */
    for (c = 0; c < 4; c++) {
        int32_t cx = 29 + c * 57;
        int hot = (uint32_t)c == ui.hot_col && ui.hot_t;
        p6_knob(cx, 16, 13, v[c], col, 0);
        if (c < 2)
            mph_label(t, c == 0 ? mph_a_code() : ui.mph_b);
        else
            fmt_int(t, c == 2 ? (int32_t)ui.mph_pos : (int32_t)ui.mph_amt * 100 / 127);
        if (c >= 2)
            str_cpy(t + str_len(t), " %", 3);
        p6ui_text_c(cx, 38, &AF_S, LB[c], hot ? col : T_TEXT);
        p6ui_text_c(cx, 52, &AF_S, t, hot ? T_ACCENT : col);
    }
    cv_blit(6, 43);
    cv_begin(228, 84, T_BG);
    graph_p6morph(0, T_BG, col);
    cv_blit(6, 104);
}
static void p6ui_draw(const p6pg_t *pp)
{
    static uint32_t sig_frame, sig_k[4];
    const page_t *pg = cur_page();
    uint16_t col = P6_FAM_C[pp->fam];
    uint32_t c, nk, sf = str_hash(ux.gen * 131u + song.sel, pp->title);
    int32_t x0;
    if (ui.force || sf != sig_frame) {                 /* the frame: rules with rounded corners (as the panel's
                                                         * sections), the title in ExtraBold (T) in the top one */
        int32_t tw = text_w(&AF_T, pp->title);
        sig_frame = sf;
        sig_k[0] = sig_k[1] = sig_k[2] = sig_k[3] = 0;
        lcd_fill(0, P6_Y0, 240, P6_Y1 - P6_Y0, T_BG);
        cv_begin(240, 16, T_BG);                       /* the top: its rule at y 8 (screen 36), the corners down */
        cv_rect(4 + P6_R, 8, 116 - tw / 2 - 6 - P6_R, 2, col);   /* 2 px rules */
        cv_rect(124 + tw / 2 + 2, 8, 236 - P6_R - (124 + tw / 2 + 2), 2, col);
        p6_arc(4 + P6_R, 8 + P6_R, -1, -1, col);
        p6_arc(235 - P6_R, 8 + P6_R, 1, -1, col);
        cv_text(120 - tw / 2, 8 - AF_T_CAP_Y - AF_T_CAP_H / 2, &AF_T, pp->title, col);   /* T: Inter Tight ExtraBold */
        cv_blit(0, P6_Y0 + 2);
        cv_begin(240, P6_R + 2, T_BG);                 /* the bottom: its rule at y P6_R (screen P6_Y1 - 4) */
        cv_rect(4 + P6_R, P6_R - 1, 232 - 2 * P6_R, 2, col);
        p6_arc(4 + P6_R, 0, -1, 1, col);
        p6_arc(235 - P6_R, 0, 1, 1, col);
        cv_blit(0, P6_Y1 - 4 - P6_R);
        lcd_fill(4, P6_Y0 + 2 + 8 + P6_R + 1, 2, P6_Y1 - 4 - P6_R - (P6_Y0 + 2 + 8 + P6_R + 1), col);
        lcd_fill(234, P6_Y0 + 2 + 8 + P6_R + 1, 2, P6_Y1 - 4 - P6_R - (P6_Y0 + 2 + 8 + P6_R + 1), col);
    }
    if (pp->fam == P6F_MPH) {                         /* Guru-600: MORPH's own inside (ui_graph.c graph_p6morph) */
        p6ui_morph(col);
        return;
    }
    for (c = 0, nk = 0; c < 4u; c++)                  /* the knobs the page has (fewer than 4: centred) */
        nk += pg->id[c] != 0xFFu;
    x0 = (240 - (int32_t)nk * P6_KW) / 2;
    for (c = 0; c < 4u; c++) {
        int16_t *vp;
        const param_desc_t *d = page_desc(pg, c, &vp);
        char val[24], txt[32];
        const char *unit, *lab;
        uint32_t i, sk;
        int hot = c == ui.hot_col && ui.hot_t;
        int32_t ratio;
        if (!d || !vp) {                               /* an empty slot: nothing */
            sig_k[c] = 1u;                             /* (the frame's fill cleared its place) */
            continue;
        }
        param_format(d, *vp, val, &unit);
        ratio = RATIO(d, enum_rank(d, *vp));
        lab = d->label;
        for (i = 0; i < NELEM(P6_LONG); i++)
            if (str_eq(lab, P6_LONG[i][0]) && text_w(&AF_S, P6_LONG[i][1]) <= P6_KW - 4) {
                lab = P6_LONG[i][1];
                break;
            }
        str_cpy(txt, val, sizeof txt);
        if (unit[0] && !str_eq(unit, d->label)) {
            str_cpy(txt + str_len(txt), " ", 2);
            str_cpy(txt + str_len(txt), unit, 8);
        }
        ann_col(c, lab, txt, "");                      /* (the screen reader) */
        big.kx[c] = (int16_t)(x0 + (int32_t)c * P6_KW); /* (1.3: its value big under the knob, not small meanwhile) */
        big.ky[c] = P6_KY + 78;
        big.kw[c] = P6_KW;
        big.kh[c] = 28;
        big.kbg[c] = T_BG;
        big.kr[c] = 0;
        sk = str_hash(str_hash(sf + (uint32_t)ratio * 7u + (uint32_t)hot * 1000003u + (big.kon >> c & 1u) * 77u, lab),
                      txt) | 2u;
        if (!ui.force && sk == sig_k[c])
            continue;
        sig_k[c] = sk;
        cv_begin(P6_KW, P6_KH, T_BG);
        p6_knob(P6_KW / 2, 30, 18, ratio, col, d->min < 0);
        p6ui_text_c(P6_KW / 2, 72, &AF_S, lab, hot ? col : T_TEXT);
        if (!(big.kon >> c & 1u))
            p6ui_text_c(P6_KW / 2, 90, text_w(&AF_M, txt) <= P6_KW - 2 ? &AF_M : &AF_S, txt, hot ? T_ACCENT : col);
        cv_blit((uint32_t)(x0 + (int32_t)c * P6_KW), P6_KY);
    }
}
static uint8_t p6ui_was;                               /* the last frame was the P600 look (leaving it: redraw all) */
static int p6ui_active(void) { return p6ui_page() != 0; }
#endif

static void draw_columns(void)
{
    uint32_t c;
    char val[12];
    const char *unit;
    (void)motion_mask(song.sel, card_mot_mask);       /* (PLAY OFF: no scan) */
#if FELUCCA_P600
    {
        const p6pg_t *pp = p6ui_page();
        if (pp) {                                      /* the Prophet-600's panel (above) */
            p6ui_draw(pp);
            p6ui_was = 1;
            for (c = 0; c < ROLL_BPM; c++)             /* (no cards drawn: their rolling digits end here) */
                ui.roll[c].from[0] = 0;
            return;
        }
        if (p6ui_was) {                                /* back to Felucca's cards: everything again */
            p6ui_was = 0;
            ui.force = 1;
            draw_frame();
        }
    }
#endif
    if (ui.home) {
        for (c = 0; c < 4u; c++) {
            int16_t *vp;
            const param_desc_t *d = home_param(c, &vp);
            param_format(d, *vp, val, &unit);
            card_mot_of(vp);
            card_span_of(d);
            if (home_levels())                         /* 1.5: T1..T4 LEVEL, the track's cushion, muted: DIM */
                draw_column(c, "LEVEL", val, unit, trk[c].p[P_MUTE] ? T_DIM : VAL(c), RATIO(d, *vp), trk_icon(c, 1));
            else
                draw_column(c, d->label, val, unit, VAL(c), RATIO(d, enum_rank(d, *vp)), param_icon(d, *vp));
        }
        return;
    }
    if (cur_page()->graph == GR_LAUNCH) {           /* (Guru-600 1.8) when a switch comes in */
        static const char *const WHEN[4] = {"LOOP", "BAR", "BEAT", "NOW"};
        draw_column(0, "LAUNCH", WHEN[lists.launch % 4u], "", VAL(0u), -1, ICON_X_SONG);
        for (uint32_t c = 1; c < 4u; c++)              /* (the other three empty: not the SONG page's left behind) */
            draw_column(c, "", "", "", T_THEME, -1, ICON_NONE);
        return;
    }
    if (cur_page()->graph == GR_FOLLOW) {           /* (Guru-600 1.8) FOLLOW, MODE, NOTE (the chord follow) */
        static const char *const MODES[3] = {"KEY", "SCALE", "FIT"}, *const NOTES[4] = {"ROOT", "LOW", "HIGH", "LAST"};
        const fol_t *f = &fol[song.sel % NTRK];
        if (f->src) { val[0] = 'T'; val[1] = (char)('0' + f->src); val[2] = 0; }
        else str_cpy(val, "OFF", sizeof val);
        draw_column(0, "FOLLOW", val, "", f->src ? VAL(0u) : T_DIM, -1, trk_icon(f->src ? f->src - 1u : song.sel % NTRK, 1));
        draw_column(1, "MODE", MODES[f->mode % 3u], "", f->src ? VAL(1u) : T_DIM, -1, ICON_AUTO);
        draw_column(2, "NOTE", NOTES[f->note % 4u], "", f->src && f->mode != FOL_FIT ? VAL(2u) : T_DIM, -1, ICON_AUTO);
        draw_column(3, "", "", "", T_THEME, -1, ICON_NONE);   /* (1.9: empty, not the page before's card, nor its roll) */
        return;
    }
    if (cur_page()->graph == GR_SONG) {             /* (Guru-600 1.8) ENTRY, PATTERN (the pick, or the entry's), REPS, SONG */
        uint32_t k = song.sel % NTRK, e = ui.song_row % NENT, p = lists.pat[k][e], r = lists.reps[k][e];
        static const char *const SONGS[3] = {"OFF", "ON", "ONCE"};
        val[0] = (char)('A' + e); val[1] = 0;
        draw_column(0, "ENTRY", val, "", VAL(0u), -1, trk_icon(k, 1));
        if (ls_pick != PICK_NONE && (ls_pick < 1 || ls_pick > (int32_t)PL_N))
            str_cpy(val, ls_pick_name(ls_pick), sizeof val);
        else {
            uint32_t n = ls_pick != PICK_NONE ? (uint32_t)ls_pick : p;
            if (n >= 1u && n <= PL_N) pat_num(val, n);
            else str_cpy(val, n == ENT_REST ? "REST" : "--", sizeof val);
        }
        draw_column(1, "PATTERN", val, "", ls_pick != PICK_NONE ? VAL(1u) : p ? VAL(1u) : T_DIM, -1, ICON_X_PATTERN);
        if (r >= REPS_CHAIN) str_cpy(val, "CHAIN", sizeof val);
        else { fmt_int(val, (int32_t)r + 1); str_cpy(val + str_len(val), "X", 2); }
        draw_column(2, "REPS", val, "", p ? VAL(2u) : T_DIM, -1, ICON_AUTO);
        draw_column(3, "SONG", SONGS[lists.song % 3u], "", VAL(3u), -1, ICON_X_SONG);
        return;
    }
    if (cur_page()->graph == GR_EVENTS) {              /* AUTOMATION (ui_events.c): ROW STEP PARAM VALUE */
        const track_t *t = TSEL;
        uint16_t rw[EV_ROWS];
        uint32_t n, c = ev_cur(rw, &n), r = ev_row(n), k = c >> 8, step, id;
        int16_t v;
        char nm[12];
        const param_desc_t *d;
        if (k == EVK_TOP) {                            /* PLAY: the counts, PLAY ON / OFF (OCT+: CLEAR) */
            draw_column(0, "ROW", "ALL", "", VAL(0u), -1, ICON_AUTO);
            fmt_int(val, (int32_t)(motion_count(t) - motion_lock_count(t)));
            draw_column(1, "EVENT", val, "", T_MID, -1, ICON_NONE);
            fmt_int(val, (int32_t)motion_lock_count(t));   /* parameter locks (SEQ > STEP: a step held, a knob) */
            draw_column(2, "LOCK", val, "", T_MID, -1, ICON_NONE);
            draw_column(3, "PLAY", motion_enabled(t) ? "ON" : "OFF", "", VAL(3u), -1, motion_icon());
            return;
        }
        if (k == EVK_QNT) {                            /* QUANTIZE (1.2): the steps with a NUDGE, QNTZ ON / OFF */
            draw_column(0, "ROW", "ALL", "", VAL(0u), -1, ICON_AUTO);
            fmt_int(val, (int32_t)ev_nudged(t));
            draw_column(1, "NUDGED", val, "", T_MID, -1, ICON_NONE);
            draw_column(2, "", "", "", T_THEME, -1, ICON_NONE);
            draw_column(3, "QNTZ", t->p[P_SQNT] ? "ON" : "OFF", "", VAL(3u), -1, ICON_QUANTIZE);
            return;
        }
        if (k == EVK_ADD) {
            ev_fix();
            str_cpy(val, "ADD", sizeof val);
        } else {                                       /* "3/7": the rows between QUANTIZE and + ADD */
            fmt_int(val, (int32_t)r - 1);
            str_cpy(val + str_len(val), "/", 4);
            fmt_int(val + str_len(val), (int32_t)n - 3);
        }
        step = ev_step_of(c);
        id = k == EVK_REC ? MOTION_ID(&motion.event[c & 0xFFu]) : k == EVK_ADD ? ui.ev_id :
             k == EVK_CHANCE ? EV_CHANCE : k == EVK_RATCH ? EV_RATCH : k == EVK_VEL ? EV_VEL : EV_NUDGE;
        draw_column(0, "ROW", val, "", VAL(0u), -1, ICON_AUTO);
        fmt_int(val, (int32_t)step + 1);
        draw_column(1, "STEP", val, "", k != EVK_ADD || step < (uint32_t)t->p[P_SLEN] ? VAL(1u) : T_DIM, -1, ICON_AUTO);
        if (!ev_id_ok(t, id)) {
            draw_column(2, "PARAM", "--", "", T_DIM, -1, ICON_AUTO);
            draw_column(3, "VALUE", "--", "", T_DIM, -1, ICON_AUTO);
            return;
        }
        ev_name(t, id, nm);
        draw_column(2, "PARAM", nm, "", k == EVK_REC || k == EVK_ADD ? VAL(2u) : T_MID, -1, ICON_AUTO);
        if (id == EV_NUDGE) {                          /* a step's NUDGE (1.2): "+3 /16", DIM where it does not play */
            const step_t *cs = &t->step[step % NSTEP];
            int32_t sv = k == EVK_ADD ? ev_sadd(EVK_NUDGE) : step_nudge(cs);
            ev_nudge_fmt(val, sv);
            draw_column(3, "VALUE", val, "/16", k != EVK_ADD && ev_nudge_plays(t, cs) ? VAL(3u) : T_DIM, (sv + 8) * 66,
                        ICON_AUTO);
            return;
        }
        if (id == EV_VEL) {                            /* a step's VEL (1.5): 1..127, DIM where it does not play; */
            const step_t *cs = &t->step[step % NSTEP];  /* + ADD: the rows shown or not */
            int32_t sv = ev_sval(cs, EVK_VEL);
            if (k == EVK_ADD) {
                draw_column(3, "ROWS", ui.ev_vel ? "SHOWN" : "HIDDEN", "", T_DIM, -1, ICON_AUTO);
                return;
            }
            fmt_int(val, sv);
            draw_column(3, "VALUE", val, "", ev_vel_plays(cs) ? VAL(3u) : T_DIM, sv * 1000 / 127, ICON_LEVEL);
            return;
        }
        if (id == EV_CHANCE || id == EV_RATCH) {       /* a step's CHANCE (the die) / RATCH; + ADD: what it adds */
            const step_t *cs = &t->step[step % NSTEP];
            uint32_t sk = ev_skind(id), sv = (uint32_t)(k == EVK_ADD ? ev_sadd(sk) : ev_sval(cs, sk));
            int plays = sk == EVK_CHANCE || (cs->time == ST_NOTE && (cs->n || cs->hit));   /* (RATCH does nothing on a
                                                                                            * REST, a TIE, empty: DIM) */
            const char *u = "";
            if (sk == EVK_CHANCE) {                    /* (1.5.5: a condition, "1:4") */
                u = ev_chance_fmt(val, (int32_t)sv);
            } else {
                val[0] = 'x';                          /* x1 .. x4 */
                val[1] = (char)('0' + sv);
                val[2] = 0;
            }
            draw_column(3, sk == EVK_CHANCE && sv > 100u ? "COND" : "VALUE", val, u, k != EVK_ADD && plays ? VAL(3u) : T_DIM,
                        sk == EVK_CHANCE ? (sv > 100u ? (int32_t)(sv - 100u) * 1000 / (int32_t)NCOND : (int32_t)sv * 10) :
                        ((int32_t)sv - 1) * 333, sk == EVK_CHANCE ? ICON_PROB : ICON_X_REPEAT);
            return;
        }
        v = k == EVK_REC ? motion.event[c & 0xFFu].value : motion_base_value(t, id);
        d = track_desc(t, id);
        param_format(d, v, val, &unit);
        draw_column(3, k == EVK_ADD ? "VALUE" : (motion.event[c & 0xFFu].param & MOTION_LOCK) ? "LOCK" : "AUTO", val, unit,
                    k != EVK_ADD ? VAL(3u) : T_DIM, RATIO(d, enum_rank(d, v)), param_icon(d, v));
        return;
    }
    if (cur_page()->graph == GR_TOOLS) {
        static const char *const labels[] = {"PAT", "SOUND", "LIST", "SONG"};   /* (Guru-600 1.8: the lists) */
        static const uint8_t icons[] = {ICON_AUTO, ICON_AUTO, ICON_X_SONG, ICON_X_SONG};   /* ROW, SONG: the song's */
        for (c = 0; c < 4u; c++)                       /* (1.5.5: KNOB 2 on past INIT, CLEAN) */
            draw_act_column(c, c == 1u && ui.tl_clean && act_col() == 2u ? "CLEAN" : labels[c], VAL(c), icons[c]);
        return;
    }
    if (cur_page()->scope == SC_TRK) {                 /* LEVEL PAN REV MUTE of the selected track */
        const track_t *t = TSEL;
        uint32_t lvl = trk_level(song.sel);
        param_format(&TP[P_LEVEL], (int32_t)lvl, val, &unit);   /* (0: OFF) */
        card_mot_of(&TSEL->p[P_LEVEL]);
        card_span_of(&TP[P_LEVEL]);
        draw_column(0, "LEVEL", val, unit, lvl && !t->p[P_MUTE] ? VAL(0u) : T_DIM, (int32_t)lvl * 1000 / 127, ICON_AUTO);
        param_format(&TP[P_PAN], t->p[P_PAN], val, &unit);
        card_mot_of(&TSEL->p[P_PAN]);
        card_span_of(&TP[P_PAN]);
        draw_column(1, "PAN", val, unit, VAL(1u), RATIO(&TP[P_PAN], t->p[P_PAN]), param_icon(&TP[P_PAN], t->p[P_PAN]));
        param_format(&TP[P_REV], t->p[P_REV], val, &unit);
        card_mot_of(&TSEL->p[P_REV]);
        card_span_of(&TP[P_REV]);
        draw_column(2, "REV", val, unit, VAL(2u), RATIO(&TP[P_REV], t->p[P_REV]), ICON_AUTO);
        draw_column(3, "MUTE", t->p[P_MUTE] ? "ON" : "OFF", "", t->p[P_MUTE] ? T_ACCENT : VAL(3u), -1, ICON_AUTO);
        return;
    }
    if (cur_page()->graph == GR_BROWSE) {
        uint32_t total, cur = preset_pos(&total);
        char u[8];
        if (cur < total) fmt_int(val, (int32_t)cur + 1);
        else str_cpy(val, "--", 8);
        str_cpy(u, "/", 8);
        fmt_int(u + 1, (int32_t)total);
        draw_column(0, "No.", val, u, VAL(0u), -1, ICON_NONE);
        draw_column(1, "ENG", ENGINES[TSEL->eng_req]->name, "", VAL(1u), -1, engine_icon(ENGINES[TSEL->eng_req]->name));
        draw_column(2, "FAV", preset_favorite() ? "ON" : "OFF", "", VAL(2u), -1, ICON_X_STAR);
        draw_column(3, "LIST", list_name(list_mode()), "", VAL(3u), -1, ICON_X_FOLDER);
        return;
    }
    if (cur_page()->graph == GR_PATS) {                  /* PAT, then LOAD (a GO button) */
        uint32_t n = pat_count(), k = pat_pick();
        char tag[4], nm[13];
        pat_label(k, tag, nm);
        draw_column(0, "PAT", tag, "", VAL(0u), (int32_t)k * 1000 / (int32_t)(n > 1u ? n - 1u : 1u), ICON_X_PATTERN);
        draw_act_column(1, "LOAD", T_THEME, ICON_AUTO);
        draw_column(2, "", "", "", T_THEME, -1, ICON_AUTO);
        draw_column(3, "", "", "", T_THEME, -1, ICON_AUTO);
        return;
    }
#if FELUCCA_P600
    if (cur_page()->graph == GR_P6PLACE) {               /* Guru-600: PLACE, then ORIG and SAVE */
        int kept = p6_find(ui.p6place) >= 0;
        fmt_int(val, (int32_t)ui.p6place + 1);
        draw_column(0, "PLACE", val, "", VAL(0u), (int32_t)ui.p6place * 1000 / 254, ICON_AUTO);
        draw_column(1, "", "", "", T_THEME, -1, ICON_AUTO);
        draw_act_column(2, "ORIG", kept ? T_THEME : T_DIM, ICON_AUTO);
        draw_act_column(3, "SAVE", T_THEME, ICON_AUTO);
        return;
    }
    if (cur_page()->graph == GR_P6MORPH) {               /* Guru-600: MUTATE (its amount), B, MORPH */
        fmt_int(val, (int32_t)ui.mph_amt * 100 / 127);
        draw_column(0, "MUTATE", val, "%", VAL(0u), (int32_t)ui.mph_amt * 1000 / 127, ICON_AUTO);
        mph_label(val, ui.mph_b);
        draw_column(1, "B", val, "", VAL(1u), (int32_t)ui.mph_b * 1000 / (254 + UP_SLOTS), ICON_AUTO);
        fmt_int(val, (int32_t)ui.mph_pos);
        draw_column(2, "MORPH", val, "%", VAL(2u), (int32_t)ui.mph_pos * 10, ICON_AUTO);
        draw_column(3, "", "", "", T_THEME, -1, ICON_AUTO);
        return;
    }
#endif
    if (cur_page()->graph == GR_USER) {                  /* SLOT, then three GO buttons */
        int used = up_used(ui.uslot);
        up_slot_label(val, ui.uslot);
        draw_column(0, "SLOT", val, "", VAL(0u), (int32_t)ui.uslot * 1000 / (int32_t)(UP_SLOTS - 1u), ICON_AUTO);
        draw_act_column(1, "LOAD", used ? T_THEME : T_DIM, ICON_AUTO);
        draw_act_column(2, "ERASE", used ? T_THEME : T_DIM, ICON_AUTO);
        draw_act_column(3, "SAVE", T_THEME, ICON_AUTO);
        return;
    }
#if FELUCCA_SLICE
    if (cur_page()->graph == GR_SLICES) {                /* SLICE POS, then SPLIT JOIN (ui_slice.c) */
        uint32_t n = slice_count(), j = slice_sel(), src, div, ok = slice_src(&src, &div) && src;
        char u[8];
        if (j < n) {
            fmt_int(val, (int32_t)j + 1);
            str_cpy(u, "/", 8);
            fmt_int(u + 1, (int32_t)n);
        } else {
            str_cpy(val, n ? "END" : "--", sizeof val);
            u[0] = 0;
        }
        draw_column(0, "SLICE", val, u, VAL(0u), -1, ICON_SLICE);
        slice_time(val, slice_mark(j));
        draw_column(1, "POS", val, "S", ok ? VAL(1u) : T_DIM, -1, ICON_AUTO);
        draw_act_column(2, "SPLIT", ok ? T_THEME : T_DIM, ICON_AUTO);
        draw_act_column(3, "JOIN", ok ? T_THEME : T_DIM, ICON_AUTO);
        return;
    }
#endif
    if (fop_page(cur_page()->graph)) {                   /* FM6: OP, then three of its bytes (ui_fm6op.c) */
        for (c = 0; c < 4u; c++) {
            const char *lb, *u;
            int32_t r;
            uint32_t ic;
            int on;
            if (!fop_ok()) {                             /* (the engine changed before ui_draw left the page) */
                draw_column(c, "", "", "", T_THEME, -1, ICON_NONE);
                continue;
            }
            on = fop_card(c, &lb, val, &u, &r, &ic);
            if (fop_field(c) != FO_OP && fop_field(c) != FO_STG)   /* (OP, STAGE: 1..6, 1..4) */
                card_span_by(span_fop, 0, 0, (int32_t)fm6_max(fop_byte(fop_field(c))), (int32_t)c);
            draw_column(c, lb, val, u, on ? VAL(c) : T_DIM, r, ic);
        }
        return;
    }
    if (cur_page()->graph == GR_MOD) {                   /* SLOT, then that slot's SRC DST AMT */
        const track_t *t = TSEL;
        uint32_t id = P_M1SRC + 3u * mod_ui_slot;
        int32_t s = t->p[id], d = t->p[id + 1u], a = t->p[id + 2u];
        fmt_int(val, (int32_t)mod_ui_slot + 1);
        draw_column(0, "SLOT", val, "/4", VAL(0u), (int32_t)mod_ui_slot * 1000 / 3, mod_src_icon(MS_OFF));   /* (the mod icon) */
        card_span_by(span_names, N_MSRC, 0, MS_N - 1, 0);
        draw_column(1, "SRC", N_MSRC[clamp(s, 0, MS_N - 1)], "", s ? VAL(1u) : T_DIM, -1, mod_src_icon(s));
        card_span_by(span_mod_dst, t, 0, MD_N - 1, 0);
        draw_column(2, "DST", mod_dst_name(t, d), "", d ? VAL(2u) : T_DIM, -1, mod_dst_icon(t, d));
        param_format(&TP[id + 2u], a, val, &unit);
        card_span_of(&TP[id + 2u]);
        draw_column(3, "AMT", val, unit, a ? VAL(3u) : T_DIM, RATIO(&TP[id + 2u], a), mod_src_icon(MS_OFF));
        return;
    }
    if (detail_on()) {                                  /* DETAIL (1.5.1, #199): the cursor step's CHANCE RATCH NUDGE VEL;
                                                         * DIM where they do not play (ui_input.c sd_turn) */
        static const char *const SD_LABEL[4] = {"CHANCE", "RATCH", "NUDGE", "VEL"};
        const step_t *st = &seq_steps(TSEL)[ui.cursor];
        for (c = 0; c < 4u; c++) {
            uint32_t k = SD_KIND[c];
            int32_t v = ev_sval(st, k), r;
            int on = sd_takes(st, k);
            const char *u = "";
            if (k == EVK_CHANCE) {                     /* (1.5.5: a condition, "1:4" "FILL", its card COND) */
                u = ev_chance_fmt(val, v);
                r = v > 100 ? (v - 100) * 1000 / (int32_t)NCOND : v * 10;
            } else if (k == EVK_RATCH) {
                val[0] = 'x';
                fmt_int(val + 1, v);
                r = (v - 1) * 1000 / 3;
            } else if (k == EVK_NUDGE) {
                ev_nudge_fmt(val, v);
                u = v ? "/16" : "";
                r = (v + 8) * 1000 / 15;
                on &= ev_nudge_plays(TSEL, st);
            } else {
                fmt_int(val, v);
                u = st->flags & SF_ACCENT ? "ACC" : "";
                r = v * 1000 / 127;
                on &= !(st->flags & SF_ACCENT);
            }
            draw_column(c, k == EVK_CHANCE && v > 100 ? "COND" : SD_LABEL[c], val, u, on ? VAL(c) : T_DIM, r, ICON_AUTO);
        }
        return;
    }
    if (cur_page()->graph == GR_ROLL && lock_held()) {   /* a step held: what KNOB 1..4 lock (ui_input.c lock_turn) */
        uint64_t held = lock_held();
        uint32_t st = 0;
        while (!((held >> st) & 1u))
            st++;                                       /* (the first step held: its values) */
        for (c = 0; c < 4u; c++) {
            uint32_t id = lock_id(c);
            const param_desc_t *d;
            int16_t v;
            int on;
            if (id == 0xFFu) {
                draw_column(c, "", "", "", T_THEME, -1, ICON_AUTO);
                continue;
            }
            d = track_desc(TSEL, id);
            on = motion_lock_get(TSEL, st, id, &v);
            if (!on)
                v = motion_base_value(TSEL, id);      /* not locked: the sound's own, DIM */
            param_format(d, v, val, &unit);
            draw_column(c, d->label, val, unit, on ? VAL(c) : T_DIM, RATIO(d, enum_rank(d, v)), param_icon(d, v));
        }
        return;
    }
    if (cur_page()->scope == SC_STEP && drum_track(TSEL)) {   /* the grid: STEP LANE HIT ACC */
        const step_t *st = &seq_steps(TSEL)[ui.cursor];
        uint32_t b = 1u << ui.lane, on = (step_lanes(st) & b) != 0u, ac = (step_accents(st) & b) != 0u;
        char sn[8], sl[8];
        fmt_int(sn, (int32_t)ui.cursor + 1);
        str_cpy(sl, "/", 8);
        fmt_int(sl + 1, TSEL->p[P_SLEN]);
        draw_column(0, "STEP", sn, sl, VAL(0u), -1, ICON_AUTO);
        draw_column(1, "LANE", drum_lane_name(TSEL, ui.lane), "", VAL(1u), -1, ICON_AUTO);
        draw_column(2, "HIT", on ? "ON" : "--", "", on ? VAL(2u) : T_DIM, -1, ICON_AUTO);
        draw_column(3, "ACC", ac ? "ON" : "--", "", ac ? VAL(3u) : T_DIM, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->scope == SC_STEP) {
        static const char *const TIME_N[3] = {"NOTE", "TIE", "REST"};
        const step_t *st = &seq_steps(TSEL)[ui.cursor];
        char u[8];
        uint32_t cnt = st->n, first = st->note[0], l;
        for (l = NLANE; l-- > 0;)                         /* (lane hits count as their notes) */
            if ((st->hit >> l) & 1u) {
                cnt++;
                if (!st->n)
                    first = DRUM_LANE_NOTE[l];
            }
        if (cnt) {
            note_name(val, first);
            u[0] = 0;
            if (cnt > 1) {
                str_cpy(u, "+", 8);
                fmt_int(u + 1, (int32_t)cnt - 1);
            }
        } else {
            str_cpy(val, "--", 12);
            u[0] = 0;
        }
        {
            static const char *const FLAG_N[4] = {"-", "ACC", "SLD", "A+S"};
            char sn[8], sl[8];
            fmt_int(sn, (int32_t)ui.cursor + 1);
            str_cpy(sl, "/", 8);
            fmt_int(sl + 1, TSEL->p[P_SLEN]);
            draw_column(0, "STEP", sn, sl, VAL(0u), -1, ICON_AUTO);
            draw_column(1, "NOTE", val, u, step_on(st) ? VAL(1u) : T_DIM, -1, ICON_AUTO);
            if (step_on(st)) {                            /* a note: its LEN (1.5, KNOB 3: the TIEs after it) */
                fmt_int(sn, (int32_t)note_len(TSEL, ui.cursor));
                draw_column(2, "LEN", sn, "", VAL(2u), -1, ICON_AUTO);
            } else {
                draw_column(2, "TIME", TIME_N[st->time % 3u], "", VAL(2u), -1, ICON_AUTO);
            }
            draw_column(3, "FLAG", FLAG_N[(st->flags & SF_ACCENT ? 1u : 0u) | (st->flags & SF_SLIDE ? 2u : 0u)], "",
                        VAL(3u), -1, ICON_AUTO);
        }
        return;
    }
    for (c = 0; c < 4u; c++) {
        int16_t *vp;
        const param_desc_t *d = page_desc(cur_page(), c, &vp);
        if (cur_page()->graph == GR_CHORD && c == 2u) {   /* Guru-600: LEARN, then KEEP (MEM's chord) */
            draw_act_column(2, ui.cl_on ? "KEEP" : "LEARN", T_THEME, ICON_AUTO);
            continue;
        }
        if (cur_page()->graph == GR_SLOTS && c == 1u) {   /* PROJECT: ERASE (1.5.5, #199) */
            draw_act_column(1, "ERASE", graph_project_used((uint32_t)song.g[G_SLOT] - 1u) ? T_THEME : T_DIM, ICON_AUTO);
            continue;
        }
        if (!d || !d->label || d->label[0] == '-') {
            draw_column(c, "", "", "", T_THEME, -1, ICON_AUTO);
            continue;
        }
        if ((act_cols() >> c) & 1u) {
            draw_act_column(c, d->label, T_THEME, ICON_AUTO);
            continue;
        }
        param_format(d, *vp, val, &unit);
        card_mot_of(vp);                                /* (a global: never) */
        card_span_of(d);
        if (vp == &TSEL->p[P_LRATE] && TSEL->p[P_LSYNC]) {   /* LFO 2 SYNC on: RATE does nothing, DIM (1.2) */
            draw_column(c, d->label, val, unit, T_DIM, RATIO(d, *vp), param_icon(d, *vp));
            continue;
        }
        draw_column(c, d->label, val, unit, VAL(c), d->fmt == F_ENUM && d->max < 2 ? -1 : RATIO(d, enum_rank(d, *vp)),
                    param_icon(d, *vp));
    }
}


/* The power-on splash (main.c fm1_main, web/emu felucca_web.c; 1.1.5): a RAISE square centred on the screen, square
 * corners (in every style; LINE too: RAISE from the palette's SURF), in it in AF_M, the ink SPL_PAD in from the left:
 * at the top the name and the version, the first line's capitals' top SPL_PAD down; at the bottom the maker and
 * "with community", the last line's capitals' bottom (its baseline) SPL_PAD up from the square's bottom. Both
 * margins are measured to the capitals (the descender of "community" hangs into the bottom one, as off a baseline).
 * The square (176 x 176) is more than the canvas (CV_MAX, 240 x 124): it is filled straight on the screen and its
 * two text bands drawn on it as canvases, the top one from the square's top edge, the bottom one to its bottom edge.
 * In the saved palette (settings_init before it) */
#define SPL_SQ 176                                  /* the square (even: centred exactly) */
#define SPL_X0 ((240u - SPL_SQ) / 2u)               /* its top-left on the screen (x and y) */
#define SPL_PAD 16                                  /* the text's inset: left (its ink), top and bottom (the capitals) */
#define SPL_PITCH 20                                /* line to line */
static const char *const SPLASH_LINES[] = {"Felucca", FELUCCA_VERSION, "H\xFCgelton Instruments", "with community"};
/* a band of two lines, h tall, at y on the screen: the first line's top at ly; the two lines' capitals declared
 * against al0..al1 (mode: AL_V the band centred there, AL_B the last baseline on al1) */
static void splash_band(uint32_t y, uint32_t h, int32_t ly, const char *const *l, uint32_t mode, int32_t al0,
                        int32_t al1, const char *tag)
{
    cv_begin(SPL_SQ, h, T_RAISE);
    GFX_HOOK_ALIGN(0, al0, 0, al1, mode | AL_N(2), tag);
    cv_text_on(SPL_PAD, ly, &AF_M, l[0], T_TEXT, T_RAISE);
    cv_text_on(SPL_PAD, ly + SPL_PITCH, &AF_M, l[1], T_TEXT, T_RAISE);
    cv_blit(SPL_X0, y);
}
#if FELUCCA_P600
/* P600's power-on screen: « Guru~600 » after the Prophet-600's nameplate, cream on the panel's black, and a line for
 * Felucca (p600_splash.h, p600/make_splash.py). Drawn a row at a time from its 4-bit alpha through the ramps */
#include "p600_splash.h"
/* the areas' alpha, LZ4 blocks (p600_splash.h, 10/11: 4 KB less in flash, the same pixels) unpacked into the canvas:
 * nothing draws there until the splash ends (the UI's first frame, after it); the splash draws straight to the LCD */
/* (Guru-600) the glint's glow: the logo, SPL_HALO_M px in, blurred (three box blurs of 9 across, then down: about a
 * Gaussian of 4.5 px), 0..255 a byte; made at the splash's start in the canvas rather than kept in flash (Marc, 15/11) */
static void splash_blur(uint8_t *p, uint32_t n, uint32_t step, uint8_t *c)
{
    uint32_t i, s = 0;
    for (i = 0; i < n; i++)
        c[i] = p[i * step];
    for (i = 0; i < 4u && i < n; i++)
        s += c[i];
    for (i = 0; i < n; i++) {
        if (i + 4u < n)
            s += c[i + 4u];
        p[i * step] = (uint8_t)(s / 9u);
        if (i >= 4u)
            s -= c[i - 4u];
    }
}
static void splash_halo(uint8_t *h)
{
    uint8_t *c = h + SPL_HALO_N;                        /* (a line's copy, after it) */
    uint32_t x, y, k, i, mx = 1;
    for (y = 0; y < SPL_HALO_H; y++)
        for (x = 0; x < SPL_HALO_W; x++) {
            int32_t lx = (int32_t)x - SPL_HALO_M, ly = (int32_t)y - SPL_HALO_M;
            uint32_t a = 0;
            if (lx >= 0 && lx < SPL_LOGO_W && ly >= 0 && ly < SPL_LOGO_H) {
                i = (uint32_t)(ly * SPL_LOGO_W + lx);
                a = (SPL_LOGO_A[i >> 1] >> ((i & 1u) << 2)) & 15u;
            }
            h[y * SPL_HALO_W + x] = (uint8_t)(a * 17u);
        }
    for (k = 0; k < 3u; k++) {
        for (y = 0; y < SPL_HALO_H; y++)
            splash_blur(h + y * SPL_HALO_W, SPL_HALO_W, 1, c);
        for (x = 0; x < SPL_HALO_W; x++)
            splash_blur(h + x, SPL_HALO_H, SPL_HALO_W, c);
    }
    for (i = 0; i < SPL_HALO_N; i++)
        mx = h[i] > mx ? h[i] : mx;
    for (i = 0; i < SPL_HALO_N; i++)
        h[i] = (uint8_t)(h[i] * 255u / mx);
}
static void splash_unpack(void)
{
    uint8_t *d = (uint8_t *)cv_px;
    uint32_t k;
    _Static_assert(SPL_LOGO_N + SPL_SUB_N + SPL_VER_N + SPL_CRED_N + SPL_HALO_N + SPL_HALO_W <= sizeof cv_px,
                   "the splash's areas and the glow's halo fit the canvas");
    for (k = 0; k < sizeof SPL_Z / sizeof SPL_Z[0]; k++) {
        const uint8_t *s = SPL_Z[k], *e = s + SPL_ZN[k][0];
        spl_a[k] = d;
        while (s < e) {                                 /* a sequence: literals, then a match (none at the end) */
            uint32_t t = *s++, n = t >> 4, b;
            const uint8_t *r;
            if (n == 15u)
                do { b = *s++; n += b; } while (b == 255u);
            while (n--)
                *d++ = *s++;
            if (s >= e)
                break;
            r = d - (s[0] | (uint32_t)s[1] << 8);
            s += 2;
            n = t & 15u;
            if (n == 15u)
                do { b = *s++; n += b; } while (b == 255u);
            n += 4u;
            while (n--)
                *d++ = *r++;
        }
    }
    spl_halo = d;                                       /* (Guru-600) the glow's halo: the logo blurred, made here */
    splash_halo(d);
}
static void draw_splash(void)                          /* at power-on, while the boot loads: the panel's black only, */
{                                                       /* the name comes with the animation (Marc, 10/11: not twice) */
    lcd_fill(0, 0, 240, 240, SPL_BG);
    lcd_sync();
}

/* The animation (main.c, every ~30 ms of the splash; ms from its start): the sound becomes the name.
 *    0 ..  250  a flat trace grows out of the centre (an oscilloscope at rest)
 *  250 .. 1160  it swells into a run of waves, 130 ms each: saw, wide and tight sines, square, triangle .. saw
 * 1160 .. 1860  the morph: Guru~600, squeezed flat onto the wave, unfolds into its letters while the wave settles
 *               (each column of the logo scaled by m around where the wave crosses it, the trace fading as 1 - m)
 * 2700 .. 4100  after the colours, a wide slanted glint with its glow runs once over the letters, left to right
 * 2060 .. 2660  « A Prophet-600 tribute » fades in; then it holds (the name stays, the wave was brief)
 * 5900 .. 6500  everything fades out to the black (main.c ends the splash at 6500).
 * A band of SPA_H rows around the logo is redrawn a row at a time (alpha of the logo and of the trace, through the
 * ramps); the line under it only while it fades */
#define SPA_CY (SPL_LOGO_Y + SPL_LOGO_H / 2)
#define SPA_H 64
#define SPA_GW 24                                       /* (Guru-600) the glint: 24 px each side of its line */
#define SPA_Y0 (SPA_CY - SPA_H / 2)
static inline uint32_t spa_lin(uint32_t ms, uint32_t a, uint32_t b)   /* 0..256 over a..b */
{
    return ms <= a ? 0u : ms >= b ? 256u : (ms - a) * 256u / (b - a);
}
static inline uint32_t spa_ease(uint32_t t) { return t * t * (768u - 2u * t) >> 16; }   /* smoothstep, 0..256 */
static inline int32_t spa_halo(int32_t hx, int32_t hy)   /* (Guru-600) the glint's glow: the logo blurred, 0..255 */
{
    uint32_t i;
    if (hy < 0 || hy >= SPL_HALO_H || hx < 0 || hx >= SPL_HALO_W)
        return 0;
    i = (uint32_t)(hy * SPL_HALO_W + hx);
    return SPL_HALO_A[i];                               /* (0..255) */
}
static inline uint16_t spa_glow(uint16_t c, int32_t g)  /* (Guru-600) an unswapped colour plus the glow's light, g 0..256 */
{
    static const uint32_t L = RGB(255, 255, 255);   /* (white: Marc, 15/11) */
    int32_t r = (c >> 11) + (int32_t)((L >> 11) * (uint32_t)g >> 8), gg = (c >> 5 & 63) + (int32_t)((L >> 5 & 63u) * (uint32_t)g >> 8),
            b = (c & 31) + (int32_t)((L & 31u) * (uint32_t)g >> 8);
    return (uint16_t)((r > 31 ? 31 : r) << 11 | (gg > 63 ? 63 : gg) << 5 | (b > 31 ? 31 : b));
}
static inline int32_t spa_logo(int32_t lx, int32_t ly)                                /* the logo's alpha, 0..15 */
{
    uint32_t i;
    if (ly < 0 || ly >= SPL_LOGO_H || lx < 0 || lx >= SPL_LOGO_W)
        return 0;
    i = (uint32_t)(ly * SPL_LOGO_W + lx);
    return (SPL_LOGO_A[i >> 1] >> ((i & 1u) << 2)) & 15;
}
/* the trace's waves, one after the other (P6W_*: a kind and its cycles across the screen), 130 ms each with a 50 ms
 * crossfade into the next, from 250 ms; the last (a saw, as the Prophet's) is the one the name grows out of */
enum { SW_SAW, SW_SIN, SW_SQR, SW_TRI };
static const uint8_t SPA_WAVES[][2] = {{SW_SAW, 3}, {SW_SIN, 1}, {SW_SIN, 6}, {SW_SQR, 3}, {SW_TRI, 5}, {SW_SIN, 12},
                                       {SW_SQR, 8}, {SW_SAW, 3}};
#define SPA_NW (sizeof SPA_WAVES / sizeof SPA_WAVES[0])
static int32_t spa_one(uint32_t k, uint32_t x, uint32_t ms)           /* wave k at column x: -32768..32767 */
{
    uint32_t ph = (x * 65536u * SPA_WAVES[k][1] / 240u + ms * 200u) & 0xFFFFu;   /* scrolling */
    switch (SPA_WAVES[k][0]) {
    case SW_SIN: return sine_i(ph << 16);
    case SW_SQR: return ph < 32768u ? 26000 : -26000;
    case SW_TRI: return ph < 32768u ? (int32_t)ph * 2 - 32768 : 98303 - (int32_t)ph * 2;
    default: return (int32_t)ph - 32768;
    }
}
static int32_t spa_wave(uint32_t x, uint32_t ms)
{
    uint32_t t = ms < 250u ? 0u : ms - 250u, k = t / 130u, f = t % 130u;
    if (k >= SPA_NW - 1u)
        return spa_one(SPA_NW - 1u, x, ms);
    if (f < 80u)
        return spa_one(k, x, ms);
    f = (f - 80u) * 256u / 50u;                         /* the crossfade into the next */
    return (spa_one(k, x, ms) * (int32_t)(256u - f) + spa_one(k + 1u, x, ms) * (int32_t)f) / 256;
}
/* an area of the splash at f (0..256) of its alpha, a row at a time through row[] */
static void spa_fade(uint32_t x0, uint32_t y0, uint32_t w, uint32_t h, const uint8_t *a, const uint16_t *ramp,
                     uint32_t f, uint16_t *row)
{
    uint32_t x, y, i;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            i = y * w + x;
            row[x] = ramp[(((a[i >> 1] >> ((i & 1u) << 2)) & 15u) * f) >> 8];
        }
        lcd_blit(x0, y0 + y, w, 1, row);
    }
}
/* Guru-600 (splash v2): the trace's and the colour wave's colours, worked in RGB565 then byte-swapped as the splash's
 * ramps are (p600_splash.h: the LCD's order) */
static uint16_t spa_mixn(uint16_t a, uint16_t b, int32_t k)          /* a -> b, k 0..256 (unswapped) */
{
    int32_t r = (a >> 11) + ((((b >> 11) - (a >> 11)) * k) >> 8);
    int32_t g = ((a >> 5) & 63) + (((((b >> 5) & 63) - ((a >> 5) & 63)) * k) >> 8);
    int32_t bl = (a & 31) + ((((b & 31) - (a & 31)) * k) >> 8);
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static uint16_t spa_hue(int32_t h)                                    /* a full colour round 0..359 (unswapped) */
{
    int32_t s = (h % 360 + 360) % 360, f = (s % 60) * 255 / 60, r, g, b;
    switch (s / 60) {
    case 0: r = 255, g = f, b = 0; break;
    case 1: r = 255 - f, g = 255, b = 0; break;
    case 2: r = 0, g = 255, b = f; break;
    case 3: r = 0, g = 255 - f, b = 255; break;
    case 4: r = f, g = 0, b = 255; break;
    default: r = 255, g = 0, b = 255 - f; break;
    }
    return RGB(r, g, b);
}
static void splash_anim(uint32_t ms)
{
    static uint16_t row[240];
    static int16_t wy[240];                             /* the trace's offset from the centre, per column (1/16 px) */
    static uint8_t unpacked;
    if (!unpacked) {                                    /* (again at its start: the boot's loads came in between) */
        unpacked = 1;
        splash_unpack();
    }
    uint32_t grow = spa_lin(ms, 0, 250), swell = spa_lin(ms, 250, 450);
    int32_t m = (int32_t)spa_ease(spa_lin(ms, 1160, 1860));             /* the morph, 0..256 */
    int32_t amp = (int32_t)swell * 26 / 256;            /* 0 .. 26 px */
    int32_t half = (int32_t)(grow * 120u / 256u);       /* the trace's half width */
    int32_t glint = ms < 2700u || ms > 4100u ? -999 : (int32_t)spa_lin(ms, 2700, 4100) * 350 / 256 - 50;   /* (after the
                                     * colours, once, left to right in 1.4 s; slanted, wide, with its glow: Marc, 15/11) */
    int32_t rb = ms < 1800u ? -999 : (int32_t)spa_lin(ms, 1800, 2700) * 400 / 256 - 80;   /* the colour wave's middle */
    uint16_t bgn = SPL_BG;                              /* (the page's black, unswapped: lcd_fill's order) */
    int32_t fo = 256 - (int32_t)spa_lin(ms, 5900, 6450);   /* the fade-out, 256 .. 0 */
    uint32_t x, y;
    static uint16_t hc[240], hw[240];                   /* (Guru-600) per column: the trace's colour, the wave's */
    for (x = 0; x < 240u; x++) {
        wy[x] = (int16_t)(spa_wave(x, ms) * amp / 2048 * (256 - m) / 256);   /* settles as it morphs */
        hc[x] = spa_hue((int32_t)x * 3 / 2 + (int32_t)ms / 4);
        hw[x] = spa_hue((int32_t)x * 2 - (int32_t)ms / 3);
    }
    for (y = 0; y < SPA_H; y++) {
        int32_t sy = SPA_Y0 + (int32_t)y;
        for (x = 0; x < 240u; x++) {
            int32_t xi = (int32_t)x, a = 0, la = 0, d, lo, hi;
            int32_t w0 = wy[x], w1 = x ? wy[x - 1] : wy[0], rel = (sy - SPA_CY) * 16 - w0;   /* from the wave, 1/16 px */
            const uint16_t *ramp = SPL_LOGO_RAMP;
            uint16_t tc = 0;                            /* (Guru-600) the trace's colour, unswapped */
            if (xi >= 120 - half && xi < 120 + half && m < 256) {   /* the trace: a smooth line in a glow, its
                                                                     * colours running along it (Guru-600) */
                lo = w0 < w1 ? w0 : w1;                 /* (1/16 px: its vertical runs filled) */
                hi = w0 < w1 ? w1 : w0;
                d = (sy - SPA_CY) * 16;
                d = d < lo ? lo - d : d > hi ? d - hi : 0;
                a = d <= 10 ? 15 : d <= 26 ? 15 - (d - 10) * 7 / 16 : d < 90 ? (90 - d) * (90 - d) * 7 / (64 * 64) : 0;
                a = a * (256 - m) >> 8;
                tc = hc[x];
                if (d <= 10)
                    tc = spa_mixn(tc, 0xFFFFu, 90);     /* (its core whiter) */
            }
            if (m > 0) {                                /* the logo, its column scaled by m around the wave */
                int32_t src = SPL_LOGO_H * 8 + rel * 256 / m;          /* the logo row, 1/16 */
                if (src >= -16 && src < SPL_LOGO_H * 16 + 16) {
                    int32_t lx = xi - SPL_LOGO_X, r = src >> 4, f = src & 15;
                    la = (spa_logo(lx, r) * (16 - f) + spa_logo(lx, r + 1) * f) >> 4;
                    if (m < 96)                         /* squeezed: more ink in a row, as a thicker trace */
                        la = la + (la * (96 - m) >> 6) > 15 ? 15 : la + (la * (96 - m) >> 6);
                }
                d = xi - glint - (SPL_LOGO_Y + SPL_LOGO_H - sy) / 2;   /* (slanted: / ) */
                if (la && d > -SPA_GW && d < SPA_GW)    /* the glint */
                    ramp = SPL_GLINT_RAMP, la = la + (SPA_GW - (d < 0 ? -d : d)) * (15 - la) / SPA_GW;
            }
            la = la * fo >> 8;
            a = a * fo >> 8;
            if (la > a) {
                int32_t e = xi - rb;
                row[x] = ramp[la];
                if (e > -70 && e < 70) {                /* (Guru-600) the colours cross the name, left to right */
                    int32_t sk = 256 - (e < 0 ? -e : e) * 256 / 70;
                    uint16_t c = spa_mixn(bgn, hw[x], la * 256 / 15);
                    row[x] = swap16(spa_mixn(swap16(ramp[la]), c, sk * sk >> 8));
                }
            } else {
                row[x] = swap16(spa_mixn(bgn, tc, a * 256 / 15));
            }
            if (glint > -999 && m >= 256) {             /* (Guru-600) the glint's glow, on the letters and the black */
                d = xi - glint - (SPL_LOGO_Y + SPL_LOGO_H - sy) / 2;
                if (d > -SPA_GW && d < SPA_GW) {
                    int32_t hl = spa_halo(xi - SPL_HALO_X, sy - SPL_HALO_Y);
                    if (hl)
                        row[x] = swap16(spa_glow(swap16(row[x]), hl * (SPA_GW - (d < 0 ? -d : d)) * 240 / (255 * SPA_GW) * fo >> 8));
                }
            }
        }
        lcd_blit(0, (uint32_t)sy, 240, 1, row);
    }
    if ((ms >= 2060u && ms <= 2710u) || ms >= 5900u) {  /* the lines under the name fade in, and out */
        uint32_t f = spa_lin(ms, 2060, 2660) * (uint32_t)fo >> 8;
        spa_fade(SPL_SUB_X, SPL_SUB_Y, SPL_SUB_W, SPL_SUB_H, SPL_SUB_A, SPL_SUB_RAMP, f, row);
        spa_fade(SPL_VER_X, SPL_VER_Y, SPL_VER_W, SPL_VER_H, SPL_VER_A, SPL_VER_RAMP, f, row);
        spa_fade(SPL_CRED_X, SPL_CRED_Y, SPL_CRED_W, SPL_CRED_H, SPL_CRED_A, SPL_CRED_RAMP, f, row);
    }
    lcd_sync();
}
#else
static void draw_splash(void)
{
    int32_t h = SPL_PAD - AF_M_CAP_Y + SPL_PITCH + AF_M.h;     /* a band: its two lines, the descenders in */
    int32_t lb = h - SPL_PAD - AF_M_CAP_H - AF_M_CAP_Y;         /* the bottom band's last line: its top */
    lcd_fill(0, 0, 240, 240, T_BG);
    lcd_fill(SPL_X0, SPL_X0, SPL_SQ, SPL_SQ, T_RAISE);
    splash_band(SPL_X0, (uint32_t)h, SPL_PAD - AF_M_CAP_Y, SPLASH_LINES, AL_V, SPL_PAD,
                SPL_PAD + SPL_PITCH + AF_M_CAP_H, "splash name + version SPL_PAD from the top");
    splash_band(SPL_X0 + SPL_SQ - (uint32_t)h, (uint32_t)h, lb - SPL_PITCH, SPLASH_LINES + 2, AL_B, 0, h - SPL_PAD,
                "splash maker's baseline SPL_PAD from the bottom");
    lcd_sync();
}
#endif

/* UPDATE MODE countdown (main.c: OCT- + OCT+ held): over everything, the menu and the dialogs too */
static void draw_uboot(void)
{
    static uint8_t shown;
    char d[4] = {(char)('0' + ui.uboot % 10u), 0, 0, 0};
    if (!ui.force && shown == ui.uboot)
        return;
    shown = ui.uboot;
    lcd_fill(0, H_HEAD, 240, 240 - H_HEAD, T_BG);
    ui.head_sig = ~0u;
    draw_text_box(0, 76, 240, &AF_M, "UPDATE MODE IN", T_TEXT, 1);
    draw_text_box(0, 102, 240, &AF_L, d, T_THEME, 1);
    {   /* the two keycaps held, and what letting go does */
        int32_t w = kc_w(KC_OCTDN) + 3 + kh_ink(KC_OCTUP, "LET GO TO CANCEL"), x = HALF_UP(240 - w);
        cv_begin(240, KC_H + 2, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H | AL_N(3), "update-mode keys centred");
        x = cv_keycap(x, 1, KC_OCTDN, T_KEY, T_INK, T_BG) + 3;
        cv_key_hint(x, 1, KC_OCTUP, "LET GO TO CANCEL", 1, T_BG);
        cv_blit(0, 149);
        lcd_sync();
    }
    ui.force = 0;
}

/* the count-in (seq.c, MENU > COUNT-IN; 1.1, Discussion #131): over the page until the sequencer starts. Its bar's four
 * beats counted down, 4 3 2 1, in four cells (the beat now filled THEME, those gone dim), with 2 BARS which bar it is;
 * PLAY stops it. Drawn again on each beat (seq.c's state; the header stays live) */
#define CI_Y 88                                       /* the cells: 4 x 48 px, 8 px apart, 72 tall */
#define CI_H 72
static void draw_countin(void)
{
    static uint32_t shown;
    uint32_t total = cin_total, e = total - cin_left, j, sig = total * 64u + e + 1u;
    char sub[16];
    if (!ui.force && shown == sig)
        return;
    shown = sig;
    lcd_fill(0, H_HEAD, 240, 240 - H_HEAD, T_BG);
    ui.head_sig = ~0u;
    draw_text_box(0, 44, 240, &AF_M, "COUNT-IN", T_TEXT, 1);
    if (total > 4u) {
        str_cpy(sub, "BAR 1 OF 2", sizeof sub);
        sub[4] = (char)('1' + e / 4u % 9u);
        sub[9] = (char)('0' + total / 4u % 10u);
    } else
        str_cpy(sub, "1 BAR", sizeof sub);
    draw_text_box(0, 66, 240, &AF_S, sub, T_MID, 1);
    cv_begin(216, CI_H, T_BG);
    for (j = 0; j < 4u; j++) {
        int32_t x = (int32_t)j * 56;
        char d[2] = {(char)('4' - j), 0};
        int now = j == e % 4u, gone = j < e % 4u;
        uint16_t fill = now ? T_THEME : T_SURF;
        if (ux.style && !now) {                       /* LINE: no SURF card, a 1 px rule round it */
            cv_rrect(x, 0, 48, CI_H, 8, T_RULE, T_BG);
            cv_rrect(x + 1, 1, 46, CI_H - 2, 7, T_BG, T_RULE);
        } else
            cv_rrect(x, 0, 48, CI_H, 8, fill, T_BG);
        GFX_HOOK_ALIGN(x, 0, x + 48, CI_H, AL_HV, "count-in beat centred in its cell");
        cv_text_in(x, CAP_IN(L, CI_H), 48, &AF_L, d, now ? T_INK : gone ? T_DIM : T_TEXT, fill);
    }
    cv_blit(12, CI_Y);
    draw_text_box(0, CI_Y + CI_H + 14, 240, &AF_S, "RECORDING STARTS AFTER 1", T_MID, 1);
    {   /* PLAY stops it */
        int32_t x = HALF_UP(240 - kh_ink(KC_PLAY, "STOP"));
        cv_begin(240, KC_H + 2, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H | AL_N(2), "count-in key centred");
        cv_key_hint(x, 1, KC_PLAY, "STOP", 1, T_BG);
        cv_blit(0, 206);
        lcd_sync();
    }
    ui.force = 0;
}

/* the OCT- / OCT+ dialog: what it does (ui.confirm, ui.confirm_trk) on two lines, on a surface */
#define DLG_X 16
#define DLG_Y 62
#define DLG_W 208
#define DLG_H 116
static void confirm_text(char *a, char *b)
{
    uint32_t k = ui.confirm_trk;
    b[0] = 0;
    switch (ui.confirm) {
    case CF_CLEAR_TRK:
        str_cpy(a, "CLEAR TRACK 1?", 24);
        a[12] = (char)('1' + k % NTRK);
        break;
    case CF_OVR_PROJ:
        str_cpy(a, "OVERWRITE PROJECT A?", 24);
        a[18] = (char)('A' + k % PJ_N);
        if (!project_name(k, b))                   /* the project's name (Guru-600 1.8: no song reads it now) */
            b[0] = 0;
        break;
    case CF_DEL_ROW:                                 /* (Guru-600 1.8: the track's list; the old song's row before) */
        str_cpy(a, "CLEAR T1 LIST?", 24);
        a[7] = (char)('1' + k % NTRK);
        str_cpy(b, "THE PATTERNS STAY", 24);
        break;
    case CF_CLEAR_SONG:                              /* (1.8: every track's list) */
        str_cpy(a, "CLEAR ALL LISTS?", 24);
        str_cpy(b, "THE PATTERNS STAY", 24);
        break;
    case CF_INIT_SOUND:
        str_cpy(a, "INITIALIZE SOUND?", 24);
        break;
    case CF_BT:                                      /* Guru-600 1.7: once, at the first power-on (radio_guru.c) */
        str_cpy(a, "TURN ON BLUETOOTH?", 24);
        str_cpy(b, "MENU > NETWORK LATER", 24);
        break;
    case CF_FACTORY:                                 /* Guru-600: the factory reset */
        str_cpy(a, "ARE YOU SURE?", 24);
        str_cpy(b, "ALL WILL BE ERASED", 24);
        break;
    case CF_CLEAN_SOUND:                             /* 1.5.5 (#190): the basic sound, nothing added */
        str_cpy(a, "CLEAN INIT SOUND?", 24);
        str_cpy(b, "NO FX, NO MOD", 24);
        break;
    case CF_CLEAR_MOTION:
        str_cpy(a, "CLEAR T1 AUTOMATION?", 24); a[7] = (char)('1' + k % NTRK);
        break;
    case CF_OVR_USER:
        str_cpy(a, "OVERWRITE ", 24);
        up_slot_label(a + str_len(a), k);
        str_cpy(a + str_len(a), "?", 2);
        up_name(k, b);                               /* the sound stored there */
        break;
    case CF_ERASE_PROJ:                              /* 1.5.5 (#199): the project's name under it */
        str_cpy(a, "ERASE PROJECT A?", 24);
        a[14] = (char)('A' + k % PJ_N);
        (void)project_name(k, b);
        break;
#if FELUCCA_P600
    case CF_P6_SAVE:                                 /* Guru-600: the place and what it holds now */
    case CF_P6_ORIG:
        str_cpy(a, ui.confirm == CF_P6_SAVE ? "SAVE IN PLACE " : "ORIGINAL TO ", 24);
        fmt_int(a + str_len(a), (int32_t)k + 1);
        str_cpy(a + str_len(a), "?", 2);
        if (ui.confirm == CF_P6_ORIG)
            str_cpy(b, k < P600_NFIX ? P600_PRESETS[k].name : "EMPTY", 24);
        else
            str_cpy(b, p6_ram[k].name ? p6_ram[k].name : "EMPTY", 24);
        break;
#endif
    case CF_ERASE_USER:
        str_cpy(a, "ERASE ", 24);
        up_slot_label(a + str_len(a), k);
        str_cpy(a + str_len(a), "?", 2);
        up_name(k, b);
        break;
    case CF_LOAD_PAT: {
        char tag[4];
        str_cpy(a, "REPLACE T1 SEQUENCE?", 24);
        a[9] = (char)('1' + k % NTRK);
        pat_label(pat_pick(), tag, b);               /* with the pattern picked */
        break;
    }
    default:
        str_cpy(a, "CLEAR T1 SEQUENCE?", 24);     /* the header (T1..T4) is hidden */
        a[7] = (char)('1' + k % NTRK);
        break;
    }
}
static void draw_confirm(void)
{
    char a[24], b[24];
    const aafont_t *tf = &AF_M;
    confirm_text(a, b);
    lcd_fill(0, H_HEAD, 240, 240 - H_HEAD, T_BG);
    ui.head_sig = ~0u;
    cv_begin(DLG_W, DLG_H, T_BG);                     /* a SURF card: warning, the question, the detail, two buttons */
    if (ux.style)                                     /* LINE: no card, a 1 px rule round it */
        cv_rrect(0, 0, DLG_W, DLG_H, 8, T_RULE, T_BG);
    cv_rrect(!!ux.style, !!ux.style, DLG_W - 2 * !!ux.style, DLG_H - 2 * !!ux.style, 8 - !!ux.style, T_SURF,
             ux.style ? T_RULE : T_BG);
    GFX_HOOK_ALIGN(0, 0, DLG_W, 0, AL_H, "dialog icon centred");
    cv_icon_in(0, 12, DLG_W, 0, 16, ui.confirm == CF_CLEAR_MOTION ? ICON_X_MOTION_DEL : ui.confirm == CF_BT ? ICON_X_WIFI : ICON_X_WARN, T_ACCENT, T_SURF);
    if (text_w(tf, a) > DLG_W - 16)
        tf = &AF_S;
    GFX_HOOK_ALIGN(0, 0, DLG_W, 0, AL_H, "dialog question centred");
    cv_text_in(0, 34, DLG_W, tf, a, T_TEXT, T_SURF);
    if (b[0]) {
        char f[32];
        text_fit(f, sizeof f, b, &AF_M, DLG_W - 16);    /* a name: free text (M: what is selected, as the question) */
        GFX_HOOK_ALIGN(0, 0, DLG_W, 0, AL_H, "dialog detail centred");
        cv_text_flags(ink_in(&AF_M, f, DLG_W), 55, &AF_M, f, T_MID, T_SURF, 8u | (f[str_len(f) - 1u] == ELLIPSIS));
    }
    cv_rrect(10, 80, 90, 26, 6, T_RAISE, T_SURF);     /* OCT-: NO */
    GFX_HOOK_ALIGN(10, 80, 100, 106, AL_HV | AL_N(2), "dialog button NO");
    cv_key_hint(10 + HALF_UP(90 - kh_ink(KC_OCTDN, "NO")), 80 + HALF_UP(26 - KC_H), KC_OCTDN, "NO", 1, T_RAISE);   /* (ink centred) */
    cv_rrect(108, 80, 90, 26, 6, T_THEME, T_SURF);    /* OCT+: YES (on the THEME fill: an INK keycap, THEME label) */
    {
        int32_t x = 108 + HALF_UP(90 - kh_ink(KC_OCTUP, "YES"));
        GFX_HOOK_ALIGN(108, 80, 198, 106, AL_HV | AL_N(2), "dialog button YES");
        x = cv_keycap(x, 80 + HALF_UP(26 - KC_H), KC_OCTUP, T_INK, T_THEME, T_THEME);
        cv_text_on(x + KH_GAP, 80 + HALF_UP(26 - KC_H) - 1, &AF_S, "YES", T_INK, T_THEME);
    }
    cv_blit(DLG_X, DLG_Y);
}

/* the stored STYLE (ui_style: the menu, a settings import, a restore) into gfx.c's copy: the tokens again, all redrawn */
static void style_apply(void)
{
    if (ui_style > ST_LINE)                             /* 2, the retired PIXEL: LINE; unknown: FLAT */
        ui_style = ui_style == 2u ? ST_LINE : ST_FLAT;
    if (ux.style != ui_style) {
        ux.style = ui_style;
        palette_apply();
        ui.force = 1;
    }
}

static void ui_draw_page(uint32_t counting);
/* Guru-600: a message (ui.c ui_say: an action's result, a warning) as a band across the top of the screen (the header), over
 * whatever is drawn (the page, a layer, the menu, a dialog), every frame while it lasts. It fades in (BN_ANIM frames,
 * eased, its colours and its words from the page's background), a light crosses it once, and it fades out the same
 * way; the screen under it is drawn again once it is gone. Its time counts down here, the second message (ui_notices) after it */
#define BN_H 20                                         /* the band's height, open */
#define BN_MID (Y_HEAD + H_HEAD / 2)                    /* its middle: the header's (where the messages always were) */
#define BN_ANIM 32                                      /* frames to open, to close (about 0.4 s) */
#define BN_MIDC RGB(0, 168, 92)                        /* its colours, no palette's (seen from the keys): green in */
#define BN_EDGE RGB(16, 92, 230)                       /* the middle, blue to the edges */
#define BN_INK RGB(255, 255, 255)                       /* its words */
static int32_t bn_ease(int32_t f)                       /* 0..BN_ANIM -> 0..100, eased in and out */
{
    int32_t t = f * 100 / BN_ANIM;
    return t * t * (300 - 2 * t) / 10000;
}
static void draw_banner(void)
{
    static uint8_t shown, age;
    const char *m = ui.msg;
    const aafont_t *f = &AF_M;
    int icon;
    int32_t k, h, w, x, ty, tk;
    uint16_t bg, ink;
    if (!ui.msg_t) {
        if (shown) {
            shown = 0;
            ui.force = 1;                               /* (what the band covered) */
            ui.menu_sig = ~ui.menu_sig;
        }
        return;
    }
    if (!shown)
        age = 0;
    shown = 1;
    k = bn_ease(age < BN_ANIM ? age : BN_ANIM);
    if (ui.msg_t <= BN_ANIM && !ui.msg2[0]) {          /* fading out (the page under it drawn again once it is gone) */
        int32_t c = bn_ease((int32_t)ui.msg_t - 1);
        k = c < k ? c : k;
    }
    h = k > 0 ? BN_H : 0;                               /* (its full height at once: it fades in, out) */
    if (h) {
        icon = m[0] == MSG_NOFILE[0];
        m += icon;
        if (text_w(f, m) + (icon ? 16 + KH_GAP : 0) > 224)
            f = &AF_S;
        w = text_w(f, m) + (icon ? 16 + KH_GAP : 0);
        x = 120 - HALF_UP(w);
        bg = ux_mix(T_BG, BN_MIDC, k);
        tk = k;                                         /* the words with the band */
        ink = ux_mix(bg, BN_INK, tk);
        cv_begin(240, (uint32_t)h, bg);
        {                                               /* green to blue, the middle to each edge (eased), the light */
            static uint16_t gcol[120];                  /* (the columns' colours, worked out again only when k */
            static int32_t gk = -1;                     /* changes: opening, closing) */
            int32_t cx, gx = age >= BN_ANIM && age < BN_ANIM + 24u ? -40 + ((int32_t)age - BN_ANIM) * 13 : -999;   /* once across, open */
            if (k != gk) {
                for (cx = 0; cx < 240; cx += 2) {
                    int32_t d = cx < 120 ? 120 - cx : cx - 118, e = d * d / 144;   /* 0 .. 100 */
                    gcol[cx / 2] = ux_mix(T_BG, ux_mix(BN_MIDC, BN_EDGE, e), k);
                }
                gk = k;
            }
            for (cx = 0; cx < 240; cx += 2) {
                uint16_t c = gcol[cx / 2];
                int32_t g = cx - gx;
                if (g >= 0 && g < 24)
                    c = ux_mix(c, 0xFFFFu, g < 14 ? 24 : 10);
                cv_rect(cx, 0, 2, h, c);
            }
        }
        ty = h / 2 - (f == &AF_M ? AF_M_CAP_Y + HALF_UP(AF_M_CAP_H) : 6);
        if (tk) {                                       /* (no words yet: none, not dark ones) */
            if (icon)
                x += cv_icon_mid(x, h / 2, 16, ICON_X_NOFILE, ink, bg) + KH_GAP;
            cv_text(x, ty, f, m, ink);
        }
        cv_blit(0, (uint32_t)(BN_MID - h / 2));
    }
    if (age < 255u)
        age++;
    if (!--ui.msg_t && ui.msg2[0]) {
        str_cpy(ui.msg, ui.msg2, sizeof ui.msg);
        ui.msg2[0] = 0;
        ui.msg_t = 108;
        age = BN_ANIM;                                  /* (the second one: the band stays open) */
    }
}
static void draw_big(void);
static void ui_draw(void)
{
    static uint8_t counting;
    style_apply();
    fx_all_off = (ui_prefs3 & (PREF_FX_OFF >> 24)) != 0u;   /* (Guru-600 1.4.0: MENU > AUDIO > EFFECTS) */
    ui.frame++;
    if (counting != (uint8_t)seq_counting()) {          /* a count-in began or ended: the page drawn again after it */
        counting = (uint8_t)seq_counting();
        ui.force = 1;
    }
    if (!scr_frame())                                   /* MENU > SCREEN OFF: dark (or waking), nothing drawn */
        return;
    ui_draw_page(counting);
    draw_big();                                         /* (1.3: the sound just picked, big, over the bottom) */
    ann_ui();                                           /* (Guru-600 1.1: the screen reader, ui_announce.c) */
    draw_banner();
    scr_shown();
}
/* 1.3: the value just changed, in big type in its own place, as a phone shows the key pressed (Marc, 15/11), for BIG_MS after its last detent:
 *   KNOB n: its card, the same size and place, the value in L (ACCENT) and its unit in M (the value alone when both
 *     do not fit); each knob its own, so two knobs turned together show two, never overlapping;
 *   PRESETS / ALGORITHM: the footer's line in place, the sound in L (M when too wide);
 *   SELECT's tempo: its digits in place over the header's, in L, not while a knob's bubble shows (they would meet).
 * Drawn every frame while shown (as draw_banner: the page under it drawn again is covered again); one gone, the page
 * is drawn whole again. None over the menu, a dialog, NAME, a layer, the count-in or UPDATE MODE; another page ends them */
#define BIG_Y 192                                       /* the footer's line: rows 192 .. 239 */
static void big_bubble(int32_t bx, int32_t by, int32_t bw, int32_t bh, int32_t r, uint16_t bg, const char *v,
                       const char *u)                   /* the value in L (ACCENT) and its unit in M, centred in place */
{
    const aafont_t *vf = large_face_has(v) && ink_w(&AF_L, v) <= bw - 4 ? &AF_L : &AF_M;
    int32_t wv = ink_w(vf, v), wn = u[0] ? 4 + ink_w(&AF_M, u) : 0, x;
    int32_t yl = HALF_UP(bh - AF_L_CAP_H) - AF_L_CAP_Y, ym = yl + AF_L_CAP_Y + AF_L_CAP_H - AF_M_CAP_Y - AF_M_CAP_H;
    if (wv + wn > bw - 4)                               /* (no room for the unit: the value alone, still big, */
        wn = 0;
    if (wv > bw - 4 && vf == &AF_L) {                   /*  then the value in M) */
        vf = &AF_M;
        wv = ink_w(vf, v);
    }
    x = HALF_UP(bw - wv - wn);
    cv_begin((uint32_t)bw, (uint32_t)bh, T_BG);
    if (r)
        cv_rrect(0, 0, bw, bh, r, bg, T_BG);
    else
        cv_rect(0, 0, bw, bh, bg);
    GFX_HOOK_ALIGN(0, 0, bw, 0, AL_H, "a big value centred in place");
    cv_text(x, vf == &AF_L ? yl : ym, vf, v, T_ACCENT);
    if (wn)
        cv_text(x + wv + 4, ym, &AF_M, u, T_MID);
    cv_blit((uint32_t)bx, (uint32_t)by);
}
#if FELUCCA_P600
/* 1.3.1: the banner's names for a P600 track's parameters a controller sets (midi_control.c P6_CC_KNOB, p6_cc): the
 * cards' own labels need their page's title (REL: the filter's or the amp's?), the banner has none */
static const char *p6_big_name(uint32_t id)
{
    switch (id) {
    case P_E0 + P6_A_FRQ: return "OSC A FREQ";
    case P6_APW: return "OSC A PW";
    case P_E0 + P6_B_FRQ: return "OSC B FREQ";
    case P6_BPW: return "OSC B PW";
    case P6_BFIN: return "OSC B FINE";
    case P_E0 + P6_MIX: return "MIXER";
    case P_E0 + P6_CUT: return "CUTOFF";
    case P_E0 + P6_RES: return "RESONANCE";
    case P_E0 + P6_FENV: return "FILTER ENV";
    case P6_FATK: return "FILTER ATK";
    case P6_FDEC: return "FILTER DEC";
    case P6_FSUS: return "FILTER SUS";
    case P6_FREL: return "FILTER REL";
    case P_ATK: return "AMP ATK";
    case P_DEC: return "AMP DEC";
    case P_SUS: return "AMP SUS";
    case P_REL: return "AMP REL";
    case P6_PMENV: return "PMOD ENV";
    case P6_PMB: return "PMOD OSC B";
    case P_LRATE: return "LFO RATE";
    case P_M4AMT: return "WHEEL";
    case P_M3AMT: return "VEL > FLT";
    case P_DETUNE: return "DETUNE";
    case P6_VINT: return "VINTAGE";
    case P6_HPF: return "HIGH-PASS";
    case P6_SUB: return "SUB OSC";
    case P6_NOIS: return "NOISE";
    case P6_POLY: return "POLYPHONY";
    case P6_L2RATE: return "LFO B RATE";
    case P6_L2AMT: return "LFO B DEPTH";
    case P6_L2DST: return "LFO B DEST";
    case P_LEVEL: return "LEVEL";
    default: return 0;
    }
}
#endif
static void draw_big(void)
{
    char s[24];
    uint32_t c, gone = 0, now = fm1_ms;
    if (!(big.son | big.bon | big.kon | big.pon))
        return;
    if (big.page != ui.page || big.home != ui.home || ui.menu || ui.confirm || name_on() || ui.layer || ui.uboot ||
        seq_counting()) {
        big.son = big.bon = big.kon = big.pon = 0;
        ui.force = 1;                                   /* (what they covered) */
        return;
    }
    if (big.son && now - big.sms >= BIG_SND_MS)
        big.son = 0, gone = 1;
    if (big.bon && now - big.bms >= BIG_MS)
        big.bon = 0, gone = 1;
    if (big.pon && now - big.pms >= BIG_SND_MS)
        big.pon = 0, gone = 1;
    for (c = 0; c < 4u; c++)
        if ((big.kon >> c & 1u) && now - big.kms[c] >= BIG_MS)
            big.kon &= (uint8_t)~(1u << c), gone = 1;
    if (gone) {                                         /* one gone: the page whole again, the others drawn over it */
        ui.force = 1;
        return;
    }
    for (c = 0; c < 4u; c++)                            /* KNOB n: its value big in its own place (a card, or under */
        if ((big.kon >> c & 1u) && big.kw[c]) {         /* a P600 panel's knob) */
            int32_t bx = big.kx[c], bw = big.kw[c];
            if (large_face_has(big.val[c])) {           /* Guru-600 1.4.0 (Marc, 25/11): too wide for its place, the
                                                         * value and its unit in L anyway, the bubble wider, centred on
                                                         * its own place over the neighbours, inside the screen */
                int32_t need = ink_w(&AF_L, big.val[c]) + (big.unit[c][0] ? 4 + ink_w(&AF_M, big.unit[c]) : 0) + 8;
                if (need > bw) {
                    bx -= (need - bw) / 2;
                    bw = need < 240 ? need : 240;
                    bx = clamp(bx, 0, 240 - bw);
                }
            }
            big_bubble(bx, big.ky[c], bw, big.kh[c], big.kr[c], big.kbg[c], big.val[c], big.unit[c]);
        }
    if (big.bon && !big.kon) {                          /* the tempo: its digits in place, over the header's (Marc) */
        head_geo_t g;
        int32_t cx, bw;
        fmt_int(s, song.g[G_BPM]);
        head_geo(&g, s);
        cx = g.bx + HALF_UP(g.b[0] + g.b[2]);
        bw = ink_w(&AF_L, s) + 8;
        cx -= bw / 2;
        if (cx < 0)
            cx = 0;
        if (cx + bw > 240)
            cx = 240 - bw;
        big_bubble(cx, 0, bw, Y_LABEL, 0, T_BG, s, "");
    }
    if (big.pon) {                                      /* 1.3.1: a controller's parameter the page has no card for:
                                                         * its name (M), value (L, ACCENT) and unit (M), centred over
                                                         * the footer; another track's: T2 before its name */
        const track_t *t = &trk[big.ptrk];
        const param_desc_t *d = track_desc(t, big.pid);
        const char *u;
        char v[24], n[24];
        const aafont_t *vf;
        int32_t wn, wv, wu, x, yl = HALF_UP(48 - AF_L_CAP_H) - AF_L_CAP_Y;
        int32_t ym = yl + AF_L_CAP_Y + AF_L_CAP_H - AF_M_CAP_Y - AF_M_CAP_H;
        param_format(d, t->p[big.pid], v, &u);
        n[0] = 0;
        if (big.ptrk != song.sel) {
            n[0] = 'T';
            n[1] = (char)('1' + big.ptrk);
            n[2] = ' ';
            n[3] = 0;
        }
        {
            const char *nm = big.pid == P_LEVEL ? "LEVEL" : d->label;   /* (bank D's mixer: any engine) */
#if FELUCCA_P600
            if (eng_idx(t->eng_req) == ENGI_P600 && p6_big_name(big.pid))
                nm = p6_big_name(big.pid);
#endif
            str_cpy(n + str_len(n), nm, sizeof n - str_len(n));
        }
        vf = large_face_has(v) ? &AF_L : &AF_M;
        wn = ink_w(&AF_M, n) + 10;
        {   /* (Marc: the text must not move as the value changes: placed for the parameter's widest value, from its
             * lowest, middle and highest, the name and the value's start then fixed) */
            char m[24];
            const char *mu;
            int32_t k, w;
            wv = ink_w(vf, v);
            wu = u[0] ? 4 + ink_w(&AF_M, u) : 0;
            for (k = 0; k <= 8; k++) {                  /* (nine points over the range: ms, s, Hz, kHz each met) */
                param_format(d, d->min + (d->max - d->min) * k / 8, m, &mu);
                w = ink_w(vf, m);
                if (w > wv)
                    wv = w;
                w = mu[0] ? 4 + ink_w(&AF_M, mu) : 0;   /* (and the widest unit: ms then s must not move it) */
                if (w > wu)
                    wu = w;
            }
        }
        if (wn + wv + wu > 232)                         /* (no room: the unit goes, then the value in M) */
            wu = 0;
        if (wn + wv + wu > 232 && vf == &AF_L) {
            vf = &AF_M;
            wv = ink_w(vf, v);
        }
        x = HALF_UP(240 - wn - wv - wu);
        if (!u[0])
            wu = 0;
        cv_begin(240, 48, T_BG);
        cv_rect(0, 0, 240, 48, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H, "a controller's parameter centred over the footer");
        cv_text(x, ym, &AF_M, n, T_MID);
        cv_text(x + wn, vf == &AF_L ? yl : ym, vf, v, T_ACCENT);
        if (wu)
            cv_text(x + wn + ink_w(vf, v) + 4, ym, &AF_M, u, T_MID);   /* (the unit right after the value) */
        cv_blit(0, BIG_Y);
    }
    /* (the sound: draw_foot itself draws its name big, in place) */
}

static void ui_draw_page(uint32_t counting)
{
    if (ui.uboot) {
        draw_uboot();
        draw_head();
        return;
    }
    if (ui.menu) {
        draw_menu();
        ui.force = 0;
        return;
    }
    if (counting && !ui.confirm && !name_on()) {        /* the count-in: over the page (and a layer) */
        draw_countin();
        draw_head();
        return;
    }
    if (ui.confirm) {                                   /* the OCT- / OCT+ dialog */
        if (ui.force) {
            draw_confirm();
            ui.force = 0;
        }
        draw_head();                                    /* recording remains visible over confirmations */
        return;
    }
    if (name_on()) {                                    /* NAME: a user preset's or a project's (ui_name.c) */
        name_draw();
        return;
    }
    if (ui.layer) {                                     /* a layer's map over the page (ui_layer.c) */
        if (ui.force)
            draw_frame();
        draw_head();
        draw_layer();
        if (ui.hot_t)
            ui.hot_t--;
        if (ui.bpm_t)
            ui.bpm_t--;
        ui.force = 0;
        return;
    }
    if (!ui.home && !page_visible(ui.page)) {          /* an OP page of a track that is not DIGITAL (without
                                                         * FELUCCA_FM4: any track): EDIT 1 */
        ui.page = (uint8_t)page_first(FAM_EDIT);
        page_entered();
    }
    cursor_fix();
    if (ui.force)
        draw_frame();
    felucca_dbg.stage = 3;
    draw_head();
    felucca_dbg.stage = 4;
    draw_columns();
    felucca_dbg.stage = 5;
    draw_graph();
    if (ui.bpm_t)
        ui.bpm_t--;
    if (ui.hot_t)
        ui.hot_t--;
    if (ui.help_t)
        ui.help_t--;
    felucca_dbg.stage = 6;
    draw_foot();
    ui.force = 0;
}
