/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* FELUCCA memory map.
 * Code + constants execute in place from XIP (app.bin offset 0 = 0x02000120).
 * 0x01C00000..0x01C06000 holds .ram_text (code that must run while the flash
 * is busy: the flash driver), then .c1_text (the second core's waiting loop, hal/fm1_cpu1.h: an idle core 1 never
 * fetches from the flash), then .ramtab (the smooth tables, packed in flash and unpacked there by fm1_cstart:
 * tools/tabpack.py; NOLOAD); 0x01C06000..0x01C08000 stays for RAM-run debug.
 * RAM  : .data/.bss (72 KiB): what the audio and key-scan interrupts touch, small variables
 * POOL : big zero-initialised buffers (FX lines, canvases, the parts' engine memory, the main loop's work
 *        buffers), section .pool. The same SRAM: the RAM / POOL boundary only splits the budget (1.5: 96 / 336
 *        KiB -> 72 / 360 KiB); tools/build.py reads both lengths from here
 * STACKS with 256-byte guard bands; NOINIT survives resets and UBOOT entry.
 * 0x01C7FD50.. is reserved: boot_info, boot-state mailbox, vector table. */
MEMORY
{
    XIP    (rx)  : ORIGIN = 0x02000120, LENGTH = 0x9AFBC   /* Guru-600 1.7: the app area to 0xA0000 (fm1pkg_make app_slot) */
    RAMTEXT (rwx): ORIGIN = 0x01C00000, LENGTH = 0x6000
    RAM    (rwx) : ORIGIN = 0x01C08000, LENGTH = 82K       /* Guru-600 1.7: +10 KiB from the main stack, for the radio */
    POOL   (rw)  : ORIGIN = 0x01C1C800, LENGTH = 0x5A600   /* (1.7: moved up, as big; ends at _guard0) */
    NOINIT (rw)  : ORIGIN = 0x01C7C000, LENGTH = 0x3D50
    DBG    (rw)  : ORIGIN = 0x01C06000, LENGTH = 0x1F00    /* Guru-600 1.7: the old RAM-run debug room (0x01C07F00: crt0's
                                                        * STATUS stays): the radio's log and breadcrumb (.noinit.ble) */
}
SECTIONS
{
    .text : { KEEP(*(.text.crt0)) *(.text*) *(.rodata*) . = ALIGN(4); _etext = .; } > XIP
    .ram_text : { _rt_start = .; KEEP(*(.ram_text*)) . = ALIGN(4); _rt_end = .; } > RAMTEXT AT > XIP
    _rt_load = LOADADDR(.ram_text);
    .c1_text : { _c1_start = .; KEEP(*(.c1_text*)) . = ALIGN(4); _c1_end = .; } > RAMTEXT AT > XIP
    _c1_load = LOADADDR(.c1_text);
    .ramtab (NOLOAD) : { . = ALIGN(4); _ramtab_start = .; *(.ramtab*) . = ALIGN(4); _ramtab_end = .; } > RAMTEXT
    .data : { . = ALIGN(4); _data_start = .; *(.data*) *(.sdata*) . = ALIGN(4); _data_end = .; } > RAM AT > XIP
    _data_load = LOADADDR(.data);
    .bss (NOLOAD) : { _bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > RAM
    .pool (NOLOAD) : { _pool_start = .; *(.pool*) . = ALIGN(4); _pool_end = .; } > POOL
    .noinit_ble (NOLOAD) : { *(.noinit.ble*) } > DBG   /* (before .noinit: the first match takes them) */
    .noinit (NOLOAD) : { *(.noinit*) } > NOINIT
    /* Guru-600 1.7: the stacks measured in the emulator (7/12: main 5.7 KiB at most, interrupts 0.7 KiB, over play,
     * pages, menus, SAVE, presets, editor SysEx): main 24 -> 14 KiB, interrupts 8 -> 6 KiB, each still behind its
     * guard band (fm1_guard.h: a write there stops the unit) */
    _guard0 = 0x01C76E00; _ustack_lo = 0x01C76F00; _ustack_top = 0x01C7A700;
    _guard1 = 0x01C7A700; _sstack_lo = 0x01C7A800; _sstack_top = 0x01C7C000;
    /DISCARD/ : { *(.comment) *(.note*) }
}
