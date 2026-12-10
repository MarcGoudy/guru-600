/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: chord follow (SCL > FOLLOW). A track written once in its own key (its ROOT, SCALE) follows the chords
 * another track plays. Per track: FOLLOW, the track whose chords it follows (OFF, T1..T4, not itself); MODE: KEY moves
 * every note by the distance from the track's ROOT to the chord's note, the nearest way (-6 .. +5 semitones); SCALE moves
 * each note along the track's own scale by as many degrees as the chord's note is from ROOT in that scale, so it stays
 * in key; FIT moves each note to the chord's nearest note; NOTE (KEY and SCALE): the chord's note that counts, its ROOT
 * (worked out from its notes, inversions too), its LOWEST, its HIGHEST or the one started LAST.
 * The chord is what the leading track sounds: the notes it started together (a step's, a chord key's, keys held at
 * once); a new one starts when it starts a note with none of its notes held. STOP clears the chords. Every note the
 * following track sounds moves (its steps, keys, MIDI, arpeggio: voice.c trk_note_on), what is recorded is what was
 * played. A kit (DRUM, slices: chord.c chord_kit) neither follows nor leads. Runs in the audio ISR with the notes.
 * The settings (fol) are the project's (project.c: kept in bit 7 of the FM6 patch bytes, after the lists). */
enum { FOL_KEY, FOL_SCALE, FOL_FIT };
enum { FOL_ROOT, FOL_LOW, FOL_HIGH, FOL_LAST };
#define FOL_MAXN 8u
typedef struct { uint8_t src, mode, note, rsv; } fol_t;    /* src 0: OFF, 1..4: T1..T4 */
static fol_t fol[NTRK];
static struct {
    uint8_t n, held, last;                                 /* the chord's notes, how many of them still held, the last */
    uint8_t note[FOL_MAXN];
} fol_ch[NTRK];
static uint8_t fol_map[NTRK][128];                         /* the note a key's note-on became, + 1 (0: none) */
static volatile int8_t fol_shift[NTRK];                    /* (the page: KEY / SCALE's last move, FIT: 0) */

static void fol_clear(void)                                /* STOP, a project load: the chords (a key still held keeps
                                                            * its mapping: its note-off ends the note it started) */
{
    memset(fol_ch, 0, sizeof fol_ch);
    memset((void *)fol_shift, 0, sizeof fol_shift);
}
static int fol_valid(const fol_t *f, uint32_t k)
{
    return f->src <= NTRK && f->src != k + 1u && f->mode <= FOL_FIT && f->note <= FOL_LAST;
}

/* the chord's root, worked out from its notes: the note under which the others stack best (a third and a fifth, or a
 * fourth below a root in an inversion), else its lowest */
static int32_t fol_root(uint32_t k)
{
    uint32_t i, j, pcs = 0, best = 0, bs = 0;
    int32_t low = 127;
    for (i = 0; i < fol_ch[k].n; i++) {
        pcs |= 1u << (fol_ch[k].note[i] % 12u);
        if (fol_ch[k].note[i] < low) low = fol_ch[k].note[i];
    }
    for (i = 0; i < 12u; i++) {
        uint32_t s = 0;
        if (!((pcs >> i) & 1u)) continue;
        for (j = 0; j < 12u; j++) {
            if (!((pcs >> j) & 1u)) continue;
            uint32_t iv = (j + 12u - i) % 12u;
            s += iv == 7u ? 3u : iv == 3u || iv == 4u ? 2u : iv == 10u || iv == 11u ? 1u : 0u;
        }
        if (s > bs || (s == bs && (uint32_t)((int32_t)i - low % 12 + 12) % 12u == 0u)) { bs = s; best = i; }
    }
    return bs ? (int32_t)best : low % 12;
}
static int32_t fol_pick(uint32_t k, uint32_t how)          /* the chord's note that counts (pitch class 0..11), -1: none */
{
    uint32_t i;
    int32_t v;
    if (!fol_ch[k].n) return -1;
    if (how == FOL_ROOT) return fol_root(k);
    if (how == FOL_LAST) return fol_ch[k].last % 12;
    v = fol_ch[k].note[0];
    for (i = 1; i < fol_ch[k].n; i++)
        if (how == FOL_LOW ? fol_ch[k].note[i] < v : fol_ch[k].note[i] > v) v = fol_ch[k].note[i];
    return v % 12;
}
static int32_t fol_degree(uint32_t mask, int32_t root, int32_t pc)   /* pc's degree in the scale from root (pc snapped
                                                                       * down onto it) */
{
    int32_t d = 0, i, rel = (pc - root + 120) % 12;
    while (rel > 0 && !((mask >> rel) & 1u)) rel--;
    for (i = 0; i < rel; i++) d += (mask >> i) & 1u;
    return d;
}
static int32_t fol_step(uint32_t mask, int32_t root, int32_t n, int32_t deg)   /* n moved deg degrees along the scale */
{
    int32_t g = 0;
    while (deg > 0 && g++ < 96) { n++; if ((mask >> ((n - root + 120) % 12)) & 1u) deg--; }
    while (deg < 0 && g++ < 96) { n--; if ((mask >> ((n - root + 120) % 12)) & 1u) deg++; }
    return n;
}

/* note n of track t: where it sounds (the follow) */
static uint32_t fol_move(const track_t *t, uint32_t n)
{
    uint32_t k = (uint32_t)(t - trk) % NTRK, s = fol[k].src, L;
    int32_t m = (int32_t)n, c;
    if (!s || chord_kit(t)) return n;
    L = s - 1u;
    if (chord_kit(&trk[L]) || !fol_ch[L].n) return n;
    if (fol[k].mode == FOL_FIT) {                          /* the chord's nearest note (below on a tie) */
        int32_t best = m, bd = 99, i;
        for (i = 0; i < (int32_t)fol_ch[L].n; i++) {
            int32_t pc = fol_ch[L].note[i] % 12, d = (pc - m % 12 + 12) % 12, up = d, dn = 12 - d;
            if (!d) { best = m; bd = 0; break; }
            if (dn <= bd) { bd = dn; best = m - dn; }
            if (up < bd) { bd = up; best = m + up; }
        }
        fol_shift[k] = 0;
        m = best;
    } else if ((c = fol_pick(L, fol[k].note)) >= 0) {
        int32_t root = t->p[P_ROOT], d = (c - root + 120) % 12;
        if (fol[k].mode == FOL_KEY) {
            if (d > 5) d -= 12;                            /* the nearest way */
            m += d;
            fol_shift[k] = (int8_t)d;
        } else {
            uint32_t mask = scale_mask(t);
            int32_t deg = fol_degree(mask, root, c), nd = 0, i;
            for (i = 0; i < 12; i++) nd += (mask >> i) & 1u;
            if (nd && deg > nd / 2) deg -= nd;             /* the nearest way here too */
            m = fol_step(mask, root, m, deg);
            fol_shift[k] = (int8_t)deg;
        }
    }
    return (uint32_t)clamp(m, 0, 127);
}

/* voice.c trk_note_on: the leader's chord kept, the follower's note moved (its note-off finds it again) */
static uint32_t fol_on(track_t *t, uint32_t n)
{
    uint32_t k = (uint32_t)(t - trk) % NTRK, m;
    if (n > 127u) return n;
    if (!chord_kit(t)) {                                   /* (any track may lead: its chord, as it sounds) */
        if (!fol_ch[k].held) fol_ch[k].n = 0;
        if (fol_ch[k].n < FOL_MAXN) fol_ch[k].note[fol_ch[k].n++] = (uint8_t)n;
        fol_ch[k].held++;
        fol_ch[k].last = (uint8_t)n;
    }
    m = fol_move(t, n);
    fol_map[k][n] = (uint8_t)(m + 1u);
    return m;
}
static uint32_t fol_off(track_t *t, uint32_t n)
{
    uint32_t k = (uint32_t)(t - trk) % NTRK, m;
    if (n > 127u) return n;
    if (fol_ch[k].held && !chord_kit(t)) fol_ch[k].held--;
    m = fol_map[k][n];
    fol_map[k][n] = 0;
    return m ? m - 1u : n;
}
