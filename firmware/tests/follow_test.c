/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: host test of the chord follow (firmware/src/follow.c): KEY, SCALE, FIT, the chord's note that counts,
 * a note-off ends the note its note-on started, kits neither follow nor lead, STOP clears the chords */
#define main hostsim_main
#include "hostsim.c"
#undef main
static int bad;
static void check(const char *what, int ok) { printf("follow: %-84s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
static uint32_t on3[3];
static void lead(uint32_t a, uint32_t b, uint32_t c)  /* track 1 plays the chord a b c, then lets it go */
{
    fol_on(&trk[0], a); fol_on(&trk[0], b); fol_on(&trk[0], c);
    fol_off(&trk[0], a); fol_off(&trk[0], b); fol_off(&trk[0], c);
}
static void follow3(uint32_t a, uint32_t b, uint32_t c)
{
    on3[0] = fol_on(&trk[1], a); on3[1] = fol_on(&trk[1], b); on3[2] = fol_on(&trk[1], c);
}
static void release3(uint32_t a, uint32_t b, uint32_t c) { fol_off(&trk[1], a); fol_off(&trk[1], b); fol_off(&trk[1], c); }
int main(void)
{
    host_tracks_init();
    host_preset(&trk[0], 0, 1); host_preset(&trk[1], 0, 1);
    trk[1].p[P_ROOT] = 0; trk[1].p[P_SCALE] = 1;           /* C major */
    fol[1] = (fol_t){1, FOL_KEY, FOL_ROOT, 0};
    lead(65, 69, 72);                                       /* F A C */
    follow3(60, 64, 67);                                    /* C E G */
    check("KEY, ROOT: C E G under an F chord plays F A C", on3[0] == 65u && on3[1] == 69u && on3[2] == 72u);
    release3(60, 64, 67);
    lead(69, 72, 77);                                       /* F in its 2nd inversion: A C F */
    follow3(60, 64, 67);
    check("  an inversion's root (A C F: F)", on3[0] == 65u);
    release3(60, 64, 67);
    lead(67, 71, 74);                                       /* G B D: +7 the far way, -5 the near */
    follow3(60, 64, 67);
    check("  the nearest way (G: down a fourth, -5)", on3[0] == 55u && fol_shift[1] == -5);
    release3(60, 64, 67);
    fol[1].mode = FOL_SCALE;
    lead(69, 72, 76);                                       /* A minor: A C E */
    follow3(60, 64, 67);
    check("SCALE: C E G in C major under Am plays A C E (in key)", on3[0] == 57u && on3[1] == 60u && on3[2] == 64u);
    release3(60, 64, 67);
    fol[1].mode = FOL_FIT;
    lead(62, 65, 69);                                       /* D F A */
    follow3(60, 64, 67);
    check("FIT: each note to the chord's nearest (C to D, E to F, G to F: a tie goes down)",
          on3[0] == 62u && on3[1] == 65u && on3[2] == 65u);
    release3(60, 64, 67);
    fol[1] = (fol_t){1, FOL_KEY, FOL_LOW, 0};
    lead(67, 71, 74);                                       /* G B D, LOW: G */
    follow3(60, 64, 67);
    check("NOTE LOW: the chord's lowest (G)", on3[0] == 55u);
    {
        uint32_t m = fol_off(&trk[1], 60);
        check("  a note-off ends the note its note-on became (55, not 60)", m == 55u);
        fol_off(&trk[1], 64); fol_off(&trk[1], 67);
    }
    fol_clear();
    follow3(60, 64, 67);
    check("STOP clears the chords: plays as written", on3[0] == 60u && on3[1] == 64u);
    release3(60, 64, 67);
    host_drums(&trk[1]);
    lead(65, 69, 72);
    follow3(36, 38, 42);
    check("a kit does not follow (DRUM)", on3[0] == 36u && on3[1] == 38u);
    printf(bad ? "FOLLOW TEST FAILED\n" : "follow: all checks ok\n");
    return bad != 0;
}
