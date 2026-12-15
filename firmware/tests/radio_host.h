/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.7's radio on the host tests: radio_hooks.h's declarations (GURU_RADIO 1, as the device builds) with
 * stand-ins for radio_guru.c, which the host does not build: no Bluetooth device, no network, LINK never joined */
#ifndef GURU_RADIO_HOST
#define GURU_RADIO_HOST
#define GURU_RADIO 1
#include "../firmware/src/radio_hooks.h"
static void nw_out_tap(uint32_t pkt) { (void)pkt; }
static int nw_frame(const uint8_t *f, uint32_t n) { (void)f; (void)n; return 0; }
static const char *nw_row(uint32_t k) { (void)k; return "--"; }
static uint32_t nw_wifi_get(void) { return 0; }
static void nw_wifi_set(uint32_t v) { (void)v; }
static uint32_t nw_sig(void) { return 0; }
static void nw_bt_answer(int yes) { (void)yes; }
static uint32_t nw_head(void) { return 0; }
static uint32_t kb_n(void) { return 1; }
static uint32_t kb_get(void) { return 0; }
static const char *kb_row(uint32_t v) { (void)v; return "BT OFF"; }
static void kb_put(uint32_t v) { (void)v; }
#endif
