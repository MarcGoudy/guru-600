/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: a pattern, what one track plays: its 64 steps, its timing (LEN DIV SWING GATE QUANTIZE: the track's
 * P_SLEN .. P_SGATE and P_SQNT) and its automation and locks (up to PT_EV records, the track's share of the motion
 * store: motion.c caps a track there). pt_t is a pattern decoded (main loop work, the launch staging); the pool keeps
 * them as PL_REC-byte records (pool.c):
 *   0          version (PT_VER; 0: empty)
 *   1          the parameter count its motion's ids are of (P_COUNT when written; project.c proj_motion_ids maps older);
 *              1.9: 1.8's 116 (the engine values' ids 8 lower) unless a record locks a lane tune (P_LT0..P_LT7): then 124
 *   2..6       LEN DIV SWING GATE QUANTIZE, each + 64
 *   7          its motion records (0..PT_EV), bit 7: the automation plays (motion.on)
 *   8..583     the 64 steps, 9 bytes each, as FUN10 projects pack them (project.c proj_pack: the notes, bit 7 of note j
 *              bit j of the NUDGE; n | time << 3 | flags << 5; velocity | RATCH bit 0 << 7; hits; accents; chance |
 *              RATCH bit 1 << 7), bit 7 of the meta byte 0 (INSERT 2's bits are the project's, not the pattern's)
 *   584..772   the motion, PT_EV x (step, id (bit 7: a lock), value + 64)
 *   773..775   0 */
#define PT_VER 1u
#define PT_EV 63u                                   /* a pattern's records (core.h MOTION_TRK) */
#define PT_STEPS 8u
#define PT_MOT (PT_STEPS + NSTEP * 9u)
_Static_assert(PT_MOT + PT_EV * 3u <= PL_REC, "pattern record layout");
static const uint8_t PT_TIME[5] = {P_SLEN, P_SDIV, P_SSWING, P_SGATE, P_SQNT};

typedef struct {
    step_t step[NSTEP];
    int16_t tim[5];                                 /* PT_TIME's values */
    uint8_t nev, on;                                /* records, automation on */
    motion_event_t ev[PT_EV];                       /* place = the step (0..63), param, value */
} pt_t;

static void pt_clear(pt_t *p, const track_t *t)     /* an empty pattern with t's timing */
{
    uint32_t i;
    memset(p, 0, sizeof *p);
    for (i = 0; i < 5u; i++) p->tim[i] = t->p[PT_TIME[i]];
}

static int pt_used(const pt_t *p)                   /* any note, hit or record */
{
    uint32_t i;
    if (p->nev) return 1;
    for (i = 0; i < NSTEP; i++)
        if (p->step[i].n || p->step[i].hit) return 1;
    return 0;
}

/* track k as it is now (steps, timing, its records) -> p */
static void pt_of_track(pt_t *p, uint32_t k)
{
    const track_t *t = &trk[k];
    uint32_t i, n = 0;
    memcpy(p->step, t->step, sizeof p->step);
    for (i = 0; i < 5u; i++) p->tim[i] = motion_base_value(t, PT_TIME[i]);
    for (i = 0; i < motion.count && n < PT_EV; i++)
        if ((motion.event[i].place >> 6) == k) {
            p->ev[n] = motion.event[i];
            p->ev[n++].place &= 63u;
        }
    p->nev = (uint8_t)n;
    p->on = (uint8_t)((motion.on >> k) & 1u);
}

static void pt_encode(const pt_t *p, uint8_t *r)
{
    uint32_t i, j, pos = PT_STEPS;
    uint32_t lt = 0;                                /* (1.9: a record a 1.8 reads too, unless it locks a lane tune) */
    for (i = 0; i < p->nev && i < PT_EV; i++)
        lt |= MOTION_ID(&p->ev[i]) >= P_LT0 && MOTION_ID(&p->ev[i]) <= P_LT7;
    memset(r, 0, PL_REC);
    r[0] = PT_VER;
    r[1] = (uint8_t)(lt ? P_COUNT : P_COUNT - 8u);  /* (116, 1.8's count: the engine values 8 ids lower, below) */
    for (i = 0; i < 5u; i++) r[2 + i] = (uint8_t)(p->tim[i] + 64);
    r[7] = (uint8_t)(p->nev | (p->on ? 0x80u : 0u));
    for (i = 0; i < NSTEP; i++) {
        const step_t *s = &p->step[i];
        uint32_t rt = step_ratchet(s) - 1u, nd = (uint32_t)step_nudge(s) & 15u;
        for (j = 0; j < 4u; j++) r[pos++] = (uint8_t)((s->note[j] & 127u) | (nd >> j & 1u) << 7);
        r[pos++] = (uint8_t)((s->n & 7u) | (s->time & 3u) << 3 | (s->flags & 3u) << 5);
        r[pos++] = (uint8_t)((s->vel & 127u) | (rt & 1u) << 7);
        r[pos++] = s->hit;
        r[pos++] = s->acc & s->hit;
        r[pos++] = (uint8_t)((s->probability & 127u) | (rt >> 1) << 7);
    }
    for (i = 0; i < p->nev && i < PT_EV; i++) {
        r[PT_MOT + i * 3u] = p->ev[i].place & 63u;
        r[PT_MOT + i * 3u + 1u] = (uint8_t)(!lt && MOTION_ID(&p->ev[i]) >= P_E0 ? p->ev[i].param - 8u : p->ev[i].param);
        r[PT_MOT + i * 3u + 2u] = (uint8_t)(p->ev[i].value + 64);
    }
}

/* r -> p, every field inside its range (a record that does not check: 0, p untouched) */
static int pt_decode(pt_t *p, const uint8_t *r)
{
    pt_t q;
    uint32_t i, j, pos = PT_STEPS, np = r[1];
    if (r[0] != PT_VER || np < 8u || np > P_COUNT || (r[7] & 0x7Fu) > PT_EV)
        return 0;
    memset(&q, 0, sizeof q);
    for (i = 0; i < 5u; i++) {
        const param_desc_t *d = param_desc_of(0, PT_TIME[i]);
        q.tim[i] = (int16_t)param_fit(d, (int32_t)r[2 + i] - 64);
    }
    for (i = 0; i < NSTEP; i++) {
        step_t *s = &q.step[i];
        uint32_t nd = 0, meta, rt;
        for (j = 0; j < 4u; j++) { nd |= (uint32_t)(r[pos] >> 7) << j; s->note[j] = r[pos++] & 127u; }
        meta = r[pos++];
        s->n = meta & 7u; s->time = (meta >> 3) & 3u; s->flags = (meta >> 5) & 3u;
        s->vel = r[pos] & 127u; rt = r[pos++] >> 7;
        s->hit = r[pos++]; s->acc = r[pos++] & s->hit;
        s->probability = r[pos] & 127u; rt |= (uint32_t)(r[pos++] >> 7) << 1;
        if (s->n > 4u) s->n = 4;
        if (s->time > ST_REST) s->time = ST_REST;
        if (s->probability >= COND_FIRST + NCOND) s->probability = 0;
        step_set_ratchet(s, rt + 1u);
        step_set_nudge(s, (int32_t)(nd ^ 8u) - 8);
    }
    {
        motion_store_t m;                            /* (the ids of an older count mapped as projects map theirs) */
        uint32_t n = r[7] & 0x7Fu;
        memset(&m, 0, sizeof m);
        for (i = 0; i < n; i++) {
            m.event[i].place = r[PT_MOT + i * 3u] & 63u;
            m.event[i].param = r[PT_MOT + i * 3u + 1u];
            m.event[i].value = (int8_t)((int32_t)r[PT_MOT + i * 3u + 2u] - 64);
        }
        m.count = (uint8_t)n;
        if (np != P_COUNT && !proj_motion_ids_ev(m.event, m.count, np))
            return 0;
        for (i = j = 0; i < n; i++)
            if (MOTION_ID(&m.event[i]) < P_COUNT && motion_param(MOTION_ID(&m.event[i])))
                q.ev[j++] = m.event[i];
        q.nev = (uint8_t)j;
    }
    q.on = (uint8_t)((r[7] >> 7) && q.nev);
    *p = q;
    return 1;
}

/* p -> track k: its steps, timing and records (the other tracks' records stay). Main loop, the track not playing
 * (or the audio ISR's swap, which holds the motion guard) */
static void pt_to_track(const pt_t *p, uint32_t k)
{
    track_t *t = &trk[k];
    uint32_t i, n = 0, f = motion_guard();
    motion_restore(t);
    memcpy(t->step, p->step, sizeof t->step);
    for (i = 0; i < 5u; i++) t->p[PT_TIME[i]] = p->tim[i];
    for (i = 0; i < motion.count; i++)
        if ((motion.event[i].place >> 6) != k) motion.event[n++] = motion.event[i];
    for (i = 0; i < p->nev && n < MOTION_MAX; i++) {
        motion.event[n] = p->ev[i];
        motion.event[n++].place = (uint8_t)(k << 6 | (p->ev[i].place & 63u));
    }
    memset(motion.event + n, 0, (MOTION_MAX - n) * sizeof motion.event[0]);
    motion.count = (uint8_t)n;
    motion.on = (uint8_t)((motion.on & ~(1u << k)) | (p->on ? 1u << k : 0u));
    motion_rebase(t);
    motion_unguard(f);
}

/* pattern id of the pool -> p (an empty one: t's timing, no steps). 0 ok */
static int pt_load(pt_t *p, uint32_t id, const track_t *t)
{
    static uint8_t r[PL_REC] __attribute__((section(".pool")));
    if (!pool_used(id)) { pt_clear(p, t); return 0; }
    if (pool_get(id, r) || !pt_decode(p, r)) { pt_clear(p, t); return -1; }
    return 0;
}
/* p is what the pool's pattern id holds already: 1 (a waiting copy that changed nothing) */
static int pt_same(const pt_t *p, uint32_t id)
{
    static uint8_t r[PL_REC] __attribute__((section(".pool")));
    pt_encode(p, r);
    return pool_same(id, r);
}
/* p -> pattern id of the pool (an empty one too: its number stays taken while an entry names it). 0 ok */
static int pt_save(const pt_t *p, uint32_t id)
{
    static uint8_t r[PL_REC] __attribute__((section(".pool")));
    pt_encode(p, r);
    return pool_put(id, r);
}
