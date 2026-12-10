/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: the pattern pool's flash store. PL_N patterns (001..126 on the screen, ids 0..125), each PL_REC bytes,
 * opaque here (pattern.c packs and reads them), in PL_NSECT sectors of the data area: USR3's place (0xC8000..0xD8FFF,
 * 17 sectors) and 0xDB000, around the P600's imported programs (0xD9000 / 0xDA000, storage.c OBJ_P600).
 * Each pattern is a record of crs.c, packed (lz.c) to its own size: an empty step costs nothing, so the patterns of a
 * real song take one or two hundred bytes each and all 126 fit. The floor holds whatever they hold: a pattern that does
 * not shrink is kept as it is (784 bytes with its head), five to a sector, 17 sectors in use (one always free): 85,
 * so 64 always fit, as the pool of before (16 chunks of 4 in 18 sectors, "GPL1"), whose patterns move here at the
 * first boot of this firmware (pool_migrate). A pattern is read when a track takes it: nothing of it is kept in RAM.
 * Erases mute the audio (storage_hw.c st_erase): the main loop writes only while stopped. */
#ifndef PL_N
#define PL_N 126u                                   /* patterns (lists_hooks.h) */
#endif
#define PL_NSECT 18u
#define PL_REC 776u                                 /* a pattern: pattern.c PT_* (8 + 64 x 9 + 64 x 3) */
#define PL_TAG 0x314C4F50u                          /* "POL1": crs.c's tag of the pool */
#define PL_NONE 0xFFu
_Static_assert(PL_REC + CRS_RH <= CRS_PMAX / 5u && PL_NSECT - CRS_SPARE >= 64u / 5u + 1u, "pool: 64 patterns always fit");

static uint32_t pl_sector(uint32_t s)               /* flash offset of pool sector s (0..PL_NSECT - 1) */
{
    return s < 17u ? 0xC8000u + s * ST_SECTOR : 0xDB000u;
}
static struct {
    uint8_t sect[PL_N], flag[PL_N];
    uint16_t off[PL_N], clen[PL_N], fill[PL_NSECT];
    uint32_t gen[PL_N], sseq[PL_NSECT];
} pl_ix __attribute__((section(".pool")));
static crs_t pl_crs __attribute__((section(".pool")));
static struct {
    uint32_t gen;                                   /* + 1 at any change (pages redraw) */
    uint8_t ok;                                     /* pool_boot ran (flash present) */
} pl __attribute__((section(".pool")));
static uint8_t pl_rec[PL_REC] __attribute__((aligned(4), section(".pool")));   /* a pattern read (pool_same) */

/* ---- the pool of before (GPL1): 16 chunks of 4 patterns, a chunk per sector, read once to move them here */
#define PL1_MAGIC 0x314C5047u                       /* "GPL1" */
#define PL1_CHUNKS 16u
#define PL1_LEN (4u * PL_REC)
typedef struct { uint32_t magic, chunk, seq, len, crc, rsv[2], hcrc; } pl1_hdr_t;
static int pl1_head(uint32_t s, pl1_hdr_t *h)
{
    return st_read(pl_sector(s), h, sizeof *h) || h->magic != PL1_MAGIC || h->chunk >= PL1_CHUNKS || h->len != PL1_LEN ||
           h->hcrc != st_crc32(h, sizeof *h - 4u) ? -1 : 0;
}
/* the GPL1 chunks still there -> their patterns put here (an id already here: kept, a cut migrated it already),
 * then every GPL1 sector erased. Their sectors are not taken (crs_t.busy) until their chunk has moved */
static void pool_migrate(void)
{
    uint32_t s, c, i, seq[PL1_CHUNKS], all = 0;
    uint8_t at[PL1_CHUNKS];
    pl1_hdr_t h;
    for (c = 0; c < PL1_CHUNKS; c++) at[c] = PL_NONE, seq[c] = 0;
    for (s = 0; s < PL_NSECT; s++) {
        if (pl1_head(s, &h)) continue;
        all |= 1u << s;
        if (at[h.chunk] != PL_NONE && (int32_t)(h.seq - seq[h.chunk]) <= 0) continue;
        at[h.chunk] = (uint8_t)s, seq[h.chunk] = h.seq;
    }
    if (!all) return;
    for (c = 0; c < PL1_CHUNKS; c++) if (at[c] != PL_NONE) pl_crs.busy |= 1u << at[c];
    for (c = 0; c < PL1_CHUNKS; c++) {
        if (at[c] == PL_NONE) continue;
        if (!pl1_head(at[c], &h) && !st_read(pl_sector(at[c]) + 256u, crs_buf, PL1_LEN) &&
            st_crc32(crs_buf, PL1_LEN) == h.crc) {
            uint32_t ok = 1;
            for (i = 0; i < 4u; i++) {
                uint8_t *r = crs_buf + i * PL_REC;
                uint32_t id = c * 4u + i, k;
                if (!r[0] || crs_used(&pl_crs, id)) continue;
                for (k = 0; k < PL_REC; k++) pl_rec[k] = r[k];   /* (crs_put reuses crs_buf) */
                if (crs_put(&pl_crs, id, pl_rec)) ok = 0;
                if (i < 3u && st_read(pl_sector(at[c]) + 256u, crs_buf, PL1_LEN)) ok = 0;   /* (the chunk again) */
            }
            if (!ok) continue;                      /* (kept for the next boot) */
        }
        pl_crs.busy &= ~(1u << at[c]);
        st_erase(pl_sector(at[c]));
        all &= ~(1u << at[c]);
    }
    for (s = 0; s < PL_NSECT; s++)                  /* the older GPL1 copies too */
        if ((all >> s & 1u) && !(pl_crs.busy >> s & 1u) && !pl1_head(s, &h)) st_erase(pl_sector(s));
}

static void pool_boot(void)
{
    pl_crs.tag = PL_TAG; pl_crs.sector = pl_sector; pl_crs.nsect = PL_NSECT; pl_crs.nid = PL_N; pl_crs.raw = PL_REC;
    pl_crs.sect = pl_ix.sect; pl_crs.off = pl_ix.off; pl_crs.clen = pl_ix.clen; pl_crs.flag = pl_ix.flag;
    pl_crs.gen = pl_ix.gen; pl_crs.fill = pl_ix.fill; pl_crs.sseq = pl_ix.sseq; pl_crs.busy = 0;
    crs_boot(&pl_crs);
    pool_migrate();
    pl.ok = 1;
    pl.gen++;
}

static int pool_used(uint32_t id) { return id < PL_N && pl.ok && crs_used(&pl_crs, id); }

/* pattern id -> rec (PL_REC bytes; an empty one all 0). 0, or < 0 */
static int pool_get(uint32_t id, uint8_t *rec)
{
    if (id >= PL_N || !pl.ok) return -1;
    return crs_get(&pl_crs, id, rec) < 0 ? -1 : 0;
}

/* pattern id <- rec (PL_REC bytes; NULL or an empty record: the pattern emptied). 0, or < 0 (nothing changed;
 * CRS_FULL: no room) */
static int pool_put(uint32_t id, const uint8_t *rec)
{
    int rc;
    if (id >= PL_N || !pl.ok) return -1;
    rc = crs_put(&pl_crs, id, rec && rec[0] ? rec : 0);
    if (!rc) pl.gen++;
    return rc;
}

/* the pool's pattern id holds these bytes already (an unwritten one: all 0): 1 */
static int pool_same(uint32_t id, const uint8_t *rec)
{
    if (id >= PL_N || !pl.ok || pool_get(id, pl_rec)) return 0;
    return !memcmp(pl_rec, rec, PL_REC);
}

/* the first empty pattern from `from` (wrapping), PL_N: none */
static uint32_t pool_free_id(uint32_t from)
{
    uint32_t k;
    for (k = 0; k < PL_N; k++)
        if (!pool_used((from + k) % PL_N)) return (from + k) % PL_N;
    return PL_N;
}
