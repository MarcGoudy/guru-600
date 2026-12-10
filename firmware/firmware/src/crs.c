/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: a store of records over a set of flash sectors, each record compressed (lz.c) to its own size, for
 * the pattern pool (pool.c) and the projects (project.c). The records of a store are ids 0 .. nid - 1, each RAW bytes
 * once unpacked; any sector holds as many as fit.
 *
 * A sector: its 32-byte commit record at 0 (crs_hdr_t: the store's tag, a sequence, the payload's length and CRC),
 * the payload from CRS_POFF: records one after the other, each an 8-byte head (id, flags, packed length, generation)
 * then its bytes. A write never changes a sector in place: the sector's new contents go to an erased sector, the
 * payload first, the commit record last, read back; then the old sector is erased. A change of a record:
 *   - its new copy (a higher generation) into the sector that holds it, rewritten as said; when it no longer fits
 *     there, into another sector with room (rewritten too), then its old sector rewritten without it;
 *   - a record emptied: its sector rewritten without it, with a tombstone (its id, a higher generation, no bytes)
 *     so the copy in the sector before can never come back.
 * A cut anywhere leaves either the old or the new copy in charge. At boot (crs_boot) every sector's records are
 * read: for each id the highest generation wins (a tie: the newer sector); a sector none of whose records won is
 * stale and erased there (a cut between a commit and an erase), which also lets a later rewrite drop tombstones.
 * One sector is always kept free for the next rewrite (CRS_SPARE); a record that finds no room: CRS_FULL.
 * A record that does not shrink is kept as it is (flag 0): the guarantees hold uncompressed (pool.c, project.c). */
#define CRS_MAGIC 0x32535243u                       /* "CRS2" */
#define CRS_POFF 64u
#define CRS_PMAX (ST_SECTOR - CRS_POFF)             /* a sector's payload: 4032 */
#define CRS_RH 8u                                   /* a record's head */
#define CRS_LZ 1u                                   /* flags: packed (lz.c) */
#define CRS_TOMB 2u                                 /* .. a tombstone: the id emptied */
#define CRS_NONE 0xFFu
#define CRS_SPARE 1u
#define CRS_FULL (-100)                            /* (apart from the flash driver's own codes, -1 .. -9) */
#define CRS_MAXRAW 3840u                            /* the largest record (a project, ST_PAYLOAD_MAX) */

typedef struct { uint32_t magic, tag, seq, plen, pcrc, rsv[2], hcrc; } crs_hdr_t;
_Static_assert(sizeof(crs_hdr_t) == 32u, "crs commit record");

typedef struct {
    uint32_t tag;                                   /* the store's own (a sector of another store is never read) */
    uint32_t (*sector)(uint32_t s);                 /* flash offset of the store's sector s */
    uint8_t nsect, nid;
    uint16_t raw;                                   /* each record's bytes, unpacked */
    uint8_t *sect;                                  /* [nid] the sector of each id's current copy, CRS_NONE: none */
    uint16_t *off;                                  /* [nid] .. its head's offset in the payload */
    uint16_t *clen;                                 /* [nid] .. its stored length */
    uint8_t *flag;                                  /* [nid] .. its flags */
    uint32_t *gen;                                  /* [nid] .. its generation (kept for an emptied id: the tombstone's) */
    uint16_t *fill;                                 /* [nsect] each sector's payload length now, 0: free */
    uint32_t *sseq;                                 /* [nsect] each sector's sequence */
    uint32_t top, gtop;                             /* the newest sector sequence, the newest generation */
    uint32_t busy;                                  /* sectors not to take (a migration's: data of before still there) */
    uint8_t next, ok;
} crs_t;

static uint8_t crs_buf[CRS_PMAX] __attribute__((aligned(4), section(".noinit")));    /* a sector's payload (.noinit: as crs_pk) */
static uint8_t crs_pk[CRS_MAXRAW + CRS_MAXRAW / 128u + 8u] __attribute__((aligned(4), section(".noinit")));   /* a packed record (.noinit: the room of the 4 projects 1.7 kept in RAM) */

static int crs_newer(uint32_t a, uint32_t b) { return (int32_t)(a - b) > 0; }
static uint32_t crs_rd16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t crs_rd32(const uint8_t *p) { return crs_rd16(p) | crs_rd16(p + 2) << 16; }

/* sector s's commit record, valid and of this store: 0 */
static int crs_head(const crs_t *c, uint32_t s, crs_hdr_t *h)
{
    if (st_read(c->sector(s), h, sizeof *h))
        return -1;
    if (h->magic != CRS_MAGIC || h->tag != c->tag || h->plen > CRS_PMAX || h->hcrc != st_crc32(h, sizeof *h - 4u))
        return -1;
    return 0;
}
/* sector s's payload -> crs_buf, CRC checked: 0 */
static int crs_body(const crs_t *c, uint32_t s, const crs_hdr_t *h)
{
    if (h->plen && st_read(c->sector(s) + CRS_POFF, crs_buf, h->plen))
        return -1;
    return st_crc32(crs_buf, h->plen) == h->pcrc ? 0 : -1;
}
/* crs_buf[0..plen): each well-formed record, f(id, off, clen, flags, gen); 0, or < 0: malformed (the rest ignored) */
static int crs_walk(const crs_t *c, uint32_t plen, void (*f)(crs_t *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                    uint32_t), crs_t *cc, uint32_t s)
{
    uint32_t o = 0;
    while (o + CRS_RH <= plen) {
        uint32_t id = crs_buf[o], fl = crs_buf[o + 1], n = crs_rd16(crs_buf + o + 2), g = crs_rd32(crs_buf + o + 4);
        if (id >= c->nid || o + CRS_RH + n > plen || (fl & CRS_TOMB && n) ||
            (!(fl & (CRS_LZ | CRS_TOMB)) && n != c->raw))
            return -1;
        if (f) f(cc, s, id, o, n, fl, g);
        o += CRS_RH + n;
    }
    return o == plen ? 0 : -1;
}
static void crs_take(crs_t *c, uint32_t s, uint32_t id, uint32_t o, uint32_t n, uint32_t fl, uint32_t g)
{
    if (c->sect[id] != CRS_NONE || c->gen[id]) {    /* another copy seen: the higher generation, a tie the newer sector */
        if (crs_newer(c->gen[id], g)) return;
        if (c->gen[id] == g && (c->sect[id] == CRS_NONE || !crs_newer(c->sseq[s], c->sseq[c->sect[id]]))) return;
    }
    c->gen[id] = g;
    if (crs_newer(g, c->gtop)) c->gtop = g;
    if (fl & CRS_TOMB) { c->sect[id] = CRS_NONE; return; }
    c->sect[id] = (uint8_t)s, c->off[id] = (uint16_t)o, c->clen[id] = (uint16_t)n, c->flag[id] = (uint8_t)fl;
}

static void crs_boot(crs_t *c)
{
    uint32_t s, i;
    crs_hdr_t h;
    uint8_t ok[32];
    for (i = 0; i < c->nid; i++) c->sect[i] = CRS_NONE, c->gen[i] = 0;
    c->top = c->gtop = 0;
    for (s = 0; s < c->nsect; s++) {                /* the sequences first (a tie between copies: the newer sector) */
        ok[s] = !crs_head(c, s, &h);
        c->sseq[s] = ok[s] ? h.seq : 0u;
        c->fill[s] = 0;
        if (ok[s] && crs_newer(h.seq, c->top)) c->top = h.seq;
    }
    for (s = 0; s < c->nsect; s++) {
        if (!ok[s] || crs_head(c, s, &h) || crs_body(c, s, &h) || crs_walk(c, h.plen, 0, 0, s)) { ok[s] = 0; continue; }
        crs_walk(c, h.plen, crs_take, c, s);
    }
    {   /* a sector that won nothing is stale (a cut between a commit and its erase): erased, those that still hold an
         * older record first, then those of tombstones only (a cut in between leaves a tombstone over any old copy) */
        uint32_t pass;
        for (pass = 0; pass < 2u; pass++)
            for (s = 0; s < c->nsect; s++) {
                uint32_t live = 0, recs = 0;
                for (i = 0; i < c->nid; i++) if (c->sect[i] == s) live = 1;
                if (live) {
                    if (!pass && !crs_head(c, s, &h)) c->fill[s] = (uint16_t)h.plen;
                    continue;
                }
                if (!ok[s] || crs_head(c, s, &h) || crs_body(c, s, &h)) continue;   /* (not ours: left alone) */
                {
                    uint32_t o = 0;
                    while (o + CRS_RH <= h.plen) {
                        if (!(crs_buf[o + 1] & CRS_TOMB)) recs = 1;
                        o += CRS_RH + crs_rd16(crs_buf + o + 2);
                    }
                }
                if (pass == (recs ? 0u : 1u)) st_erase(c->sector(s));
            }
    }
    c->next = (uint8_t)(c->top % c->nsect);
    c->ok = 1;
}

static int crs_used(const crs_t *c, uint32_t id) { return id < c->nid && c->sect[id] != CRS_NONE; }

/* id -> dst (raw bytes); an id never written or emptied: all 0 and 1. 0, 1, or < 0: unreadable */
static int crs_get(const crs_t *c, uint32_t id, uint8_t *dst)
{
    uint32_t i, n;
    if (id >= c->nid || !c->ok) return -1;
    if (c->sect[id] == CRS_NONE) { for (i = 0; i < c->raw; i++) dst[i] = 0; return 1; }
    n = c->clen[id];
    if (st_read(c->sector(c->sect[id]) + CRS_POFF + c->off[id] + CRS_RH, c->flag[id] & CRS_LZ ? crs_pk : dst, n))
        return -1;
    if (c->flag[id] & CRS_LZ) return lz_unpack(crs_pk, n, dst, c->raw);
    return 0;
}

/* a free sector (holding nothing current), from c->next round; -1 none */
static int crs_free(crs_t *c, uint32_t not)
{
    uint32_t k, s;
    for (k = 0; k < c->nsect; k++) {
        s = (c->next + k) % c->nsect;
        if (!c->fill[s] && s != not && !(c->busy >> s & 1u)) { c->next = (uint8_t)((s + 1u) % c->nsect); return (int)s; }
    }
    return -1;
}
static uint32_t crs_nfree(const crs_t *c)
{
    uint32_t s, n = 0;
    for (s = 0; s < c->nsect; s++) n += !c->fill[s] && !(c->busy >> s & 1u);
    return n;
}

/* crs_buf[0..plen) -> a free sector as the new copy of sector `old` (CRS_NONE: a new one), committed last, read back;
 * the index moved to it, then `old` erased. 0, or < 0 (nothing changed) */
static int crs_commit(crs_t *c, uint32_t old, uint32_t plen)
{
    crs_hdr_t h, chk;
    uint32_t base, off, i;
    int s = crs_free(c, old), rc;
    if (s < 0) return CRS_FULL;
    base = c->sector((uint32_t)s);
    if ((rc = st_erase(base)) != 0) return rc;
    for (off = 0; off < plen; ) {                       /* (page by page: the first one ends at the page's end) */
        uint32_t n = 256u - ((CRS_POFF + off) & 0xFFu);
        if (n > plen - off) n = plen - off;
        if ((rc = st_prog(base + CRS_POFF + off, crs_buf + off, n)) != 0) return rc;
        off += n;
    }
    h.magic = CRS_MAGIC; h.tag = c->tag; h.seq = c->top + 1u; h.plen = plen; h.pcrc = st_crc32(crs_buf, plen);
    h.rsv[0] = h.rsv[1] = 0xFFFFFFFFu;
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    if ((rc = st_prog(base, &h, sizeof h)) != 0) return rc;     /* the commit record, last */
    if (crs_head(c, (uint32_t)s, &chk) || memcmp(&chk, &h, sizeof h)) return -7;
    {   /* read back the payload too: a failing part must not report it kept */
        uint8_t b[256];
        for (off = 0; off < plen; off += 256u) {
            uint32_t n = plen - off > 256u ? 256u : plen - off;
            if (st_read(base + CRS_POFF + off, b, n) || memcmp(b, crs_buf + off, n)) return -7;
        }
    }
    c->top = h.seq;
    c->sseq[s] = h.seq;
    c->fill[s] = (uint16_t)(plen ? plen : 1u);      /* (a sector of tombstones only still counts as written) */
    {                                               /* the records it holds: their place now */
        uint32_t o = 0;
        while (o + CRS_RH <= plen) {
            uint32_t id = crs_buf[o], fl = crs_buf[o + 1], n = crs_rd16(crs_buf + o + 2);
            if (!(fl & CRS_TOMB)) c->sect[id] = (uint8_t)s, c->off[id] = (uint16_t)o, c->clen[id] = (uint16_t)n,
                c->flag[id] = (uint8_t)fl;
            c->gen[id] = crs_rd32(crs_buf + o + 4);
            o += CRS_RH + n;
        }
    }
    if (old != CRS_NONE) {
        for (i = 0; i < c->nid; i++)                /* (one not rewritten: crs_put says where it went) */
            if (c->sect[i] == old) c->sect[i] = CRS_NONE;
        st_erase(c->sector(old)); c->fill[old] = 0; c->sseq[old] = 0;
    }
    return 0;
}

/* sector s's current records but `drop` (its tombstones dropped: no older copy is left anywhere) -> crs_buf; the
 * length, or < 0 */
static int crs_keep(crs_t *c, uint32_t s, uint32_t drop)
{
    crs_hdr_t h;
    uint32_t o = 0, w = 0;
    if (crs_head(c, s, &h) || crs_body(c, s, &h)) return -1;
    while (o + CRS_RH <= h.plen) {
        uint32_t id = crs_buf[o], n = crs_rd16(crs_buf + o + 2), k;
        if (id != drop && c->sect[id] == s && c->off[id] == o && !(crs_buf[o + 1] & CRS_TOMB)) {
            for (k = 0; k < CRS_RH + n; k++) crs_buf[w + k] = crs_buf[o + k];
            w += CRS_RH + n;
        }
        o += CRS_RH + n;
    }
    return (int)w;
}
static uint32_t crs_add(uint32_t w, uint32_t id, uint32_t fl, const uint8_t *p, uint32_t n, uint32_t g)
{
    uint32_t k;
    crs_buf[w] = (uint8_t)id; crs_buf[w + 1] = (uint8_t)fl;
    crs_buf[w + 2] = (uint8_t)n; crs_buf[w + 3] = (uint8_t)(n >> 8);
    for (k = 0; k < 4u; k++) crs_buf[w + 4 + k] = (uint8_t)(g >> (8u * k));
    for (k = 0; k < n; k++) crs_buf[w + CRS_RH + k] = p[k];
    return w + CRS_RH + n;
}
/* sector s rewritten with its records but id, then (p: its new copy) id added: 0, CRS_FULL (it does not fit), < 0 */
static int crs_into(crs_t *c, uint32_t s, uint32_t id, uint32_t fl, const uint8_t *p, uint32_t n, uint32_t g)
{
    int w = s == CRS_NONE ? 0 : crs_keep(c, s, id);
    if (w < 0) return w;
    if ((uint32_t)w + CRS_RH + n > CRS_PMAX) return CRS_FULL;
    return crs_commit(c, s, crs_add((uint32_t)w, id, fl, p, n, g));
}

/* id <- src (raw bytes; NULL: the id emptied). 0, CRS_FULL, or < 0 (nothing changed) */
static int crs_put(crs_t *c, uint32_t id, const uint8_t *src)
{
    uint32_t n = 0, fl = 0, g, s, best = CRS_NONE, room = 0, i;
    const uint8_t *p = 0;
    int rc;
    if (id >= c->nid || !c->ok) return -1;
    s = c->sect[id];
    if (!src) {                                     /* emptied: the sector without it, a tombstone in its place */
        if (s == CRS_NONE) return 0;
        {
            int w = crs_keep(c, s, id);
            if (w == 0) {                           /* (its only record: the sector erased, nothing older anywhere) */
                int rc0 = st_erase(c->sector(s));
                if (rc0) return rc0;                /* (the record still there, or the sector unreadable: never both) */
                c->fill[s] = 0; c->sseq[s] = 0; c->sect[id] = CRS_NONE;
                return 0;
            }
        }
        g = c->gtop + 1u;
        if ((rc = crs_into(c, s, id, CRS_TOMB, 0, 0, g)) != 0) return rc;
        c->gtop = g;
        c->sect[id] = CRS_NONE;
        return 0;
    }
    n = lz_pack(src, c->raw, crs_pk, c->raw - 1u);   /* (packed only when it shrinks; else kept as it is) */
    if (n) { p = crs_pk; fl = CRS_LZ; }
    else { p = src; n = c->raw; }
    if (s != CRS_NONE) {                            /* the same bytes: no write (wear) */
        uint32_t same;
        if (c->clen[id] == n && c->flag[id] == fl) {
            uint8_t b[64];
            uint32_t o;
            same = 1;
            for (o = 0; o < n && same; o += sizeof b) {
                uint32_t k = n - o > sizeof b ? (uint32_t)sizeof b : n - o;
                if (st_read(c->sector(s) + CRS_POFF + c->off[id] + CRS_RH + o, b, k) || memcmp(b, p + o, k)) same = 0;
            }
            if (same) return 0;
        }
    }
    g = c->gtop + 1u;
    if (s != CRS_NONE && c->fill[s] - (CRS_RH + c->clen[id]) + CRS_RH + n <= CRS_PMAX) {   /* where it is */
        if ((rc = crs_into(c, s, id, fl, p, n, g)) != 0) return rc;
        c->gtop = g;
        return 0;
    }
    for (i = 0; i < c->nsect; i++)                  /* another written sector with room: the fullest that fits */
        if (i != s && c->fill[i] && c->fill[i] + CRS_RH + n <= CRS_PMAX && c->fill[i] >= room)
            best = i, room = c->fill[i];
    if (best == CRS_NONE && crs_nfree(c) < 1u + CRS_SPARE) return CRS_FULL;   /* (a new sector: the spare stays) */
    if ((rc = crs_into(c, best, id, fl, p, n, g)) != 0) return rc;   /* (crs_keep uses crs_buf: the packed copy stays) */
    c->gtop = g;
    if (s != CRS_NONE) {                            /* then its old sector without it (the newer copy wins already) */
        int w = crs_keep(c, s, id);
        if (w > 0) crs_commit(c, s, (uint32_t)w);
        else if (w == 0) { st_erase(c->sector(s)); c->fill[s] = 0; c->sseq[s] = 0; }
    }
    return 0;
}

/* the store's sector s as a backup object: "CRS2" then its payload (0 bytes: a free sector) -> crs_buf after 4 bytes
 * of tag; the length (0: none) */
static uint32_t crs_image(crs_t *c, uint32_t s, uint8_t *out, uint32_t cap)
{
    crs_hdr_t h;
    uint32_t i;
    if (s >= c->nsect || !c->fill[s] || crs_head(c, s, &h) || crs_body(c, s, &h) || h.plen + 4u > cap) return 0;
    out[0] = 'C'; out[1] = 'R'; out[2] = 'S'; out[3] = '2';
    for (i = 0; i < h.plen; i++) out[4 + i] = crs_buf[i];
    return h.plen + 4u;
}
/* every sector erased (a restore's start) */
static void crs_wipe(crs_t *c)
{
    uint32_t s, i;
    for (s = 0; s < c->nsect; s++) { st_erase(c->sector(s)); c->fill[s] = 0; c->sseq[s] = 0; }
    for (i = 0; i < c->nid; i++) c->sect[i] = CRS_NONE, c->gen[i] = 0;
    c->top = c->gtop = 0;
}
/* a backup object ("CRS2" + payload) -> sector s, as it was: 0, or < 0 */
static int crs_restore(crs_t *c, uint32_t s, const uint8_t *img, uint32_t len)
{
    uint32_t i;
    int rc;
    if (s >= c->nsect || len < 4u || len - 4u > CRS_PMAX || img[0] != 'C' || img[1] != 'R' || img[2] != 'S' || img[3] != '2')
        return -1;
    for (i = 0; i + 4u < len; i++) crs_buf[i] = img[4 + i];
    if (crs_walk(c, len - 4u, 0, 0, s)) return -1;
    if (c->fill[s]) return -1;                     /* (crs_wipe first) */
    c->next = (uint8_t)s;
    rc = crs_commit(c, CRS_NONE, len - 4u);
    if (rc) return rc;
    {   /* the generations it brought: later writes go above them */
        uint32_t o = 0;
        while (o + CRS_RH <= len - 4u) {
            uint32_t g = crs_rd32(img + 4 + o + 4), n = crs_rd16(img + 4 + o + 2);
            if (crs_newer(g, c->gtop)) c->gtop = g;
            o += CRS_RH + n;
        }
    }
    return 0;
}
