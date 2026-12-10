/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: host test of the lists (firmware/src/lists.c) on the pattern pool (pool.c, pattern.c) over a simulated
 * NOR flash: keeping a track's pattern, going from entry to entry stopped, SONG OFF / ON / ONCE playing, a launch while
 * playing with the pattern left waiting in RAM until the stop, a rest, a chain. */
#define LISTS_REAL 1
#define main hostsim_main
#include "hostsim.c"
#undef main

static uint8_t nor[0x100000];
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off) { memset(nor + off, 0xFF, 4096); return 0; }
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    for (uint32_t i = 0; i < n; i++) nor[off + i] &= s[i];
    return 0;
}
static uint8_t flash_ok = 1;
#include "../firmware/src/storage.c"
#define PROJ_HOST 1
#include "../firmware/src/project.c"
#include "../firmware/src/pool.c"
#include "../firmware/src/pattern.c"
static char last_msg[32];
static void ui_message(const char *s) { snprintf(last_msg, sizeof last_msg, "%s", s); }
#include "../firmware/src/lists.c"

static int bad;
static void check(const char *what, int ok) { printf("lists: %-86s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }

static void notes(uint32_t k, uint32_t base)        /* four steps, notes base, base + 1 .. */
{
    for (uint32_t i = 0; i < 4u; i++) put_step(&trk[k], i, 1, (const uint8_t[]){(uint8_t)(base + i)}, ST_NOTE, 0);
}
static int has(uint32_t k, uint32_t base)
{
    for (uint32_t i = 0; i < 4u; i++)
        if (trk[k].step[i].n != 1u || trk[k].step[i].note[0] != base + i) return 0;
    return 1;
}
static void run(uint32_t samples)                    /* the audio, with the main loop's lists_poll between blocks */
{
    int32_t o[2 * CTL];
    for (uint32_t s = 0; s < samples; s += CTL) {
        mix_block(o, CTL);
        if ((s / CTL) % 8u == 0u) lists_poll();
    }
    lists_poll();
}
#define PASS 22050u                                  /* 4 steps of 1/16 at 120 BPM */

int main(void)
{
    uint32_t k;
    memset(nor, 0xFF, sizeof nor);
    host_tracks_init();
    song.g[G_BPM] = 120;
    pool_boot();
    lists_defaults();
    for (k = 0; k < NTRK; k++) { trk[k].p[P_SLEN] = 4; trk[k].p[P_SDIV] = 2; trk_pat[k] = PL_N; }
    for (k = 0; k < LP_OUT; k++) lp.out_id[k] = LP_NONE;
    for (k = 0; k < NTRK; k++) lp.out_slot[k] = LP_NONE;

    /* stopped */
    notes(0, 60);
    check("a track's steps kept: pattern 01 on its entry A", !lists_keep(0) && trk_pat[0] == 0u && lists.pat[0][0] == 1u &&
          pool_used(0));
    check("onto the empty entry B: no steps", !lists_go(0, 1) && lists.cur[0] == 1u && !trk[0].step[0].n && trk_pat[0] == PL_N);
    notes(0, 70);
    check("back onto A: its notes; B's notes became pattern 02", !lists_go(0, 0) && has(0, 60) && lists.pat[0][1] == 2u &&
          pool_used(1));
    check("onto B again: its notes", !lists_go(0, 1) && has(0, 70) && trk_pat[0] == 1u);
    lists_go(0, 0);
    trk[0].step[0].note[0] = 61;                     /* an edit of A */
    lists_go(0, 1);
    lists_go(0, 0);
    check("an edit of A kept when the track left it", trk[0].step[0].note[0] == 61u);
    trk[0].step[0].note[0] = 60;
    lists_keep(0);

    /* SONG ON: A, B, A, B .. */
    lists.song = SONG_ON;
    lists.reps[0][0] = 1;                            /* A 2x */
    lists_before_play(); transport_req = 1;
    run(PASS / 2u);
    check("SONG ON: A plays first", lists.cur[0] == 0u && has(0, 60));
    run(PASS);
    check("  A again (2x)", lists.cur[0] == 0u);
    run(PASS);
    check("  then B", lists.cur[0] == 1u && has(0, 70));
    run(PASS);
    check("  then A again (after the last, the first)", lists.cur[0] == 0u && has(0, 60));
    transport_req = 2; run(CTL * 4u);
    check("STOP: nothing waits (nothing was changed)", lp.out_id[0] == LP_NONE && lp.out_id[1] == LP_NONE);

    /* a launch while playing, the pattern left changed: waits, written at the stop */
    lists.song = SONG_OFF;
    lists_go(0, 0);
    lists_before_play(); transport_req = 1;
    run(PASS / 4u);
    trk[0].step[2].note[0] = 99;                     /* recorded into A while it plays */
    check("a launch to B while playing (LOOP): staged", !lists_launch(0, 1) && lp.armed[0]);
    run(PASS);
    check("  B comes in at A's pass end", lists.cur[0] == 1u && has(0, 70));
    check("  A as it was edited waits in RAM", lp.out_id[0] == 0u || lp.out_id[1] == 0u || lp.out_id[2] == 0u ||
          lp.out_id[3] == 0u);
    transport_req = 2; run(CTL * 4u);
    {
        pt_t p;
        pt_load(&p, 0, &trk[0]);
        check("  STOP: A's edit written to the pool, nothing waits", p.step[2].note[0] == 99u && lp.out_id[0] == LP_NONE &&
              lp.out_id[1] == LP_NONE && lp.out_id[2] == LP_NONE && lp.out_id[3] == LP_NONE);
    }

    /* a rest between A and B; SONG ONCE stops at the end, every track back on its first entry */
    lists_go(0, 0);
    lists.pat[0][2] = lists.pat[0][1];               /* C: B's pattern */
    lists.pat[0][1] = ENT_REST;                      /* B: a rest */
    lists.reps[0][0] = 0;
    lists.song = SONG_ONCE;
    lists_before_play(); transport_req = 1;
    run(PASS / 2u);
    check("SONG ONCE: A", lists.cur[0] == 0u && song.playing);
    run(PASS);
    check("  then the rest: silent, no steps", lists.cur[0] == 1u && !trk[0].step[0].n);
    run(PASS);
    check("  then C (B's pattern)", lists.cur[0] == 2u && has(0, 70));
    run(PASS + CTL * 64u);
    check("  the end: the transport stops", !song.playing);
    run(CTL * 8u);
    check("  every track back on its first entry (A, with its edit)", lists.cur[0] == 0u && trk[0].step[0].note[0] == 60u &&
          trk[0].step[2].note[0] == 99u);

    /* a chain: A on into B, looped (SONG OFF) */
    lists.song = SONG_OFF;
    lists.pat[0][1] = 2; lists.pat[0][2] = 0;
    lists.reps[0][0] = REPS_CHAIN;
    lists_go(0, 0);
    lists_before_play(); transport_req = 1;
    run(PASS / 2u);
    run(PASS);
    check("a chain A-B, SONG OFF: B after A", lists.cur[0] == 1u);
    run(PASS);
    check("  then A again (the chain loops)", lists.cur[0] == 0u);
    transport_req = 2; run(CTL * 4u);

    /* the launch points: NOW keeps the playhead, BAR waits for the bar line (the click's count) */
    lists.reps[0][0] = 0;
    lists_go(0, 0);
    lists.launch = LAUNCH_NOW;
    lists_before_play(); transport_req = 1;
    run(PASS / 2u + CTL * 4u);                       /* into its third step */
    {
        uint32_t idx = trk[0].seq_idx;
        lists_launch(0, 1);
        run(CTL * 2u);
        check("LAUNCH NOW: B at once, the playhead where it was", lists.cur[0] == 1u && trk[0].seq_idx == idx);
    }
    transport_req = 2; run(CTL * 4u);
    lists_go(0, 0);
    lists.launch = LAUNCH_BAR;
    trk[0].p[P_SLEN] = 2;                            /* a pass of 2 steps: its end is not the bar's */
    lists_before_play(); transport_req = 1;
    run(PASS / 8u);
    lists_launch(0, 1);
    run(PASS / 4u + CTL * 8u);                       /* past its pass end (2 steps), not yet the bar (16 steps) */
    check("LAUNCH BAR: not at the pass end", lists.cur[0] == 0u && lp.armed[0]);
    run(4u * PASS);
    check("  at the bar line", lists.cur[0] == 1u);
    transport_req = 2; run(CTL * 4u);
    trk[0].p[P_SLEN] = 4;
    lists.launch = LAUNCH_LOOP;
    /* as on the FM-1 (9/12): T4, A empty, B a pattern, C a rest; SONG ON from B: B, C, B, C .. and no new pattern */
    {
        uint32_t used0 = 0, used1 = 0, i, seen[8];
        for (i = 0; i < PL_N; i++) used0 += pool_used(i);
        lists.song = SONG_ON;
        lists.pat[3][0] = 0; lists.pat[3][1] = (uint8_t)(trk_pat[0] + 1u); lists.pat[3][2] = ENT_REST;
        lists.reps[3][1] = lists.reps[3][2] = 0;
        trk[3].p[P_SLEN] = 4; trk[3].p[P_SDIV] = 2;
        lists_go(3, 1);
        lists_before_play(); transport_req = 1;
        run(PASS / 2u);
        for (i = 0; i < 6u; i++) { seen[i] = lists.cur[3]; run(PASS); }
        transport_req = 2; run(CTL * 8u);
        for (i = 0; i < PL_N; i++) used1 += pool_used(i);
        printf("lists: T4 %u %u %u %u %u %u; patterns %u -> %u\n", seen[0], seen[1], seen[2], seen[3], seen[4], seen[5], used0, used1);
        check("SONG ON over a rest: B, C, B, C (back to the span's first after the rest)",
              seen[0] == 1u && seen[1] == 2u && seen[2] == 1u && seen[3] == 2u && seen[4] == 1u);
        check("  no pattern made for the rest", used1 == used0);
        lists.song = SONG_OFF;
    }
    /* as on the FM-1 (9/12): T2 holds music and has no list; SONG ON plays it as it is, keeps it, makes no pattern */
    {
        uint32_t used0 = 0, used1 = 0, i;
        uint8_t keep[sizeof trk[1].step];
        for (i = 0; i < NENT; i++) { lists.pat[1][i] = 0; lists.reps[1][i] = 0; }
        lists.cur[1] = 0; trk_pat[1] = PL_N;
        trk[1].p[P_SLEN] = 4; trk[1].p[P_SDIV] = 2;
        trk[1].step[0].n = 1; trk[1].step[2].n = 1;
        memcpy(keep, trk[1].step, sizeof keep);
        for (i = 0; i < PL_N; i++) used0 += pool_used(i);
        lists.song = SONG_ON;
        lists_before_play(); transport_req = 1;
        run(PASS * 4u);
        check("SONG ON, a track with music and no list: its steps kept while playing", !memcmp(keep, trk[1].step, sizeof keep));
        transport_req = 2; run(CTL * 8u);
        for (i = 0; i < PL_N; i++) used1 += pool_used(i);
        check("  and after STOP", !memcmp(keep, trk[1].step, sizeof keep));
        check("  no list entry made for it (no waiting copy)", lists.pat[1][0] == 0u || used1 == used0 + 1u);
        printf("lists: T2 no list: patterns %u -> %u, entry A %u\n", used0, used1, lists.pat[1][0]);
        lists.song = SONG_OFF;
    }
    printf(bad ? "LISTS TEST FAILED\n" : "lists: all checks ok\n");
    return bad != 0;
}

