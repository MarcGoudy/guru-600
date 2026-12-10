/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Marc Massé */
/* Guru-600 1.8: a station learns where a peer is from a frame it sent us (wifi_ip.c), so its replies go there and not to
 * the access point (the Wi-Fi MIDI session's answers lost for minutes after a power-on) */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../firmware/radio/wifi/wifi_ip.h"
static void rnd(uint8_t *o, uint8_t n) { while (n--) o[n] = (uint8_t)n; }
static uint8_t tx[1600];
int main(void)
{
    static struct wifi_ip w;
    const uint8_t me[6] = {0x72,0x65,0xcd,0x8d,0x11,0x6f}, ap[6] = {0x02,0xaa,0xaa,0xaa,0xaa,0xaa}, mac[6] = {0x3c,0x22,0xfb,0x01,0x02,0x03};
    uint8_t f[128] = {0};
    uint32_t n, us = 0xC0A80183u, them = 0xC0A80132u, bad = 0;
    wifi_ip_init(&w, me, ap, rnd);
    w.ip = us; w.gw = 0xC0A80101u;
    /* avant : une réponse au Mac part vers la borne */
    n = wifi_ip_send_udp(&w, 5004, them, 5004, (const uint8_t *)"ok", 2, tx);
    printf("avant : vers %02x:..:%02x\n", tx[16], tx[21]);
    /* un paquet UDP du Mac (FromDS : addr1 nous, addr2 la borne, addr3 le Mac) */
    f[0] = 0x08; f[1] = 0x02;
    memcpy(f + 4, me, 6); memcpy(f + 10, ap, 6); memcpy(f + 16, mac, 6);
    uint8_t *l = f + 24; l[0] = 0xAA; l[1] = 0xAA; l[2] = 0x03; l[6] = 0x08; l[7] = 0x00;
    uint8_t *ip = l + 8; ip[0] = 0x45; ip[2] = 0; ip[3] = 30; ip[8] = 64; ip[9] = 17;
    ip[12] = them >> 24; ip[13] = them >> 16; ip[14] = them >> 8; ip[15] = them;
    ip[16] = us >> 24; ip[17] = us >> 16; ip[18] = us >> 8; ip[19] = us;
    uint8_t *u = ip + 20; u[0] = 0x13; u[1] = 0x8c; u[2] = 0x13; u[3] = 0x8c; u[5] = 10;
    uint32_t tl = 0;
    (void)wifi_ip_rx_frame(&w, f, 24 + 8 + 30, 0, tx, &tl);
    n = wifi_ip_send_udp(&w, 5004, them, 5004, (const uint8_t *)"ok", 2, tx);
    int ok = n && !memcmp(tx + 16, mac, 6);
    printf("après : vers %02x:..:%02x -> %s\n", tx[16], tx[21], ok ? "le Mac (ok)" : "PAS le Mac (ÉCHEC)");
    return !ok;
}
