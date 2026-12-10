/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Complete musical archive: no raw addresses are accepted. Small objects are staged
 * in main-loop RAM and fully validated before the existing A/B commit path writes.
 * Sample restore uses SMP_BEGIN/WRITE/END and its existing CRC/header-last commit.
 * A disconnected sample restore can lose that sample; the exported file is retained.
 * Id 8 (the FM6 patch bank of 1.0..1.0.2) is listed empty since 1.0.3; a PUT of it from an older archive moves its
 * patches into the user presets restored before it (ids 6, 7), as the first boot after the update does (up_fm6.c).
 * Id 9 is the user presets' FM6 patches (up_fm6.c), appended in 1.0.3.
 * Guru-600: ids 10 to 12, after the samples (the editor restores in this order), so that a backup brings the machine
 * back exactly as it was, whatever ran on it meanwhile: 10 the P600's places (p600_store.c, OBJ_P600), 11 the FM6
 * voice bank (fm6_vbank.c, read from the flash as it is), 12 SLICE's MAN slices of the three user slots (slice_store.c
 * records, put back once the samples are). A build without one of them lists it empty and refuses it (1).
 */
#ifdef P6ST_STORE                               /* (p600_store.c: a P600 flash build's) */
#define ED_BK_P6 1
#else
#define ED_BK_P6 0
#endif
/* Guru-600 1.8: USR3 (34) retired. The projects (40..47) and the pattern pool (13..30) as their stores' sectors are
 * (crs.c crs_image: "CRS2" and the packed records; 0 bytes: a free sector), the pool last: restored before the music
 * now (id 0, which the editor puts back last), so its patterns are there. A restore of the first of each wipes its
 * store first. An archive of before is still restored: projects A..D as ids 2..5 (FUN10 or older), the pool as 16
 * chunks of 4 patterns (13..28, PL1_LEN bytes) */
static const uint8_t ED_BK_IDS[] = {0, 1, 6, 7, 8, 9, 32, 33, 10, 11, 12, 40, 41, 42, 43, 44, 45, 46, 47,
                                    13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30};
#define ED_BK_POOL0 13u
#define ED_BK_PROJ0 40u
#define ED_BK_IMG_MAX (CRS_PMAX + 4u)
#if FELUCCA_FLASH
/* the store an image id is of, and its sector; 0: not one. An image is read from the flash as it is (no copy in RAM):
 * "CRS2", then the sector's payload */
static crs_t *ed_bk_store(uint32_t id, uint32_t *s)
{
    if (id >= ED_BK_PROJ0 && id < ED_BK_PROJ0 + PJ_NSECT) { *s = id - ED_BK_PROJ0; return &pj_crs; }
    if (id >= ED_BK_POOL0 && id < ED_BK_POOL0 + PL_NSECT) { *s = id - ED_BK_POOL0; return &pl_crs; }
    return 0;
}
static uint32_t ed_bk_img_len(crs_t *c, uint32_t s)
{
    crs_hdr_t h;
    if (!flash_ok || !c->ok || !c->fill[s] || crs_head(c, s, &h)) return 0;
    return h.plen + 4u;
}
static int ed_bk_img_read(crs_t *c, uint32_t s, uint32_t off, uint8_t *dst, uint32_t n)
{
    static const uint8_t T[4] = {'C', 'R', 'S', '2'};
    while (n && off < 4u) { *dst++ = T[off++]; n--; }
    return n ? st_read(c->sector(s) + CRS_POFF + off - 4u, dst, n) : 0;
}
static uint32_t ed_bk_img_crc(crs_t *c, uint32_t s, uint32_t len)
{
    uint32_t cc = 0xFFFFFFFFu, off;
    for (off = 0; off < len; off += 256u) {
        uint32_t k = len - off > 256u ? 256u : len - off;
        if (ed_bk_img_read(c, s, off, ed_smp_buf, k)) return 0;
        cc = st_crc32_add(cc, ed_smp_buf, k);
    }
    return ~cc;
}
#endif
#if FELUCCA_FLASH && FELUCCA_SLICE
static slc_rec_t ed_bk_slc[SMP_USER_SLOTS] __attribute__((section(".pool")));   /* id 12, as LIST took it */
#define ED_BK_SLC_LEN ((uint32_t)sizeof ed_bk_slc)
#else
#define ED_BK_SLC_LEN 456u
#endif
#if ED_BK_P6
_Static_assert(sizeof proj_wire_u.raw >= sizeof(p6st_t), "backup staging: the P600 places");
#endif
#if FELUCCA_FLASH
_Static_assert(sizeof proj_wire_u.raw >= FVB_LEN, "backup staging: the FM6 voice bank");
#endif
#define ED_BK_N ((uint32_t)sizeof ED_BK_IDS)
#define ED_BK_MAX ((uint32_t)sizeof proj_wire_u.raw)
#define ED_BK_RAW (proj_wire_u.raw)  /* reuse the existing serialized main-loop scratch */
_Static_assert(sizeof proj_wire_u.raw >= sizeof(upf_t) && sizeof proj_wire_u.raw >= sizeof(fm6_bank_t), "backup staging");
static persist_t ed_bk_settings __attribute__((section(".pool")));
static uint8_t ed_bk_valid, ed_bk_put, ed_bk_id, ed_bk_gen;
static uint32_t ed_bk_len, ed_bk_crc, ed_bk_pos, ed_bk_ms, ed_bk_usb;
static void ed_bk_u32(uint32_t n) { for (uint32_t i = 0; i < 5u; i++) ed_b((n >> (i * 7u)) & 127u); }
static uint32_t ed_bk_r32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 7 | (uint32_t)p[2] << 14 | (uint32_t)p[3] << 21 | (uint32_t)p[4] << 28;
}
static void ed_bk_pack(const uint8_t *p, uint32_t n)
{
    while (n) {
        uint32_t k = n > 7u ? 7u : n, mask = 0;
        for (uint32_t i = 0; i < k; i++) mask |= (uint32_t)(p[i] >> 7) << i;
        ed_b(mask);
        for (uint32_t i = 0; i < k; i++) ed_b(p[i]);
        p += k; n -= k;
    }
}
static const uint8_t *ed_bk_object(uint32_t id, uint32_t *len)
{
    *len = 0;
    if (id == 0u) { *len = sizeof(project_store_t); return ED_BK_RAW; }
    if (id == 1u) { *len = sizeof ed_bk_settings; return (const uint8_t *)&ed_bk_settings; }
    if (id == 6u || id == 7u) {
        if (up_bank[id - 6u].magic == UP_BANK_MAGIC) *len = sizeof up_bank[0];
        return (const uint8_t *)&up_bank[id - 6u];
    }
    if (id == 8u)                                   /* the retired FM6 patch bank: always empty */
        return ED_BK_RAW;
    if (id == 9u) {                                 /* the user presets' FM6 patches */
        if (upf_valid(&upf)) *len = sizeof upf;
        return (const uint8_t *)&upf;
    }
#if ED_BK_P6
    if (id == 10u) { *len = sizeof p6st; return (const uint8_t *)&p6st; }   /* (filled by ed_bk_capture) */
#endif
#if FELUCCA_FLASH && FELUCCA_SLICE
    if (id == 12u) { *len = ED_BK_SLC_LEN; return (const uint8_t *)ed_bk_slc; }
#endif
    if (id >= 32u && id < 32u + SMP_USER_SLOTS) {
        uint32_t k = id - 32u;
        const smp_user_hdr_t *h = (const smp_user_hdr_t *)smp_user_xip(k);
        if (usr_nz[k] && h->magic == SMP_USER_MAGIC && h->data_len <= SMP_USER_SIZE - SMP_USER_DATA)
            *len = SMP_USER_DATA + h->data_len;
        return smp_user_xip(k);
    }
    return 0;
}
static uint32_t ed_bk_capture(void)
{
    if (ed_flash_stop()) return 3;
    if (lists_keep_all() == 1) return 4;           /* (1.8: the tracks' patterns into the pool first) */

    project_capture(&proj_scratch);
    if (!proj_pack((project_store_t *)ED_BK_RAW, &proj_scratch)) return 2;
    ed_bk_gen = ++proj_wire_gen;
#if FELUCCA_FLASH
    ed_bk_settings = persist_saved;                 /* fields absent from this build survive */
#else
    memset(&ed_bk_settings, 0, sizeof ed_bk_settings);
#endif
    settings_export(&ed_bk_settings);
#if ED_BK_P6
    p6st.magic = P6ST_MAGIC; p6st.ver = 2u; p6st.n = P6_NIMP;   /* the places as they are now (p600_store_poll) */
#endif
#if FELUCCA_FLASH && FELUCCA_SLICE
    for (uint32_t k = 0; k < SMP_USER_SLOTS; k++) {
        if (usr_nz[k] && slc_rec_room(k)) slc_rec_make(k, &ed_bk_slc[k]);
        else memset(&ed_bk_slc[k], 0, sizeof ed_bk_slc[k]);
    }
#endif
    ed_bk_put = 0; ed_bk_valid = 1; ed_bk_usb = usb.resets;
    return 0;
}
/* id 11, the FM6 voice bank: its length (0 = none) and, from the flash, n bytes at off */
static uint32_t ed_bk_fvb_len(void) { return fvb_info() ? FVB_LEN : 0u; }
static int ed_bk_fvb_read(uint32_t off, uint8_t *dst, uint32_t n)
{
#if FELUCCA_FLASH
    return st_read(FVB_HOME + FVB_INFO + off, dst, n);
#else
    (void)off; (void)dst; (void)n; return -1;
#endif
}
static uint32_t ed_bk_fvb_crc(uint32_t len)
{
    uint32_t c = 0xFFFFFFFFu, off;
    for (off = 0; off < len; off += 256u) {
        uint32_t k = len - off > 256u ? 256u : len - off;
        if (ed_bk_fvb_read(off, ed_smp_buf, k)) return 0;
        c = st_crc32_add(c, ed_smp_buf, k);
    }
    return ~c;
}
#if ED_BK_P6
/* id 10 put back: the places (none: every one freed), then kept in flash at once. rc 0, 2 not places, 4 flash */
static uint32_t ed_bk_p600(const uint8_t *raw, uint32_t len)
{
    uint32_t i;
    if (len) {
        const p6st_t *p = (const p6st_t *)raw;
        if (p->magic != P6ST_MAGIC || p->n != P6_NIMP || !((p->ver == 2u && len == sizeof p6st) ||
                                                          (p->ver == 1u && len == P6ST_V1_LEN))) return 2;
        for (i = 0; i < P6_NIMP; i++)
            if (p->imp[i].used > 1u || (p->imp[i].used && p->imp[i].dest > 254u)) return 2;
        memcpy(&p6st, raw, len);                       /* (1.4.0: a 1.0 .. 1.3.1 backup, version 1: the new values neutral) */
        if (p6st.ver == 1u)
            for (i = 0; i < P6_NIMP; i++)
                p6st.x2[i] = P6X2_NEUTRAL;
        p6st.ver = 2u;
    } else {
        memset(&p6st, 0, sizeof p6st);
        p6st.magic = P6ST_MAGIC; p6st.ver = 2u; p6st.n = P6_NIMP;
    }
    for (i = 0; i < P6_NIMP; i++)                      /* (p6_imp is p6st.imp: the places as restored) */
        p6_imp[i].name[15] = 0;
    p600_apply();
    p6_dirty = 0;
    p6st_ok = 1;                                       /* (p600_boot: 1.8, USR3 retired) */
#if FELUCCA_FLASH
    if (p6st_ok && (!flash_ok || st_save(OBJ_P600, &p6st, sizeof p6st))) return 4;
#endif
    return 0;
}
#endif
#if FELUCCA_FLASH && FELUCCA_SLICE
/* id 12 put back: each slot's MAN slices, if they are its sample's (restored before), then kept. rc 0, 4 flash */
static uint32_t ed_bk_slices(const uint8_t *raw)
{
    uint32_t k, rc = 0;
    for (k = 0; k < SMP_USER_SLOTS; k++) {
        slc_rec_t r;
        const slc_src_t *s = slc_get(k + 1u);
        memcpy(&r, raw + k * sizeof r, sizeof r);
        if (r.magic != SLC_REC_MAGIC || r.rcrc != st_crc32(&r, sizeof r - 4u) || !r.n || !s || !slc_rec_room(k) ||
            r.len != s->len || r.crc != ((const smp_user_hdr_t *)smp_user_xip(k))->crc ||
            slc_man_restore(k, r.n, r.end, r.pos))
            continue;
        if (flash_ok && slc_store_write(k) == 2) rc = 4;
    }
    return rc;
}
#endif
static int ed_bk_panel_valid(const panel_t *p)
{
    uint32_t b = 0, e = 0;
    if (p->magic != PANEL_MAGIC) return 0;
    for (uint32_t i = 0; i < NB; i++) {
        if (p->btn[i] >= NB || (b & (1u << p->btn[i]))) return 0;
        b |= 1u << p->btn[i];
    }
    for (uint32_t i = 0; i < NE; i++) {
        if (p->enc[i] >= NE || (e & (1u << p->enc[i])) || (p->dir[i] != 1 && p->dir[i] != -1)) return 0;
        e |= 1u << p->enc[i];
    }
    return 1;
}
static uint32_t ed_bk_commit(void)
{
    uint8_t *raw = ED_BK_RAW;
    uint32_t obj;
    if (ed_bk_pos != ed_bk_len || st_crc32(raw, ed_bk_len) != ed_bk_crc) return 2;
    if (ed_bk_id == 0u || (ed_bk_id >= 2u && ed_bk_id <= 5u)) {
        if (ed_bk_len && !proj_import(&proj_scratch, raw, (int)ed_bk_len)) return 2;
        if (ed_bk_len) {                            /* an older format becomes FUN10 inside its ranges */
            proj_bound(&proj_scratch);
            if (!proj_scratch.has_lists)            /* (1.8: a project of before: its tracks to the pool, lists_convert_one) */
                lists_convert_one(&proj_scratch);
            if (!proj_pack((project_store_t *)raw, &proj_scratch)) return 2;
            ed_bk_len = sizeof(project_store_t);
        }
        if (ed_bk_id == 0u) {
            if (!ed_bk_len) return 2;
            return project_restore_runtime(&proj_scratch) ? 2u : 0u;
        }
#if FELUCCA_FLASH
        if (ed_bk_id == 2u && flash_ok) crs_wipe(&pj_crs);   /* (an archive of before: its four projects only) */
#endif
        if (proj_cur == ed_bk_id - 2u)
            proj_cur = PROJ_NO_SLOT;                     /* (another project there now: the music keeps its name) */
        sync_reload = 1; ui.force = 1;
        return proj_put(ed_bk_id - 2u, ed_bk_len ? (const project_store_t *)raw : 0) ? 4u : 0u;   /* (0 bytes: empty) */
#if FELUCCA_FLASH
    } else if (ed_bk_id >= ED_BK_PROJ0 && ed_bk_id < ED_BK_PROJ0 + PJ_NSECT) {   /* 1.8: a sector of the projects */
        if (!flash_ok) return 4;
        if (ed_bk_id == ED_BK_PROJ0) { crs_wipe(&pj_crs); proj_one_s = 0xFFu; proj_cur = PROJ_NO_SLOT; }
        sync_reload = 1; ui.force = 1;
        if (!ed_bk_len) return 0;
        return crs_restore(&pj_crs, ed_bk_id - ED_BK_PROJ0, raw, ed_bk_len) ? 4u : 0u;
#endif
    } else if (ed_bk_id == 1u) {
        const persist_t *p = (const persist_t *)raw;
        if (ed_bk_len != sizeof *p || p->magic != PERSIST_MAGIC || !palette_stored_ok(p->palette) ||
            p->lowcut > 2u || !leds_stored_ok(p->zoom) || !hold_stored_ok(p->bold) || p->favorites.filter > 1u || !ed_bk_panel_valid(&p->panel)) return 2;
        ((persist_t *)raw)->panel = panel;            /* Guru-600: this unit's own CALIBRATION (its buttons and knobs as
                                                       * it is wired), never another FM-1's or the Mac application's */
        obj = OBJ_SETTINGS;
    } else if (ed_bk_id == 6u || ed_bk_id == 7u) {
        const up_bank_t *p = (const up_bank_t *)raw;
        if (ed_bk_len && (ed_bk_len != sizeof *p || p->magic != UP_BANK_MAGIC ||
            p->rsize != sizeof(up_rec_t) || p->nslot != UP_PER_BANK)) return 2;
        /* Unknown record versions remain inert bytes, preserving future/older bank data. */
        obj = OBJ_UPRESET0 + ed_bk_id - 6u;
    } else if (ed_bk_id == 8u) {                    /* an older archive's FM6 bank: into the restored user presets */
        if (!ed_bk_len) return 0;
        if (ed_bk_len != sizeof(fm6_bank_t) || !fm6_bank_valid((const fm6_bank_t *)raw)) return 2;
        upf_migrate((const fm6_bank_t *)raw);
        sync_reload = 1; ui.force = 1;
        return upf_save() == 2 ? 4u : 0u;
    } else if (ed_bk_id == 9u) {                    /* the user presets' FM6 patches (0: none) */
        const upf_t *u = (const upf_t *)raw;
        if (ed_bk_len && (ed_bk_len != sizeof *u || !upf_valid(u) || (u->used >> (UP_SLOTS - 1u) >> 1))) return 2;
        if (ed_bk_len) memcpy(&upf, raw, sizeof upf); else upf_empty();
        sync_reload = 1; ui.force = 1;
        return upf_save() == 2 ? 4u : 0u;           /* (a failed write keeps the restored RAM copy) */
    } else if (ed_bk_id == 10u) {                   /* Guru-600: the P600's places */
#if ED_BK_P6
        uint32_t rc = ed_bk_p600(raw, ed_bk_len);
        sync_reload = 1; ui.force = 1;
        return rc;
#else
        return ed_bk_len ? 1u : 0u;
#endif
    } else if (ed_bk_id == 11u) {                   /* Guru-600: the FM6 voice bank (0: none) */
        uint32_t rc = ed_bk_len ? fvb_restore(raw) : fvb_clear();
        sync_reload = 1; ui.force = 1;
        return rc;
#if FELUCCA_FLASH
    } else if (ed_bk_id >= ED_BK_POOL0 && ed_bk_id < ED_BK_POOL0 + PL_NSECT) {   /* 1.8: a sector of the pattern pool */
        if (!flash_ok) return 4;
        if (ed_bk_id == ED_BK_POOL0) crs_wipe(&pl_crs);
        sync_reload = 1; ui.force = 1; pl.gen++;
        if (!ed_bk_len) return 0;
        if (ed_bk_len == PL1_LEN && ed_bk_id < ED_BK_POOL0 + PL1_CHUNKS) {   /* an archive of before: 4 patterns */
            uint32_t i, k, rc = 0;
            for (i = 0; i < 4u; i++) {
                const uint8_t *r = raw + i * PL_REC;
                if (!r[0]) continue;
                for (k = 0; k < PL_REC; k++) pl_rec[k] = r[k];
                if (pool_put((ed_bk_id - ED_BK_POOL0) * 4u + i, pl_rec)) rc = 4;
            }
            return rc;
        }
        return crs_restore(&pl_crs, ed_bk_id - ED_BK_POOL0, raw, ed_bk_len) ? 4u : 0u;
#endif
    } else if (ed_bk_id == 12u) {                   /* Guru-600: SLICE's MAN slices */
#if FELUCCA_FLASH && FELUCCA_SLICE
        uint32_t rc = ed_bk_len ? ed_bk_slices(raw) : 0u;
        sync_reload = 1; ui.force = 1;
        return rc;
#else
        return ed_bk_len ? 1u : 0u;
#endif
    } else return 1;
#if FELUCCA_FLASH
    if (!flash_ok || st_save(obj, raw, ed_bk_len)) return 4;
#else
    (void)obj;
#endif
    if (ed_bk_id == 1u) {
        memcpy(&ed_bk_settings, raw, sizeof ed_bk_settings);
        settings_import(&ed_bk_settings, sizeof ed_bk_settings);
        panel_init(); settings_init(); palette_apply();
#if FELUCCA_FLASH
        persist_saved = ed_bk_settings; persist_pending = 0;
#endif
    } else {
        uint32_t b = ed_bk_id - 6u;
        memset(&up_bank[b], 0, sizeof up_bank[b]);
        if (ed_bk_len) memcpy(&up_bank[b], raw, ed_bk_len);
        up_bank_check(b, (int)ed_bk_len); up_gen++;
    }
    sync_reload = 1; ui.force = 1;
    return 0;
}
/* a project object's length: FUN10 (today's, 1.2), FUN9 (1.1), FUN8 (before the DRUM lane levels, 1.0.x), FUN7 */
static int proj_store_len(uint32_t len)
{
    return len == sizeof(project_store_t) || len == PROJ_STORE_V9 || len == PROJ_STORE_V8 || len == PROJ_STORE_V7;
}
static uint32_t ed_bk_write(const uint8_t *a, uint32_t n)
{
    /* the arguments first: a malformed request never stops the transport */
    if (n < 2u || a[0] > 3u || a[1] > ED_BK_PROJ0 + 7u) return 1;
    if (a[0] == 0u) {
        if (n != 12u || a[6] > 15u || a[11] > 15u) return 1;
        uint32_t len = ed_bk_r32(a + 2);
        if (len > ED_BK_MAX || (a[1] == 0u && !proj_store_len(len)) ||
            (a[1] == 1u && len != sizeof(persist_t)) ||
            (a[1] >= 2u && a[1] <= 5u && len && !proj_store_len(len)) ||
            ((a[1] == 6u || a[1] == 7u) && len && len != sizeof(up_bank_t)) ||
            (a[1] == 8u && len && len != sizeof(fm6_bank_t)) || (a[1] == 9u && len && len != sizeof(upf_t)) ||
#if ED_BK_P6
            (a[1] == 10u && len && len != sizeof(p6st_t)) ||
#else
            (a[1] == 10u && len) ||
#endif
            (a[1] == 11u && len && len != FVB_LEN) || (a[1] == 12u && len && len != ED_BK_SLC_LEN) ||
            (a[1] >= ED_BK_POOL0 && a[1] < ED_BK_POOL0 + 18u && len && len != 4u * 776u &&
             (len < 4u || len > ED_BK_IMG_MAX)) ||
            (a[1] > ED_BK_POOL0 + 17u && a[1] < ED_BK_PROJ0) ||
            (a[1] >= ED_BK_PROJ0 && len && (len < 4u || len > ED_BK_IMG_MAX))) return 1;
        if (ed_flash_stop()) return 3;
        ed_bk_valid = 0; ed_bk_put = 1; ed_bk_id = a[1]; ed_bk_len = len; ed_bk_gen = ++proj_wire_gen;
        ed_bk_crc = ed_bk_r32(a + 7); ed_bk_pos = 0;
        ed_bk_usb = usb.resets; ed_bk_ms = fm1_ms;
        return 0;
    }
    if (!ed_bk_put || ed_bk_id != a[1] || ed_bk_usb != usb.resets || fm1_ms - ed_bk_ms > 15000u ||
        ed_bk_gen != proj_wire_gen) {                 /* (a project save / load reused the staging RAM) */
        ed_bk_put = 0; return 5;
    }
    ed_bk_ms = fm1_ms;
    if (a[0] == 3u) { ed_bk_put = 0; return n == 2u ? 0u : 1u; }
    if (a[0] == 2u) {
        if (n != 2u) return 1;
        if (ed_flash_stop()) return 3;
        uint32_t rc = ed_bk_commit(); ed_bk_put = 0; return rc;
    }
    if (n < 9u || a[6] > 15u || ed_bk_r32(a + 2) != ed_bk_pos) return 1;
    uint32_t count = ed_unpack7(a + 7, n - 7u, ed_smp_buf, 256u);
    if (!count || count > ed_bk_len - ed_bk_pos) return 1;
    if (ed_flash_stop()) return 3;
    memcpy(ED_BK_RAW + ed_bk_pos, ed_smp_buf, count); ed_bk_pos += count;
    return 0;
}
static int ed_backup_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    if (cmd == ED_BACKUP_LIST) {
        uint32_t rc = n ? 1u : ed_bk_capture();
        ed_b(1); ed_b(rc); ed_b(rc ? 0u : ED_BK_N);
        if (!rc) for (uint32_t i = 0; i < ED_BK_N; i++) {
            uint32_t len, crc;
            if (ED_BK_IDS[i] == 11u) { len = ed_bk_fvb_len(); crc = len ? ed_bk_fvb_crc(len) : st_crc32("", 0); }
#if FELUCCA_FLASH
            else if (ed_bk_store(ED_BK_IDS[i], &len)) {   /* (a store's sector: from the flash) */
                uint32_t s; crs_t *c = ed_bk_store(ED_BK_IDS[i], &s);
                len = ed_bk_img_len(c, s); crc = len ? ed_bk_img_crc(c, s, len) : st_crc32("", 0);
            }
#endif
            else { const uint8_t *p = ed_bk_object(ED_BK_IDS[i], &len); crc = st_crc32(p, len); }
            ed_b(ED_BK_IDS[i]); ed_bk_u32(len); ed_bk_u32(crc);
            fm1_wdt_feed();
        }
        return 1;
    }
    if (cmd == ED_BACKUP_GET) {
        uint32_t len = 0, off = n >= 6u ? ed_bk_r32(a + 1) : 0u;
        uint32_t count = n == 8u ? (uint32_t)a[6] | (uint32_t)a[7] << 7 : 0u;
        const uint8_t *p = 0;
        uint32_t fl = n && a[0] == 11u;               /* (read from the flash: the voice bank, a store's sector) */
#if FELUCCA_FLASH
        uint32_t s = 0;
        crs_t *c = n ? ed_bk_store(a[0], &s) : 0;
        if (c) { fl = 1; len = ed_bk_img_len(c, s); p = ed_smp_buf; }
#endif
        if (!p && n) p = a[0] == 11u ? (len = ed_bk_fvb_len(), ed_smp_buf) : ed_bk_object(a[0], &len);
        uint32_t rc = (!ed_bk_valid || ed_bk_usb != usb.resets || (n && !a[0] && ed_bk_gen != proj_wire_gen)) ? 5u : transport_busy() ? 3u :
            n != 8u || a[5] > 15u || !p || !count || count > 256u || off > len || count > len - off ? 1u : 0u;
        if (!rc && a[0] == 11u && ed_bk_fvb_read(off, ed_smp_buf, count)) rc = 4;   /* (the bank: from the flash) */
#if FELUCCA_FLASH
        if (!rc && c && ed_bk_img_read(c, s, off, ed_smp_buf, count)) rc = 4;
#endif
        ed_b(n ? a[0] : 127u); ed_b(rc); ed_bk_u32(off); ed_b(rc ? 0u : count & 127u); ed_b(rc ? 0u : count >> 7);
        if (!rc) ed_bk_pack(fl ? ed_smp_buf : p + off, count);
        return 1;
    }
    if (cmd == ED_BACKUP_PUT) {
        uint32_t rc = ed_bk_write(a, n);
        ed_b(n ? a[0] : 127u); ed_b(n >= 2u ? a[1] : 127u); ed_b(rc);
        return 1;
    }
    return 0;
}
