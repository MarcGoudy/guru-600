/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: the projects of before 1.8 converted at power-on (lists.c lists_convert_boot, lists_convert_one): their
 * tracks' steps to the pattern pool (one pattern for the same bytes), their SONG chain to the lists; a project loaded
 * gets its tracks' patterns; a save and a load keep the lists; the store stays readable by firmware before (an empty
 * chain). The scaffolding is persistence_test.c's. */
#define main hostsim_main
#define LISTS_REAL 1                               /* (Guru-600 1.8: the pool and the lists, lists_real.h) */
#include "hostsim.c"
#undef main

static int32_t fm1_enc_take(uint32_t e) { (void)e; return 0; }
static uint32_t irq_start_race, irq_races;
static void fm1_irq_off(void)
{
    if (irq_start_race) {                         /* audio serviced PLAY immediately before main masks it */
        irq_start_race = 0;
        events_block(CTL);
        irq_races++;
    }
}
static void fm1_irq_on(void) {}
static void lcd_sync(void) {}
static void lcd_power(uint32_t s) { (void)s; }   /* (MENU > SCREEN OFF: lcd.c) */
static void lcd_wake_now(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{ (void)x; (void)y; (void)w; (void)h; (void)p; }
#define FELUCCA_FLASH 1
#include "../firmware/src/gfx.c"
#include "../firmware/src/panel.c"
#include "../firmware/src/ui.c"
#include "../firmware/src/menu_items.c"
static void panel_setup(void) {}

static uint8_t nor[0x100000], flash_ok = 1;
static uint32_t flash_jedec __attribute__((unused)) = 0x856014u;   /* (Guru-600 1.4.3: the id read at boot, project.c) */
static int erase_error, fail_after = -1;
static uint32_t erases, as_erases;               /* (as_erases: the autosave's two sectors, 0xE5000 / 0xE6000) */
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off)
{
    erases++;
    as_erases += off >= 0xE5000u && off < 0xE7000u;
    if (erase_error) return -8;
    memset(nor + off, 0xFF, 4096);
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t i;
    if (fail_after == 0) return -9;
    if (fail_after > 0) fail_after--;
    for (i = 0; i < n; i++) nor[off + i] &= s[i];
    return 0;
}
static uint32_t irq_save(void) { return 0; }
static void irq_restore(uint32_t f) { (void)f; }
static uint32_t fl_jedec_ram(void) { return 0; }
static void fl_plain_window_init(void) {}
#define FL_FAR(fn) (fn)
#include "../firmware/src/storage.c"
#include "../firmware/src/upreset.c"
#include "../firmware/src/project.c"
#include "lists_real.h"                   /* (Guru-600 1.8) */


static void reset(void)
{
    memset(nor, 0xFF, sizeof nor);
    memset(&song, 0, sizeof song);
    memset(trk, 0, sizeof trk);
    memset(&chain, 0, sizeof chain);
    chain_defaults(&chain_config);
    proj_one_s = 0xFFu;   /* (1.8: the projects' store; no copy in RAM) */
    memset(up_bank, 0, sizeof up_bank);
    memset(&settings, 0, sizeof settings);
    memset(&ui, 0, sizeof ui);
    panel = PANEL_DEFAULT;
    host_tracks_init();
    fm1_ms = 0;
    transport_req = 0;
    flash_ok = 1;
    proj_store_boot();                             /* (1.8: the projects' store on the erased flash) */
}
static int bad;
static void check(const char *what, int ok) { printf("conv: %-84s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
static void notes(uint32_t k, uint32_t base)
{
    memset(trk[k].step, 0, sizeof trk[k].step);
    for (uint32_t i = 0; i < 4u; i++) put_step(&trk[k], i, 1, (const uint8_t[]){(uint8_t)(base + i)}, ST_NOTE, 0);
    trk[k].p[P_SLEN] = 4;
}
static int has(uint32_t k, uint32_t base)
{
    for (uint32_t i = 0; i < 4u; i++)
        if (trk[k].step[i].n != 1u || trk[k].step[i].note[0] != base + i) return 0;
    return 1;
}
/* the music now, written as firmware before 1.8 wrote it (no lists: its chain) into slot s, or the autosave (s 4) */
static void save_old(uint32_t s, const chain_config_t *c)
{
    project_capture(&proj_scratch);
    proj_scratch.has_lists = 0;
    proj_scratch.chain = *c;
    proj_scratch.sum = proj_sum(&proj_scratch);
    proj_pack(&proj_wire, &proj_scratch);
    st_save(s < 4u ? OBJ_PROJECT0 + s : OBJ_AUTOSAVE, &proj_wire, sizeof proj_wire);
}
static uint32_t id_with(uint32_t base)               /* the pool's pattern whose 4 steps are base .. base + 3, PL_N none */
{
    pt_t p;
    for (uint32_t id = 0; id < PL_N; id++) {
        if (!pool_used(id) || pt_load(&p, id, &trk[0])) continue;
        uint32_t i;
        for (i = 0; i < 4u && p.step[i].n == 1u && p.step[i].note[0] == base + i; i++)
            ;
        if (i == 4u) return id;
    }
    return PL_N;
}

int main(void)
{
    chain_config_t none, song3;
    uint32_t a, b, c, k, used = 0;
    reset();
    settings_init();
    pool_boot();
    chain_defaults(&none);
    /* slot A: T1 60.., T2 70.., no song */
    notes(0, 60); notes(1, 70);
    save_old(0, &none);
    /* slot B: T1 80.., T2 70.. (the same as A's T2), a song: A 2x, B, a silent lane for T2 in the third section */
    notes(0, 80); notes(1, 70);
    chain_defaults(&song3);
    song3.count = 3;
    song3.row[0] = chain_row_of(0, 2);
    song3.row[1] = chain_row_of(1, 1);
    song3.row[2] = chain_row_of(1, 1);
    song3.row[2].slot[1] = CHAIN_SILENT;
    save_old(1, &song3);
    /* the autosave: T1 90.., before 1.8 too */
    notes(0, 90); memset(trk[1].step, 0, sizeof trk[1].step);
    save_old(4, &none);
    proj_store_boot();                               /* (power-on: the four projects of before move to the store) */
    check("three stores of before 1.8: no lists", proj_import(&proj_scratch, proj_get(0), sizeof(project_store_t)) &&
          !proj_scratch.has_lists && !pool_used(0));

    lists_convert_boot();
    a = id_with(60); b = id_with(70); c = id_with(80);
    for (k = 0; k < PL_N; k++) used += pool_used(k);
    check("power-on: the tracks' steps in the pool, the same bytes once (A's T2 = B's T2)", a < PL_N && b < PL_N && c < PL_N &&
          used == 3u);
    proj_import(&proj_scratch, proj_get(0), sizeof(project_store_t));
    check("slot A: its lists, T1 on A = its pattern, T2 on A = its, SONG OFF", proj_scratch.has_lists &&
          proj_scratch.lists.pat[0][0] == a + 1u && proj_scratch.lists.pat[1][0] == b + 1u && !proj_scratch.lists.pat[0][1] &&
          proj_scratch.lists.song == SONG_OFF && !proj_scratch.lists.cur[0]);
    proj_import(&proj_scratch, proj_get(1), sizeof(project_store_t));
    {
        const lists_t *l = &proj_scratch.lists;
        check("slot B: the song's sections its entries (T1: A's 2x, its own, its own)", proj_scratch.has_lists &&
              l->pat[0][0] == a + 1u && l->reps[0][0] == 1u && l->pat[0][1] == c + 1u && l->pat[0][2] == c + 1u &&
              !l->pat[0][3]);
        check("  T2: its pattern twice (the same as A's), then a rest (the silent lane)", l->pat[1][0] == b + 1u &&
              l->pat[1][1] == b + 1u && l->pat[1][2] == ENT_REST);
        check("  T3, T4 (no steps): rests", l->pat[2][0] == ENT_REST && l->pat[3][2] == ENT_REST);
        check("  each track on the entry of its own pattern (T1 on B)", l->cur[0] == 1u && l->cur[1] == 0u);
    }
    check("slot B stored: an empty chain where firmware before reads one (it still loads it)",
          proj_get(1)->raw[68u + NTRK * (PROJ_NP_KEPT + 2u + NSTEP * 9u)] == 0u);

    {   /* for the reader of firmware before (tests/read17.c, built against 1.7's sources): slot B as 1.8 stored it */
        FILE *f = fopen(getenv("CONV_DUMP") ? getenv("CONV_DUMP") : "/dev/null", "wb");
        if (f) { fwrite(proj_get(1)->raw, 1, sizeof(project_store_t), f); fclose(f); }
    }
    /* load B: T1 its own pattern (entry B) */
    memset(trk[0].step, 0, sizeof trk[0].step);
    project_load(1);
    check("load B: T1 on its entry B, the pattern's notes; the lists the project's", lists.cur[0] == 1u && has(0, 80) &&
          trk_pat[0] == c && lists.pat[0][0] == a + 1u);
    /* a save and a load keep them */
    lists.reps[0][1] = 5;
    project_save_as(2, "KEEP");
    lists.reps[0][1] = 0;
    project_load(2);
    check("a save and a load keep the lists (REPS 6x on T1 B)", lists.reps[0][1] == 5u && lists.cur[0] == 1u && has(0, 80));
    /* the autosave of before */
    k = (uint32_t)autosave_boot(1);
    check("the autosave of before: restored, its T1 a pattern on its entry A", k == 1u && lists.pat[0][0] && has(0, 90) &&
          trk_pat[0] < PL_N);
    printf(bad ? "CONV TEST FAILED\n" : "conv: all checks ok\n");
    return bad != 0;
}
