/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: the pattern pool, the patterns and the lists in a host test that builds the firmware (LISTS_REAL before
 * hostsim.c; this after project.c and storage.c). A test without the flash (FELUCCA_FLASH 0) gets a RAM NOR for the
 * pool's sectors */
#if !FELUCCA_FLASH && !defined(LISTS_RAM_NOR)
#define LISTS_RAM_NOR 1
static uint8_t lists_nor[0x100000];
static int lists_nor_init;
static void lists_nor_up(void) { if (!lists_nor_init) { memset(lists_nor, 0xFF, sizeof lists_nor); lists_nor_init = 1; } }
static int st_read(uint32_t off, void *dst, uint32_t n) { lists_nor_up(); memcpy(dst, lists_nor + off, n); return 0; }
static int st_erase(uint32_t off) { lists_nor_up(); memset(lists_nor + off, 0xFF, 4096); return 0; }
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    lists_nor_up();
    for (uint32_t i = 0; i < n; i++) lists_nor[off + i] &= s[i];
    return 0;
}
#ifndef ST_MAGIC
#include "../firmware/src/storage.c"
#endif
#endif
#ifndef CRS_MAGIC
#include "../firmware/src/lz.c"
#include "../firmware/src/crs.c"
#endif
#include "../firmware/src/pool.c"
#include "../firmware/src/pattern.c"
#include "../firmware/src/lists.c"
