/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.7: what the parts included before the radio (usb.c, audio.c, main.c's timer) need of it
 * (radio_guru.c, included after the storage). GURU_RADIO 0 builds the Guru-600 without it, as 1.6. */
#ifndef GURU_RADIO
#define GURU_RADIO 1
#endif
#if GURU_RADIO
#define FL_UID 1                                /* (hal/fm1_flash.h fl_uid_ram: the Bluetooth address, plat_chip_uid) */
static volatile uint8_t radio_quiet;            /* (radio.c's: the radio calibrating, ~1 s: the timer only counts the
                                                 * milliseconds and the render gives silence, nothing read from the flash) */
static void nw_out_tap(uint32_t pkt);           /* MIDI out (usb.c midi_out_event) to Bluetooth MIDI too */
static int nw_frame(const uint8_t *f, uint32_t n);   /* editor.c: the network from the editor (F0 7D 4E 57 ..) */
static int nw_sysex_out(const uint8_t *p, uint32_t n);   /* (1.8) usb.c ota_wire_send: an editor's reply over Wi-Fi MIDI */
#define CK_LINK 4u                              /* song.g[G_CLOCK] LINK (params.c N_CLOCK), and its pulses' source */
static volatile uint8_t lk_req;                 /* seq.c events_block: PLAY (1) / STOP (2) in LINK, the session's */
static const char *nw_row(uint32_t k);          /* MENU > NETWORK (menu_items.c): NETWORK ADDRESS PASSWORD LINK */
static uint32_t nw_wifi_get(void);              /* .. WIFI: 0 OFF, 1 JOIN, 2 HOTSPOT */
static void nw_wifi_set(uint32_t v);
static uint32_t nw_sig(void);                   /* (ui_menu.c: the rows redrawn as the network changes) */
static void nw_bt_answer(int yes);              /* (ui_input.c: TURN ON BLUETOOTH? answered) */
static uint32_t kb_n(void);                     /* (1.9) MENU > NETWORK > KEYBOARD: the row's values (OFF, the devices) */
static uint32_t kb_get(void);
static const char *kb_row(uint32_t v);
static void kb_put(uint32_t v);
static uint32_t nw_head(void);                  /* (ui_draw.c: the header's icons) Wi-Fi 0 none, 1..3 its signal, 4 the hotspot
                                                 * up; + 8: a Bluetooth MIDI device connected */
#else
#define nw_frame(f, n) 0
#define CK_LINK 0xFFu
static volatile uint8_t lk_req;
#define radio_quiet 0
#define nw_out_tap(pkt) ((void)(pkt))
#define nw_sysex_out(p, n) (-1)
static void radio_quick(void) {}
#endif
