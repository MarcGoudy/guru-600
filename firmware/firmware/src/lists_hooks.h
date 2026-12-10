/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: what the sequencer, the UI and the editor (included before them) need of lists.c (included after the
 * pool and the patterns) */
#define PL_N 126u                                   /* the pool's patterns (pool.c; 1..126 and ENT_REST in 7 bits: the lists' store) */
#define NENT 16u
#define PJ_N 8u                                     /* the projects, A..H (project.c: their store) */
#define ENT_REST 127u                               /* an entry's pat: a rest (no pattern; 65 in the lists of 1.8's first builds) */
#define REPS_CHAIN 16u                              /* an entry's reps: on into the next entry */
#define LP_OUT 4u                                   /* patterns waiting to be written while playing */
#define LP_NONE 0xFFu
enum { SONG_OFF, SONG_ON, SONG_ONCE };
enum { LAUNCH_LOOP, LAUNCH_BAR, LAUNCH_BEAT, LAUNCH_NOW };   /* (the point a switch comes in at) */

typedef struct {
    uint8_t pat[NTRK][NENT];                        /* 0 empty, 1..126 pattern id + 1, ENT_REST */
    uint8_t reps[NTRK][NENT];                       /* 0..15: 1x..16x; REPS_CHAIN */
    uint8_t cur[NTRK];                              /* the entry each track is on */
    uint8_t song;                                   /* SONG_OFF / ON / ONCE */
    uint8_t launch;                                 /* LAUNCH_LOOP BAR BEAT NOW */
    uint8_t rsv[2];
} lists_t;
_Static_assert(sizeof(lists_t) == 2u * NTRK * NENT + NTRK + 4u, "lists layout (projects keep it)");
static lists_t lists;                               /* (lists.c; projects capture it) */
static uint8_t trk_pat[NTRK] = {PL_N, PL_N, PL_N, PL_N};   /* the pattern each track's steps are (lists.c), PL_N: none */
static int pool_used(uint32_t id);
static uint32_t pat_num(char *b, uint32_t n)       /* pattern n (1..126) -> "07", "126"; the length */
{
    uint32_t i = 0;
    if (n >= 100u) b[i++] = (char)('0' + n / 100u);
    b[i++] = (char)('0' + n / 10u % 10u); b[i++] = (char)('0' + n % 10u); b[i] = 0;
    return i;
}
static uint32_t lists_staged(uint32_t k);           /* the entry staged for track k (playing), NENT: none */
static int lists_launch(uint32_t k, uint32_t e);
static int lists_edit(uint32_t k, uint32_t e, int32_t pick);   /* SONG's OCT+: SET n, REST, NEW, COPY, CLEAR (LP_* picks) */
static uint32_t lists_pick_step(uint32_t k, uint32_t e, int32_t pick, int32_t dir);   /* KNOB 2's next pick */
enum { PICK_NONE = -1, PICK_REST = 0, PICK_NEW = 200, PICK_COPY, PICK_CLEAR };   /* 1..126: pattern 001..126 */
static void pool_boot(void);                        /* (pool.c: persist_boot) */
struct project;
static void lists_loaded(const struct project *p);   /* project_restore_runtime: the lists and the tracks' patterns */
static int lists_keep_all(void);                    /* before a save, the autosave and a backup: 0, 1 PATTERNS FULL */
static void lists_convert_boot(void);               /* persist_boot: the projects of before 1.8 to the pool and lists */
static void lists_convert_one(struct project *q);   /* .. the autosave of before 1.8 */
static uint32_t lists_sig(uint32_t h);              /* autosave_sig */
static void lists_tick(uint32_t n);
static uint32_t lists_carry(const struct track *t);
static void lists_start(void);
static void lists_stop(void);
static int lists_silent(const struct track *t);
static int lists_switching(const struct track *t);
static void lists_before_play(void);
static void lists_poll(void);
static int chain_owns(uint32_t id);
static const step_t *seq_steps(const struct track *t);
