/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: a small LZ77 codec for the flash stores (crs.c: the pattern pool, the projects). Byte tokens:
 *   0x00..0x7F  c + 1 literal bytes follow (1..128)
 *   0x80..0xBF  a match of (c & 0x3F) + 3 bytes (3..66), 1 offset byte: distance o + 1 (1..256)
 *   0xC0..0xFF  a match of (c & 0x3F) + 3 bytes, 2 offset bytes (little end): distance o + 1 (1..4096)
 * A pattern's empty steps and the projects' zero runs shrink to a few bytes; nothing grows by more than a byte in
 * 128 (lz_bound). The compressor searches greedily, the longest match back to LZ_WIN: no table in RAM, a few ms for
 * a 4 KiB record (it runs only while stopped, at a save). The decoder checks every bound: a corrupt record fails. */
#define LZ_WIN 4096u
#define LZ_MAXM 66u
#define LZ_MINM 3u

static uint32_t lz_bound(uint32_t n) { return n + (n + 127u) / 128u + 1u; }

/* src[0..n) -> dst (room cap). The length, or 0 when it does not fit */
static uint32_t lz_pack(const uint8_t *src, uint32_t n, uint8_t *dst, uint32_t cap)
{
    uint32_t i = 0, o = 0, lit = 0, lit_at = 0;
    while (i < n) {
        uint32_t best = 0, dist = 0, j, lim = i > LZ_WIN ? i - LZ_WIN : 0u, max = n - i < LZ_MAXM ? n - i : LZ_MAXM;
        if (max >= LZ_MINM)
            for (j = i; j-- > lim;) {                   /* nearest first: the shortest offset wins a tie */
                uint32_t m = 0;
                if (src[j] != src[i] || src[j + best] != src[i + best]) continue;
                while (m < max && src[j + m] == src[i + m]) m++;
                if (m > best) { best = m; dist = i - j; if (m == max) break; }
            }
        if (best >= LZ_MINM && !(best == LZ_MINM && dist > 256u)) {
            if (lit) { dst[lit_at] = (uint8_t)(lit - 1u); lit = 0; }
            if (o + 3u > cap) return 0;
            if (dist <= 256u) { dst[o++] = (uint8_t)(0x80u | (best - LZ_MINM)); dst[o++] = (uint8_t)(dist - 1u); }
            else {
                dst[o++] = (uint8_t)(0xC0u | (best - LZ_MINM));
                dst[o++] = (uint8_t)((dist - 1u) & 0xFFu); dst[o++] = (uint8_t)((dist - 1u) >> 8);
            }
            i += best;
        } else {
            if (!lit) { if (o + 2u > cap) return 0; lit_at = o++; }
            else if (o + 1u > cap) return 0;
            dst[o++] = src[i++];
            if (++lit == 128u) { dst[lit_at] = 127u; lit = 0; }
        }
    }
    if (lit) dst[lit_at] = (uint8_t)(lit - 1u);
    return o;
}

/* src[0..n) -> dst, exactly want bytes. 0, or < 0 (corrupt) */
static int lz_unpack(const uint8_t *src, uint32_t n, uint8_t *dst, uint32_t want)
{
    uint32_t i = 0, o = 0;
    while (i < n) {
        uint32_t c = src[i++];
        if (c < 0x80u) {
            uint32_t k = c + 1u;
            if (i + k > n || o + k > want) return -1;
            while (k--) dst[o++] = src[i++];
        } else {
            uint32_t len = (c & 0x3Fu) + LZ_MINM, dist;
            if (c < 0xC0u) { if (i + 1u > n) return -1; dist = (uint32_t)src[i++] + 1u; }
            else { if (i + 2u > n) return -1; dist = ((uint32_t)src[i] | (uint32_t)src[i + 1] << 8) + 1u; i += 2u; }
            if (dist > o || o + len > want) return -1;
            while (len--) { dst[o] = dst[o - dist]; o++; }
        }
    }
    return o == want ? 0 : -1;
}
