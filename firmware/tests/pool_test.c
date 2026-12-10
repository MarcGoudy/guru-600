/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: host test of firmware/src/pool.c (the pattern pool, records of crs.c packed by lz.c) on a simulated NOR
 * flash: erase -> 0xFF, a program only clears bits; a power cut after any byte; the sectors it may touch. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define __attribute__(x)

static uint8_t nor[0x100000];
static long cut_after = -1;                        /* power cut: no byte programmed or sector erased after this many */
static uint32_t erases, bad_area;

static int in_pool(uint32_t off) { return (off >= 0xC8000u && off < 0xD9000u) || (off >= 0xDB000u && off < 0xDC000u); }
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off)
{
    if (!in_pool(off) || (off & 0xFFFu)) { bad_area++; return -8; }
    if (cut_after == 0) return -9;
    erases++;
    memset(nor + off, 0xFF, 4096);
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t i;
    if (!in_pool(off) || !in_pool(off + n - 1u)) { bad_area++; return -8; }
    for (i = 0; i < n; i++) {
        if (cut_after == 0) return -9;
        if (cut_after > 0) cut_after--;
        nor[off + i] &= s[i];
    }
    return 0;
}
#define ST_SECTOR 4096u
static uint32_t st_crc32_add(uint32_t c, const void *p, uint32_t n)
{
    const uint8_t *b = p;
    while (n--) {
        uint32_t k;
        c ^= *b++;
        for (k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return c;
}
static uint32_t st_crc32(const void *p, uint32_t n) { return ~st_crc32_add(0xFFFFFFFFu, p, n); }
#include "../firmware/src/lz.c"
#include "../firmware/src/crs.c"
#include "../firmware/src/pool.c"

static int bad;
static void check(const char *what, int ok) { printf("pool: %-86s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }

static uint32_t rnd_s = 1;
static uint32_t rnd(void) { rnd_s = rnd_s * 1103515245u + 12345u; return rnd_s >> 8; }
/* a pattern record as a song has: version 1, LEN, `steps` steps with a note, the rest empty; seeded by (id, salt) */
static void rec_song(uint8_t *r, uint32_t id, uint32_t steps, uint32_t salt)
{
    uint32_t i;
    memset(r, 0, PL_REC);
    r[0] = 1; r[2] = (uint8_t)(64u + 16u + (id + salt) % 49u); r[3] = (uint8_t)(salt & 0x7Fu);
    for (i = 0; i < steps && i < 64u; i++) {
        uint8_t *st = r + 8u + 9u * ((i * 4u + salt) % 64u);
        st[0] = (uint8_t)(36u + (id * 5u + i * 7u + salt) % 24u); st[4] = 1; st[5] = 6; st[7] = (uint8_t)(90u + i % 30u);
    }
}
/* the worst: every byte drawn (version 1 and a LEN kept) */
static void rec_noise(uint8_t *r, uint32_t seed)
{
    uint32_t i;
    rnd_s = seed * 2654435761u + 7u;
    for (i = 0; i < PL_REC; i++) r[i] = (uint8_t)rnd();
    r[0] = 1; r[2] = (uint8_t)(65u + seed % 64u);
}

static int lz_round(const uint8_t *src, uint32_t n)
{
    static uint8_t pk[8192], out[4096];
    uint32_t m = lz_pack(src, n, pk, sizeof pk);
    return m && m <= lz_bound(n) && !lz_unpack(pk, m, out, n) && !memcmp(out, src, n);
}

int main(void)
{
    static uint8_t r[PL_REC], g[PL_REC], keep[PL_N][PL_REC];
    uint32_t i, k, okc;
    {   /* the codec first */
        static uint8_t b[3840];
        int ok = 1;
        memset(b, 0, sizeof b); ok &= lz_round(b, sizeof b);
        for (i = 0; i < sizeof b; i++) b[i] = (uint8_t)rnd();
        ok &= lz_round(b, sizeof b);
        for (k = 1; k < 300; k += 7) { for (i = 0; i < k; i++) b[i] = (uint8_t)(rnd() % 3u); ok &= lz_round(b, k); }
        rec_song(r, 3, 16, 1); ok &= lz_round(r, PL_REC);
        memset(b, 0, sizeof b);
        check("lz: zeros, noise, short runs, a song pattern: back as they were, never past lz_bound", ok);
        b[0] = 0x05; b[1] = 1;
        check("lz: a corrupt stream refused (a match before the start)", lz_unpack((uint8_t[]){0x80, 0x00}, 2, g, 3) < 0);
    }
    memset(nor, 0xFF, sizeof nor);
    pool_boot();
    check("an erased pool: every pattern empty", pl.ok && !pool_used(0) && !pool_used(PL_N - 1u) && pool_free_id(0) == 0);
    check("an empty pattern reads as zeros", !pool_get(5, g) && g[0] == 0 && g[PL_REC - 1] == 0);
    rec_song(r, 5, 16, 1);
    check("a pattern written", !pool_put(5, r) && pool_used(5));
    check("... reads back the same bytes", !pool_get(5, g) && !memcmp(g, r, PL_REC));
    check("... the others still empty", !pool_used(4) && !pool_used(6));
    pool_boot();
    check("after a reboot: the pattern is there", pool_used(5) && !pool_get(5, g) && !memcmp(g, r, PL_REC));
    erases = 0;
    check("the same bytes again: no write (wear)", !pool_put(5, r) && erases == 0);
    {   /* a song's patterns: all 128 fit */
        uint32_t bytes = 0;
        okc = 1;
        for (i = 0; i < PL_N; i++) { rec_song(keep[i], i, 8u + i % 24u, 2); okc &= !pool_put(i, keep[i]); }
        for (i = 0; i < PL_N; i++) bytes += pl_ix.clen[i] + CRS_RH;
        printf("pool: 128 song patterns (8..31 notes each): %u bytes packed, %u a pattern\n", bytes, bytes / PL_N);
        check("128 song patterns fit", okc);
        for (k = 0; k < 3; k++)
            for (i = 0; i < PL_N; i += 3) { rec_song(keep[i], i, 8u + (i + k) % 40u, 9u + k); okc &= !pool_put(i, keep[i]); }
        check("... a third of them rewritten three times (longer, shorter): all kept", okc);
        pool_boot();
        okc = 1;
        for (i = 0; i < PL_N; i++) okc &= !pool_get(i, g) && !memcmp(g, keep[i], PL_REC);
        check("after a reboot: each pattern its latest bytes", okc);
    }
    check("never outside 0xC8000..0xD8FFF and 0xDB000 (the P600's two sectors untouched)", bad_area == 0);
    {   /* a power cut at every few bytes of a write (a rewrite in place, a move, an emptying): old or new, nothing else */
        uint8_t before[PL_REC], after[PL_REC];
        uint32_t cut, olds = 0, news = 0, wrong = 0, kind;
        for (kind = 0; kind < 3u; kind++)
            for (cut = 0; cut < 9000u; cut += kind == 1u ? 37u : 61u) {
                uint32_t id = 20u + kind;
                pool_get(id, before);
                if (kind == 2u) memset(after, 0, PL_REC);
                else rec_song(after, id, kind == 1u ? 64u : 1u + cut % 40u, 100u + cut);   /* (64: it grows, it moves) */
                if (kind == 1u) for (i = 0; i < PL_REC; i++) if (i > 8u) after[i] ^= (uint8_t)rnd();
                if (kind == 1u) after[0] = 1, after[2] = 80;
                cut_after = (long)cut;
                pool_put(id, after);
                cut_after = -1;
                pool_boot();
                pool_get(id, g);
                if (!memcmp(g, before, PL_REC)) olds++;
                else if (!memcmp(g, after, PL_REC)) news++;
                else wrong++;
                memcpy(keep[id], g, PL_REC);
                for (i = 0; i < PL_N; i++)          /* and nothing else moved */
                    if (i != id && (pool_get(i, g) || memcmp(g, keep[i], PL_REC))) wrong++;
            }
        printf("pool: power cuts: %u kept the old pattern, %u the new, %u anything else\n", olds, news, wrong);
        check("a power cut anywhere in a write, a move or an emptying: old or new, the others untouched",
              wrong == 0 && olds && news);
    }
    check("a pattern emptied", !pool_put(9, 0) && !pool_used(9) && pool_free_id(0) == 9);
    pool_boot();
    check("... and still empty after a reboot (its tombstone)", !pool_used(9));
    memcpy(keep[9], (uint8_t[PL_REC]){0}, PL_REC);
    check("never outside the pool's sectors", bad_area == 0);
    {   /* the floor: patterns that do not shrink at all (every byte drawn), 64 always fit */
        uint32_t n = 0;
        memset(nor, 0xFF, sizeof nor);
        pool_boot();
        for (i = 0; i < PL_N; i++) { rec_noise(r, i); if (pool_put(i, r)) break; n++; }
        printf("pool: patterns of noise (nothing shrinks): %u fit\n", n);
        check("the floor: 64 patterns of noise fit (the pool of before), the next refused cleanly", n >= 64u);
        pool_boot();
        okc = 1;
        for (i = 0; i < n; i++) { rec_noise(r, i); okc &= !pool_get(i, g) && !memcmp(g, r, PL_REC); }
        check("... all read back after a reboot", okc);
        okc = 1;                                    /* full: a rewrite of one of them still works (its own room) */
        rec_noise(r, 1000); okc &= !pool_put(3, r);
        pool_boot(); okc &= !pool_get(3, g) && !memcmp(g, r, PL_REC);
        check("... full, one of them rewritten in its own room", okc);
    }
    {   /* the pool of before (GPL1): its patterns move here at the first boot, a power cut anywhere included */
        static uint8_t chunk[4u * PL_REC];
        uint32_t cut, wrong = 0, done = 0;
        for (cut = 0; cut < 60000u; cut = cut < 2000u ? cut + 97u : cut + 1531u) {
            uint32_t c, s = 0;
            memset(nor, 0xFF, sizeof nor);
            for (c = 0; c < 16u; c++) {             /* 16 chunks, sectors 1..16 (0 and 17 free), an older copy of chunk 3 */
                pl1_hdr_t h;
                for (i = 0; i < 4u; i++) {
                    if ((c * 4u + i) % 5u == 4u) memset(chunk + i * PL_REC, 0, PL_REC);
                    else rec_song(chunk + i * PL_REC, c * 4u + i, 4u + i, 77u);
                }
                s = c + 1u;
                memcpy(nor + pl_sector(s) + 256u, chunk, sizeof chunk);
                h.magic = PL1_MAGIC; h.chunk = c; h.seq = 10u + c; h.len = PL1_LEN; h.crc = st_crc32(chunk, sizeof chunk);
                h.rsv[0] = h.rsv[1] = 0xFFFFFFFFu; h.hcrc = st_crc32(&h, sizeof h - 4u);
                memcpy(nor + pl_sector(s), &h, sizeof h);
            }
            cut_after = (long)cut;
            pool_boot();
            cut_after = -1;
            pool_boot();                            /* (the next power-on finishes) */
            for (i = 0; i < 64u; i++) {
                if (i % 5u == 4u) { wrong += pool_used(i); continue; }
                rec_song(r, i, 4u + i % 4u, 77u);
                if (pool_get(i, g) || memcmp(g, r, PL_REC)) wrong++;
            }
            for (k = 0; k < PL_NSECT; k++) { pl1_hdr_t h; if (!pl1_head(k, &h)) wrong++; }
            done++;
        }
        printf("pool: the pool of before moved here, %u power cuts tried: %u wrong\n", done, wrong);
        check("the pool of before (GPL1): every pattern here after a boot, a cut anywhere in it; GPL1 gone", wrong == 0);
    }
    check("never outside the pool's sectors", bad_area == 0);
    printf(bad ? "POOL TEST FAILED\n" : "pool: all checks ok\n");
    return bad != 0;
}
