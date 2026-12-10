/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: each track's list and the song, in place of 1.2's song chain (song_chain.c, retired).
 *
 * The notes live in the pattern pool (pool.c, pattern.c): 64 patterns, every project's. Each track has a list of NENT
 * entries (A..P). An entry names a pattern (pat 1..64: its id + 1), a rest (ENT_REST) or nothing (0), and its REPS:
 * the passes it plays (0..15: 1x..16x) or REPS_CHAIN (it goes on into the next entry as one long pattern). A track is
 * on one of its entries (lists.cur): its steps (trk[k].step, P_SLEN .. P_SGATE, P_SQNT, its records) are that entry's
 * pattern as it is now, edited in place; trk_pat[k] says which pattern they are (PL_N: none yet, a new one when kept).
 *
 * Keeping: a track's pattern goes back to the pool (lists_keep) when the track leaves its entry, at the autosave's
 * quiet stop, and before a project save or load and a backup. The pool skips a write of the same bytes. Stopped, a
 * write goes straight to flash; playing (an erase mutes the audio) the pattern a track leaves waits in RAM (lp_out, up
 * to LP_OUT of them, whatever reads it then reads that copy) and is written at the next stop. With no room left to
 * wait, a switch that would leave a changed pattern does not happen ("PATTERNS FULL").
 *
 * Playing: SONG OFF, each track loops its entry (a chain: its parts in turn). SONG ON, a track moves to its next entry
 * at its pass end once the entry's REPS are played: the list runs from its first entry naming a pattern or a rest to
 * its last; an empty entry between them is a rest for its REPS; after the last, the first again. SONG ONCE plays every
 * list once, then the transport stops and every track is back on its first entry. A switch the player asks for
 * (lists_launch) comes in at the track's pass end (LAUNCH LOOP), on the next bar or beat as the click counts them
 * (BAR, BEAT: four 1/16 steps a beat, 4/4) from the pattern's first step, or at once (NOW: the playhead goes on where
 * it is, in the new pattern).
 * The main loop stages the pattern a track goes to next (lp_stage, decoded from the pool or a waiting copy) and arms it;
 * the audio ISR (lists_tick, before the tracks tick) swaps it in at the track's point, the track's pattern as it was
 * going to lp_out. */
/* (NENT, ENT_REST, REPS_CHAIN, LP_OUT, LP_NONE, SONG_*, LAUNCH_* and lists_t: lists_hooks.h, the projects keep them) */

static struct {
    volatile uint8_t armed[NTRK];                   /* a staged switch waits for its point (ISR takes it) */
    volatile uint8_t done[NTRK];                    /* the ISR switched: the main loop takes the pattern left */
    uint8_t to[NTRK];                               /* the entry staged */
    uint8_t to_id[NTRK];                            /* .. its pattern (PL_N: none, a rest or an empty entry) */
    uint8_t when[NTRK];                             /* LAUNCH_LOOP / NOW; the song's: LOOP, once its passes are played */
    uint8_t song_move[NTRK];                        /* the staged switch is the song's (it waits for left == 0) */
    uint8_t out_slot[NTRK];                         /* the lp_out the switch leaves its pattern in, LP_NONE: none */
    uint8_t left[NTRK];                             /* passes still to play on the entry (the song) */
    uint8_t ended[NTRK];                            /* ONCE: the track played its list */
    uint32_t carry[NTRK];                           /* samples past the pass end, into the new pattern's first step */
    uint8_t out_id[LP_OUT];                         /* the pattern each lp_out holds, LP_NONE: free */
    uint8_t out_from[LP_OUT][2];                    /* .. a new one (out_id PL_N): its track and entry (an id when kept) */
    uint8_t running, stop_req;
} lp = {                                            /* (free from power-on: a FM-1 with no project loaded too) */
    .out_slot = {LP_NONE, LP_NONE, LP_NONE, LP_NONE}, .out_id = {LP_NONE, LP_NONE, LP_NONE, LP_NONE},
};
_Static_assert(NTRK == 4 && LP_OUT == 4, "lp's initialiser");
static pt_t lp_stage[NTRK];                         /* (the audio ISR's swap reads them: off the pool, 1.2's chain room) */
static pt_t lp_out[LP_OUT];
static pt_t lp_work;                                /* main loop */

static void seq_release(track_t *t);
static void seq_stop(void);
static uint32_t div_samples(uint32_t div);
static uint32_t step_samples(const track_t *t, uint32_t period, uint32_t idx);
static void ui_message(const char *s);

static uint32_t ent_id(uint32_t k, uint32_t e)      /* entry e's pattern id, PL_N: none */
{
    uint32_t p = lists.pat[k][e % NENT];
    return p >= 1u && p <= PL_N ? p - 1u : PL_N;
}
static int ent_rest(uint32_t k, uint32_t e) { return lists.pat[k][e % NENT] == ENT_REST; }
static int ent_empty(uint32_t k, uint32_t e) { return !lists.pat[k][e % NENT]; }
static uint32_t ent_reps(uint32_t k, uint32_t e)    /* passes (1..16); a chained one: 1 */
{
    uint32_t r = lists.reps[k][e % NENT];
    return r >= REPS_CHAIN ? 1u : r + 1u;
}

static void lists_defaults(void)
{
    memset(&lists, 0, sizeof lists);
    lists.song = SONG_OFF;
    lists.launch = LAUNCH_LOOP;
}
static int lists_valid(const lists_t *l)
{
    uint32_t k, e;
    for (k = 0; k < NTRK; k++) {
        if (l->cur[k] >= NENT) return 0;
        for (e = 0; e < NENT; e++)
            if (l->pat[k][e] > ENT_REST || l->reps[k][e] > REPS_CHAIN) return 0;
    }
    return l->song <= SONG_ONCE && l->launch <= LAUNCH_NOW;
}

/* the span of track k's list: its first and last entry naming a pattern or a rest; 0 when it has none */
static int lists_span(uint32_t k, uint32_t *first, uint32_t *last)
{
    uint32_t e;
    int f = -1, l = -1;
    for (e = 0; e < NENT; e++)
        if (!ent_empty(k, e)) { if (f < 0) f = (int)e; l = (int)e; }
    if (f < 0) return 0;
    *first = (uint32_t)f; *last = (uint32_t)l;
    return 1;
}
/* the chain the entry e of track k is in: its first part (*a) and last (*b) */
static void lists_chain(uint32_t k, uint32_t e, uint32_t *a, uint32_t *b)
{
    uint32_t i = e;
    while (i > 0 && lists.reps[k][i - 1u] == REPS_CHAIN && !ent_empty(k, i - 1u)) i--;
    *a = i;
    i = e;
    while (i + 1u < NENT && lists.reps[k][i] == REPS_CHAIN && !ent_empty(k, i + 1u)) i++;
    *b = i;
}
/* where track k goes after entry e has played (its passes): SONG OFF loops e (a chain: its next part, the first after the
 * last); ON / ONCE the next entry of the span (a chain's last part repeats the whole chain REPS times: *rep says it);
 * ONCE past the last: NENT (the end) */
static uint32_t lists_next(uint32_t k, uint32_t e)
{
    uint32_t a, b, f, l;
    lists_chain(k, e, &a, &b);
    if (lists.song == SONG_OFF || !lists_span(k, &f, &l))
        return e < b ? e + 1u : a;
    if (e < b) return e + 1u;
    if (b < l) return b + 1u;
    return lists.song == SONG_ONCE ? NENT : f;
}

/* ---- keeping a track's pattern ---- */
/* the pool, or a waiting copy, holds pattern id: -> p */
static int lists_read(pt_t *p, uint32_t id, const track_t *t)
{
    uint32_t i;
    for (i = 0; i < LP_OUT; i++)
        if (lp.out_id[i] == id) { *p = lp_out[i]; return 0; }
    return pt_load(p, id, t);
}
/* track k's pattern as it is now: a new one (none yet, steps used) gets the first free number on its entry. Stopped:
 * written (the pool skips the same bytes). 0 ok, 1 PATTERNS FULL, < 0 a flash error */
static int lists_keep(uint32_t k)
{
    uint32_t id = trk_pat[k], e = lists.cur[k];
    pt_of_track(&lp_work, k);
    if (id >= PL_N) {
        if (!pt_used(&lp_work)) return 0;            /* nothing to keep */
        if ((id = pool_free_id(0)) >= PL_N) return 1;
        trk_pat[k] = (uint8_t)id;
        lists.pat[k][e] = (uint8_t)(id + 1u);
        if (lists.reps[k][e] > REPS_CHAIN) lists.reps[k][e] = 0;
    }
    return pt_save(&lp_work, id);
}
static int lists_keep_all(void)                     /* every track, and every waiting copy (stopped only) */
{
    uint32_t k, i;
    int rc = 0, r;
    if (song.playing) return 0;
    for (i = 0; i < LP_OUT; i++) {
        if (lp.out_id[i] == LP_NONE) continue;
        if (lp.out_id[i] == 0xFEu) { lp.out_id[i] = LP_NONE; continue; }   /* (a place kept for a switch never made) */
        if (lp.out_id[i] >= PL_N) {                 /* a new one, left playing: its number now */
            uint32_t id = pool_free_id(0), tk = lp.out_from[i][0], te = lp.out_from[i][1];
            if (id >= PL_N) { rc = rc ? rc : 1; continue; }
            if (tk < NTRK && te < NENT && !lists.pat[tk][te]) lists.pat[tk][te] = (uint8_t)(id + 1u);
            lp.out_id[i] = (uint8_t)id;
        }
        if ((r = pt_save(&lp_out[i], lp.out_id[i])) != 0) { rc = rc ? rc : r; continue; }
        lp.out_id[i] = LP_NONE;
    }
    for (k = 0; k < NTRK; k++)
        if ((r = lists_keep(k)) != 0 && !rc) rc = r;
    return rc;
}

/* track k onto entry e, stopped: its pattern kept, the entry's loaded (a rest or an empty entry: no steps, the timing
 * the track has). 0 ok, 1 PATTERNS FULL */
static int lists_go(uint32_t k, uint32_t e)
{
    uint32_t id;
    int rc;
    if (k >= NTRK || e >= NENT) return -1;
    if ((rc = lists_keep(k)) != 0) return rc;
    id = ent_id(k, e);
    if (id < PL_N) lists_read(&lp_work, id, &trk[k]);
    else pt_clear(&lp_work, &trk[k]);
    seq_release(&trk[k]);
    pt_to_track(&lp_work, k);
    trk_pat[k] = (uint8_t)id;
    lists.cur[k] = (uint8_t)e;
    lp.left[k] = (uint8_t)ent_reps(k, e);
    lp.armed[k] = 0;
    return 0;
}

/* ---- playing ---- */
static int lists_out_free(void)                     /* a free lp_out, -1: none */
{
    uint32_t i;
    for (i = 0; i < LP_OUT; i++)
        if (lp.out_id[i] == LP_NONE) return (int)i;
    return -1;
}
/* stage track k's switch to entry e (playing): its pattern decoded, a place for the one it leaves. 0, 1 PATTERNS FULL */
static int lists_stage(uint32_t k, uint32_t e, uint32_t when, uint32_t song_move)
{
    int o;
    uint32_t id;
    if (lp.armed[k]) return 0;                      /* (one at a time: the staged one stands) */
    o = lists_out_free();
    if (o < 0) return 1;
    id = ent_id(k, e);
    if (id < PL_N) lists_read(&lp_stage[k], id, &trk[k]);
    else pt_clear(&lp_stage[k], &trk[k]);
    lp.out_slot[k] = (uint8_t)o;
    lp.out_id[o] = 0xFEu;                           /* (reserved: the ISR fills it) */
    lp.to[k] = (uint8_t)e;
    lp.to_id[k] = (uint8_t)id;
    lp.when[k] = (uint8_t)when;
    lp.song_move[k] = (uint8_t)song_move;
    RING_PUBLISH();
    lp.armed[k] = 1;
    return 0;
}
static void lists_unstage(uint32_t k)               /* main loop: the staged switch dropped */
{
    uint32_t f = motion_guard();                    /* (IRQs off on the device, as motion.c's writes) */
    if (lp.armed[k]) {
        lp.armed[k] = 0;
        if (lp.out_slot[k] < LP_OUT && lp.out_id[lp.out_slot[k]] == 0xFEu) lp.out_id[lp.out_slot[k]] = LP_NONE;
        lp.out_slot[k] = LP_NONE;
    }
    motion_unguard(f);
}

/* the player asks track k onto entry e: stopped at once; playing at the launch point. 0, 1 PATTERNS FULL */
static int lists_launch(uint32_t k, uint32_t e)
{
    if (k >= NTRK || e >= NENT) return -1;
    if (!song.playing) return lists_go(k, e);
    lists_unstage(k);
    return lists_stage(k, e, lists.launch, 0);
}

/* audio ISR: the switch armed for track k, at its point. The track's pattern goes to its lp_out, the staged one in */
static __attribute__((noinline)) void lists_swap(uint32_t k, uint32_t carry)
{
    track_t *t = &trk[k];
    uint32_t o = lp.out_slot[k];
    if (o < LP_OUT) {
        pt_of_track(&lp_out[o], k);
        lp.out_id[o] = trk_pat[k];
        lp.out_from[o][0] = (uint8_t)k;
        lp.out_from[o][1] = lists.cur[k];
    }
    seq_release(t);
    pt_to_track(&lp_stage[k], k);
    trk_pat[k] = lp.to_id[k];
    lists.cur[k] = lp.to[k];
    lp.left[k] = (uint8_t)ent_reps(k, lp.to[k]);
    lp.out_slot[k] = LP_NONE;
    lp.armed[k] = 0;
    lp.done[k] = 1;
    lp.carry[k] = carry;
    t->seq_idx = (uint16_t)(t->p[P_SLEN] - 1);
    t->seq_pos = 0x7FFFFFFFu;                       /* its first step on this block, `carry` samples in */
    t->rh_n = t->rskip_n = 0;
}

/* NOW: the staged pattern in, the playhead where it is (its step and the time into it kept) */
static void lists_swap_now(uint32_t k)
{
    track_t *t = &trk[k];
    uint16_t idx = t->seq_idx;
    uint32_t pos = t->seq_pos;
    lists_swap(k, 0);
    if (pos < 0x7FFFFFFFu) {
        t->seq_idx = (uint16_t)(idx % (uint32_t)(t->p[P_SLEN] ? t->p[P_SLEN] : 1));
        t->seq_pos = pos;
    }
}
/* audio ISR, each block before the tracks tick: each track's pass end in this block counts its passes and takes its
 * staged switch; BAR and BEAT on the click's count (seq.c click_tick: clk_pos into the 1/16 step clk_step, 16 a bar);
 * NOW at once */
static void lists_tick(uint32_t n)
{
    uint32_t k, beat = 0, bar = 0, at = 0;
    if (!lp.running) return;
    if (clk_pos != CLK_START) {                     /* a beat or a bar starts in this block: `at` samples in */
        uint32_t p = div_samples(2);
        if (clk_pos + n >= p) {
            uint32_t s = (clk_step + 1u) & 15u;
            beat = !(s & 3u);
            bar = !s;
            at = clk_pos + n - p;
        }
    }
    for (k = 0; k < NTRK; k++) {
        track_t *t = &trk[k];
        uint32_t length, len = (uint32_t)t->p[P_SLEN];
        if (lp.ended[k]) continue;
        if (lp.armed[k] && !lp.song_move[k] && lp.when[k] != LAUNCH_LOOP) {
            if (lp.when[k] == LAUNCH_NOW) lists_swap_now(k);
            else if ((lp.when[k] == LAUNCH_BAR && bar) || (lp.when[k] == LAUNCH_BEAT && beat)) lists_swap(k, at);
            continue;
        }
        if (t->seq_pos >= 0x7FFFFFFFu || t->seq_idx + 1u != (len ? len : 1u))
            continue;
        length = step_samples(t, div_samples((uint32_t)t->p[P_SDIV]), t->seq_idx);
        if (t->seq_pos + n < length)
            continue;
        if (lp.left[k] > 1u) lp.left[k]--;
        else lp.left[k] = 0;
        if (lp.armed[k] && (!lp.song_move[k] || !lp.left[k]))
            lists_swap(k, t->seq_pos + n - length);
        else if (!lp.left[k] && lists.song == SONG_ONCE && lists_next(k, lists.cur[k]) >= NENT) {
            lp.ended[k] = 1;                        /* ONCE: its list played; silent from here */
            seq_release(t);
            lp.stop_req = 1;
        }
    }
}
static uint32_t lists_carry(const track_t *t)       /* seq_tick: a new pass's first step, how far in */
{
    uint32_t k = (uint32_t)(t - trk), c = lp.carry[k % NTRK];
    lp.carry[k % NTRK] = 0;
    return c;
}
static int lists_silent(const track_t *t) { return lp.running && lp.ended[(uint32_t)(t - trk) % NTRK]; }
static int lists_switching(const track_t *t) { return lp.armed[(uint32_t)(t - trk) % NTRK]; }

/* PLAY (seq_start, the ISR side of the transport) */
static void lists_start(void)
{
    uint32_t k;
    for (k = 0; k < NTRK; k++) {
        lp.left[k] = (uint8_t)ent_reps(k, lists.cur[k]);
        lp.ended[k] = 0;
        lp.carry[k] = 0;
        lp.done[k] = 0;
    }
    lp.stop_req = 0;
    lp.running = 1;
}
static void lists_stop(void)                        /* STOP (seq_stop) */
{
    uint32_t k;
    lp.running = 0;
    for (k = 0; k < NTRK; k++) {                    /* (a switch staged, not made: its place freed) */
        if (lp.out_slot[k] < LP_OUT && lp.out_id[lp.out_slot[k]] == 0xFEu) lp.out_id[lp.out_slot[k]] = LP_NONE;
        lp.out_slot[k] = LP_NONE;
        lp.armed[k] = 0;
    }
}

/* main loop: ONCE from the top before PLAY; the song's next entries staged; switches done taken; the waiting copies
 * written once stopped; ONCE's end stops the transport */
static void lists_before_play(void)
{
    uint32_t k, f, l;
    if (lists.song != SONG_ONCE) return;
    for (k = 0; k < NTRK; k++)
        if (lists_span(k, &f, &l) && lists.cur[k] != f) lists_go(k, f);
}
static void lists_after_stop(void);
static void lists_poll(void)
{
    static uint8_t was_playing;
    uint32_t k, i;
    if (was_playing && !song.playing) lists_after_stop();
    was_playing = song.playing;
    for (k = 0; k < NTRK; k++) {
        if (lp.done[k]) {
            lp.done[k] = 0;
            for (i = 0; i < LP_OUT; i++) {          /* a copy the same as the pool's (or empty and new): no wait */
                if (lp.out_id[i] == LP_NONE || lp.out_id[i] == 0xFEu) continue;
                if (lp.out_id[i] >= PL_N ? !pt_used(&lp_out[i]) : pt_same(&lp_out[i], lp.out_id[i]))
                    lp.out_id[i] = LP_NONE;
            }
        }
        if (song.playing && lp.running && lists.song != SONG_OFF && !lp.armed[k] && !lp.ended[k]) {
            uint32_t e = lists_next(k, lists.cur[k]);  /* (the same entry again, or a track with no list: it loops) */
            if (e < NENT && e != lists.cur[k] && lists_stage(k, e, LAUNCH_LOOP, 1) == 1)
                ui_message("PATTERNS FULL");
        } else if (song.playing && lp.running && lists.song == SONG_OFF && !lp.armed[k]) {
            uint32_t a, b;
            lists_chain(k, lists.cur[k], &a, &b);
            if (a != b) lists_stage(k, lists_next(k, lists.cur[k]), LAUNCH_LOOP, 1);
        }
    }
    if (lp.stop_req && song.playing) {
        int all = 1;
        for (k = 0; k < NTRK; k++) {
            uint32_t f, l;
            all &= lp.ended[k] || !lists_span(k, &f, &l);
        }
        if (all) {
            lp.stop_req = 0;
            transport_req = 2u;                      /* STOP: back on the first entries after it (lists_after_stop) */
        }
    }
}
static void lists_after_stop(void)                  /* main loop, stopped: the waiting copies written; ONCE back on top */
{
    uint32_t k, f, l;
    if (lists_keep_all() == 1) ui_message("PATTERNS FULL");
    if (lists.song == SONG_ONCE)
        for (k = 0; k < NTRK; k++)
            if (lists_span(k, &f, &l)) lists_go(k, f);
}

/* the 1.2 song chain's names the rest of the firmware still calls */
static int chain_owns(uint32_t id) { (void)id; return 0; }
static const step_t *seq_steps(const track_t *t) { return t->step; }

#ifndef PROJ_HOST                                   /* (a host test with project.c's formats only: none of it) */
/* ---- projects (project.c) ---- */
static uint32_t lists_sig(uint32_t h)                /* autosave_sig: what an autosave holds of the lists */
{
    h = as_mix(h, &lists, sizeof lists);
    h = as_mix(h, fol, sizeof fol);
    return as_mix(h, trk_pat, sizeof trk_pat);
}
/* a project loaded (project_restore_runtime, after its sounds and its own steps): its lists, and each track the pattern
 * of its entry from the pool. A pattern the pool has no more (a flash of before) stays as the project saved it, and
 * goes back to the pool with the track's next keep */
static void lists_loaded(const project_t *p)
{
    uint32_t k, i;
    if (p->has_lists && proj_lists_valid(&p->lists)) lists = p->lists;
    else lists_defaults();
    for (k = 0; k < NTRK; k++)                          /* the chord follow (follow.c) */
        fol[k] = p->has_lists && fol_valid(&p->fol[k], k) ? p->fol[k] : (fol_t){0, 0, 0, 0};
    fol_clear();
    for (i = 0; i < LP_OUT; i++) lp.out_id[i] = LP_NONE;
    for (k = 0; k < NTRK; k++) {
        uint32_t id = ent_id(k, lists.cur[k]);
        lp.armed[k] = 0; lp.out_slot[k] = LP_NONE;
        trk_pat[k] = PL_N;
        if (!p->has_lists || id >= PL_N) continue;
        if (pool_used(id) && !pt_load(&lp_work, id, &trk[k]))
            pt_to_track(&lp_work, k);
        trk_pat[k] = (uint8_t)id;
    }
}

/* track k of a project as it was saved -> p */
static void pt_of_proj(pt_t *p, const project_t *q, uint32_t k)
{
    uint32_t i, n = 0;
    memset(p, 0, sizeof *p);
    memcpy(p->step, q->t[k].step, sizeof p->step);
    for (i = 0; i < 5u; i++) p->tim[i] = q->t[k].p[PT_TIME[i]];
    for (i = 0; i < q->motion.count && i < MOTION_DISK && n < PT_EV; i++)
        if ((q->motion.event[i].place >> 6) == k) {
            p->ev[n] = q->motion.event[i];
            p->ev[n++].place &= 63u;
        }
    p->nev = (uint8_t)n;
    p->on = (uint8_t)(((q->motion.on >> k) & 1u) && n);
}
/* p's pattern in the pool: the one with the same bytes, else a new one. PL_N: nothing to keep (empty) or no room */
static uint8_t lists_rec_a[PL_REC] __attribute__((section(".pool"))), lists_rec_b[PL_REC] __attribute__((section(".pool")));
static uint32_t lists_find_or_add(const pt_t *p)
{
    uint32_t id;
    if (!pt_used(p)) return PL_N;
    pt_encode(p, lists_rec_a);
    for (id = 0; id < PL_N; id++)
        if (pool_used(id) && !pool_get(id, lists_rec_b) && !memcmp(lists_rec_a, lists_rec_b, PL_REC)) return id;
    if ((id = pool_free_id(0)) >= PL_N || pool_put(id, lists_rec_a)) return PL_N;
    return id;
}
/* the patterns the projects of before became: each slot's tracks (PL_N: none) */
static uint8_t lists_conv[4][NTRK];
/* a project of before 1.8 -> its lists (self: its slot, its patterns lists_conv's; 4: the autosave, found or added). No
 * SONG chain: each track's pattern on its entry A. A chain: its sections the entries (a slot's pattern of the track, a
 * silent lane a rest; REPS its repeats), each track on the entry its own pattern is (after the sections if none is) */
static void lists_of_old(project_t *q, uint32_t self)
{
    uint32_t k, i, own[NTRK];
    lists_t *l = &q->lists;
    memset(l, 0, sizeof *l);
    l->song = SONG_OFF;
    l->launch = LAUNCH_LOOP;
    for (k = 0; k < NTRK; k++) {
        if (self < 4u) own[k] = lists_conv[self][k];
        else { pt_of_proj(&lp_work, q, k); own[k] = lists_find_or_add(&lp_work); }
    }
    if (!chain_valid(&q->chain) || !q->chain.count) {
        for (k = 0; k < NTRK; k++)
            if (own[k] < PL_N) l->pat[k][0] = (uint8_t)(own[k] + 1u);
    } else {
        uint32_t n = q->chain.count < NENT ? q->chain.count : NENT;
        for (i = 0; i < n; i++)
            for (k = 0; k < NTRK; k++) {
                uint32_t s = q->chain.row[i].slot[k], id = s < 4u ? lists_conv[s][k] : PL_N;
                l->pat[k][i] = (uint8_t)(id < PL_N ? id + 1u : ENT_REST);
                l->reps[k][i] = (uint8_t)(q->chain.row[i].repeat ? q->chain.row[i].repeat - 1u : 0u);
            }
        for (k = 0; k < NTRK; k++) {
            if (own[k] >= PL_N) continue;
            for (i = 0; i < n && l->pat[k][i] != own[k] + 1u; i++)
                ;
            if (i == n && n < NENT) l->pat[k][n] = (uint8_t)(own[k] + 1u);
            l->cur[k] = (uint8_t)(i < NENT ? i : 0u);
        }
    }
    chain_defaults(&q->chain);
    q->has_lists = 1;
    q->sum = proj_sum(q);
}
static void lists_convert_one(project_t *q) { lists_of_old(q, 4u); }
/* power-on: every stored project of before 1.8 to the pool and the lists, written back (firmware before still reads
 * them: proj_lists_put) */
static void lists_convert_boot(void)
{
    uint32_t s, k;
    memset(lists_conv, PL_N, sizeof lists_conv);
    for (s = 0; s < 4u; s++) {                      /* (the projects of before: A..D) */
        if (!proj_import(&proj_scratch, proj_get(s), sizeof(project_store_t)) || proj_scratch.has_lists) continue;
        for (k = 0; k < NTRK; k++) {
            pt_of_proj(&lp_work, &proj_scratch, k);
            lists_conv[s][k] = (uint8_t)lists_find_or_add(&lp_work);
        }
    }
    for (s = 0; s < 4u; s++) {
        if (!proj_import(&proj_scratch, proj_get(s), sizeof(project_store_t)) || proj_scratch.has_lists) continue;
        lists_of_old(&proj_scratch, s);
        proj_wire_gen++;
        if (!proj_pack(&proj_wire, &proj_scratch)) continue;
        proj_put(s, &proj_wire);
    }
}

#endif

/* ---- SONG's edits (ui_lists.c: KNOB 2 picks, OCT+ does it) ---- */
static uint32_t lists_staged(uint32_t k) { return k < NTRK && lp.armed[k] ? lp.to[k] : NENT; }

/* pattern id named by an entry of the lists now, of a stored project, or waiting: 1. Main loop, stopped (proj_scratch) */
static int lists_named(uint32_t id)
{
    uint32_t k, e, s;
    for (k = 0; k < NTRK; k++)
        for (e = 0; e < NENT; e++)
            if (ent_id(k, e) == id) return 1;
    for (s = 0; s < LP_OUT; s++)
        if (lp.out_id[s] == id) return 1;
#ifndef PROJ_HOST
    for (s = 0; s < PJ_N; s++) {
        if (!project_used(s) || !proj_import(&proj_scratch, proj_get(s), sizeof(project_store_t)) || !proj_scratch.has_lists)
            continue;
        for (k = 0; k < NTRK; k++)
            for (e = 0; e < NENT; e++)
                if (proj_scratch.lists.pat[k][e] == id + 1u) return 1;
    }
#endif
    return 0;
}
/* entry e of track k now names pat (lists.pat's value): the track on it goes to it (stopped at once, its pattern kept
 * first; playing at the launch point) */
static int lists_put(uint32_t k, uint32_t e, uint32_t pat)
{
    if (lists.cur[k] != e) { lists.pat[k][e] = (uint8_t)pat; return 0; }
    if (!song.playing) {
        int rc = lists_keep(k);
        if (rc) return rc;
        lists.pat[k][e] = (uint8_t)pat;
        trk_pat[k] = PL_N;                           /* (already kept: lists_go loads the entry, nothing to keep) */
        {
            uint32_t id = ent_id(k, e);
            if (id < PL_N) lists_read(&lp_work, id, &trk[k]);
            else pt_clear(&lp_work, &trk[k]);
            seq_release(&trk[k]);
            pt_to_track(&lp_work, k);
            trk_pat[k] = (uint8_t)id;
        }
        return 0;
    }
    lists.pat[k][e] = (uint8_t)pat;
    lists_unstage(k);
    return lists_stage(k, e, lists.launch, 0);
}
/* SONG's OCT+ with a pick on entry e of track k. 0 done, 1 PATTERNS FULL, 2 STOP TO EDIT, 3 nothing to do */
static int lists_edit(uint32_t k, uint32_t e, int32_t pick)
{
    uint32_t id;
    if (k >= NTRK || e >= NENT) return 3;
    if (pick == PICK_REST) return lists_put(k, e, ENT_REST);
    if (pick >= 1 && pick <= (int32_t)PL_N) return pool_used((uint32_t)pick - 1u) ? lists_put(k, e, (uint32_t)pick) : 3;
    if (song.playing) return 2;                      /* (NEW, COPY, CLEAR write the pool: stopped) */
    if (pick == PICK_NEW || pick == PICK_COPY) {
        if (pick == PICK_COPY) {
            uint32_t from = ent_id(k, e);
            if (from >= PL_N) return 3;
            if (lists.cur[k] == e && lists_keep(k)) return 1;
            lists_read(&lp_work, from, &trk[k]);
        } else
            pt_clear(&lp_work, &trk[k]);
        if ((id = pool_free_id(0)) >= PL_N) return 1;
        if (pt_save(&lp_work, id)) return 1;
        if (lists.reps[k][e] > REPS_CHAIN) lists.reps[k][e] = 0;
        return lists_put(k, e, id + 1u);
    }
    if (pick == PICK_CLEAR) {
        uint32_t was = ent_id(k, e);
        if (ent_empty(k, e)) return 3;
        if (lists.cur[k] == e) {                     /* the track on it: its steps go with it (not kept) */
            pt_clear(&lp_work, &trk[k]);
            seq_release(&trk[k]);
            pt_to_track(&lp_work, k);
            trk_pat[k] = PL_N;
        }
        lists.pat[k][e] = 0;
        lists.reps[k][e] = 0;
        if (was < PL_N && !lists_named(was)) pool_put(was, 0);   /* (nothing else names it: its number free again) */
        return 0;
    }
    return 3;
}
/* KNOB 2: the pick after `pick` in dir: REST, the patterns kept (01 .. 64), NEW, COPY (an entry naming one), CLEAR (an
 * entry not empty); PICK_NONE starts from what the entry names */
static uint32_t lists_pick_order(uint32_t k, uint32_t e, int32_t pick)   /* pick's place in the order, 0xFFFF: none */
{
    (void)k; (void)e;
    if (pick == PICK_REST) return 0;
    if (pick >= 1 && pick <= (int32_t)PL_N) return (uint32_t)pick;
    if (pick == PICK_NEW) return PL_N + 1u;
    if (pick == PICK_COPY) return PL_N + 2u;
    if (pick == PICK_CLEAR) return PL_N + 3u;
    return 0xFFFFu;
}
static int lists_pick_ok(uint32_t k, uint32_t e, uint32_t o)   /* order o offered on this entry */
{
    if (o == 0u || o == PL_N + 1u) return 1;
    if (o <= PL_N) return pool_used(o - 1u);
    if (o == PL_N + 2u) return ent_id(k, e) < PL_N;
    return o == PL_N + 3u && !ent_empty(k, e);
}
static int32_t lists_pick_of(uint32_t o)
{
    return o == 0u ? PICK_REST : o <= PL_N ? (int32_t)o : o == PL_N + 1u ? PICK_NEW : o == PL_N + 2u ? PICK_COPY : PICK_CLEAR;
}
static uint32_t lists_pick_step(uint32_t k, uint32_t e, int32_t pick, int32_t dir)
{
    uint32_t o, n;
    if (pick == PICK_NONE) {
        uint32_t p = lists.pat[k % NTRK][e % NENT];
        o = p == ENT_REST ? 0u : p >= 1u && p <= PL_N ? p : PL_N + 1u;   /* (an empty entry: from NEW) */
        if (lists_pick_ok(k, e, o)) return (uint32_t)lists_pick_of(o);
    } else
        o = lists_pick_order(k, e, pick);
    for (n = 0; n < PL_N + 4u; n++) {
        o = dir > 0 ? (o + 1u) % (PL_N + 4u) : (o + PL_N + 3u) % (PL_N + 4u);
        if (lists_pick_ok(k, e, o)) return (uint32_t)lists_pick_of(o);
    }
    return (uint32_t)PICK_NONE;
}
