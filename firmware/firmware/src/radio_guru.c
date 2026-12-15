/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 PolarPatch (Arctic Scream 2.1.9: radio_arctic.c, the way the radio is wired, this file started from)
 * Copyright (C) 2026 Marc Massé (Guru-600) */
/* Guru-600 1.7: Bluetooth MIDI on Optimist's own stack (Henri David), as fm1-base carries it (Charles Vestal; MPL-2.0):
 * firmware/radio/ holds its files unchanged (radio/README.md says from where), this file wires them to the Guru-600 in
 * place of fm1-base's own platform (device/plat_fm1.c, main_fm1.c), as Arctic Scream's radio_arctic.c does to its own.
 * Nothing of JieLi's is linked; no task, no shim: the stack runs in the radio's two interrupts (priority 2, under the
 * audio's 3 and the timer's 4) and the main loop (radio_poll, main.c).
 *   started once the power-on screen is over (3 s at least: a calibration during the boot reset Arctic Scream)
 *   the render is held (silence) for the first second of the radio's start: its calibration draws a lot of current
 *   and what is read from the flash meanwhile may come back wrong (radio.c radio_quiet; main.c, audio.c)
 *   MIDI out: everything USB-MIDI sends (usb.c midi_out_event), channel and real-time messages, to Bluetooth MIDI too;
 *   MIDI in: Bluetooth MIDI's messages go where USB's and TRS's go (usb.c midi_enqueue, source 3)
 *   what the radio keeps (its address) sits in its own sector, [0xF3000, 0xFC000) (hal/fm1_flash.h FL_EXT) */

#define FM1B_BLE 1
#define FM1B_BLE_OWN 1
#define FM1B_BLE_CENTRAL 1                      /* Guru-600 1.9: a Bluetooth MIDI keyboard on the FM-1 (MENU > NETWORK >
                                                 * KEYBOARD), with pairing (BLE_CENTRAL 1) */
#define FM1B_WIFI 1
#define FM1B_WIFI_OWN 1
#define FM1B_LINK 1
#define FM1B_WIFI_AP 1
#define FM1_RF_WIFI_IQ 1
#define FM1B_WIFI_MEM 1                         /* Link's node and the access point's state: blocks lent from the DBG
                                                 * area (radio_on), not static RAM (app.ld .noinit_ble) */
#define BLE_DIAG 0                              /* (the stack's counters and rings: a console's, none here; 2.4 KB
                                                 * of RAM and of flash) */
#define BLE_DEVICE_NAME "Guru-600"              /* "Guru-600 XXXX": this FM-1's own four digits */
enum { OBJ_BLE = 1, OBJ_WIFI = 2 };
#define PLAT_NO_PANEL 1                         /* (plat.h: the panel's names are panel.c's here) */
#define clamp plat_clamp                        /* (plat.h's own; the Guru-600 has its own clamp) */
#pragma push_macro("LED_PLAY_GREEN")            /* (ui_input.c's stays the Guru-600's) */
#undef LED_PLAY_GREEN
#include "plat.h"
#undef LED_PLAY_GREEN
#pragma pop_macro("LED_PLAY_GREEN")
#undef clamp

/* ---- plat.h: what the stack asks of the platform */
uint32_t plat_ticks24(void) { return fm1_ticks(); }
uint32_t plat_ms(void) { return fm1_ms; }
uint32_t plat_lock(void) { return irq_save(); }   /* (it nests: hal/fm1_flash.h) */
void plat_unlock(uint32_t f) { irq_restore(f); }
static uint8_t flash_uid[16];
static uint8_t flash_uid_ok;
const uint8_t *plat_chip_uid(void)
{
    if (!flash_ok) return 0;
    if (!flash_uid_ok) {
        uint32_t f = plat_lock();
        flash_uid_ok = FL_FAR(fl_uid_ram)(flash_uid) == 0;
        plat_unlock(f);
    }
    return flash_uid_ok ? flash_uid : 0;
}
int plat_dev_id(void) { return plat_uid_hash16(plat_chip_uid()); }
static uint32_t nw_ble_in_n, nw_ble_in_t;       /* (Bluetooth MIDI in: counted, its last time) */
uint32_t plat_midi_count(int port, int out) { return port == PORT_BLE && !out ? nw_ble_in_n : 0u; }
uint32_t plat_midi_ago(int port, int out) { return port == PORT_BLE && !out && nw_ble_in_n ? fm1_ms - nw_ble_in_t : 0xFFFFFFFFu; }

/* ---- the radio's records: a sector each in [0xF3000, 0xFC000), [magic][length][crc32] then the bytes */
#define RS_SECTOR(obj) (FL_EXT_HI - 0x9000u + ((obj) - 1u) * 0x1000u)   /* OBJ_BLE 0xF3000, OBJ_WIFI 0xF4000 */
#define RS_MAGIC 0x47524431u                    /* "GRD1" */
#define RS_MAX 0x400u
int plat_store_load(uint32_t obj, void *dst, uint32_t max)
{
    uint32_t h[3];
    if (!flash_ok || obj < OBJ_BLE || obj > OBJ_WIFI || st_read(RS_SECTOR(obj), h, sizeof h) || h[0] != RS_MAGIC ||
        h[1] > max || h[1] > RS_MAX)
        return -1;
    if (st_read(RS_SECTOR(obj) + sizeof h, dst, h[1]) || st_crc32(dst, h[1]) != h[2])
        return -1;
    return (int)h[1];
}
static uint8_t rs_buf[RS_MAX + 12u] PLAT_POOL;
int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    uint32_t h[3];
    if (!flash_ok || obj < OBJ_BLE || obj > OBJ_WIFI || len > RS_MAX)
        return -9;
    h[0] = RS_MAGIC, h[1] = len, h[2] = st_crc32(src, len);
    memcpy(rs_buf, h, sizeof h);
    memcpy(rs_buf + sizeof h, src, len);
    if (st_erase(RS_SECTOR(obj)) || st_prog(RS_SECTOR(obj), rs_buf, sizeof h + len))
        return -9;
    return 0;
}

uint32_t nw_rx_prot, nw_rx_plain;              /* (wifi_own.c wl_rx: keyed, data frames with / without the Protected bit) */
/* ---- the stack */
static void plat_yield_radio(void);
void plat_yield(void) { plat_yield_radio(); }
#include "radio.c"
#if FM1B_WIFI
#include "wifi_own.c"
#endif
#if FM1B_WIFI_MEM                               /* (the DBG area: never zeroed by crt0, radio_on zeroes them) */
static uint64_t lk_blk[(sizeof(struct lk_node) + 7u) / 8u] __attribute__((section(".noinit.ble")));
static uint64_t wa_blk[(sizeof(struct wa_mem) + 7u) / 8u] __attribute__((section(".noinit.ble")));
#endif

/* ---- the Guru-600's side */
static uint8_t radio_wanted;                    /* the radio started (radio_on) */
static volatile uint8_t nw_ble_out;             /* Bluetooth MIDI out: on while the radio runs */
static void plat_yield_radio(void) { fm1_wdt_feed(); }   /* (a wait inside the stack: the watchdog; the main loop polls) */
#if FM1B_WIFI
#define NO_RING 64u                             /* (1.8) what goes out to Wi-Fi MIDI, for nm_send (the main loop) */
static uint32_t no_buf[NO_RING];
static volatile uint32_t no_w, no_r;
static volatile uint8_t nm_live;                /* a Wi-Fi MIDI session is up */
#endif
static void nw_out_tap(uint32_t pkt)            /* usb.c midi_out_event: the main loop and the render */
{
    uint32_t f;
    if ((pkt & 15u) < 8u) return;               /* (SysEx and the rest stay on USB) */
#if FM1B_WIFI
    if (nm_live && no_w - no_r < NO_RING) {     /* (1.8) to the Wi-Fi MIDI session too */
        f = irq_save();
        no_buf[no_w % NO_RING] = pkt;
        RING_PUBLISH();
        no_w++;
        irq_restore(f);
    }
#endif
    if (!nw_ble_out) return;
    f = irq_save();
    ble_midi_tap(pkt, TO_BLE_HOST);
    irq_restore(f);
}
static void radio_on(void)                      /* the radio started, once */
{
    if (radio_wanted) return;
    radio_wanted = 1;
#if FM1B_WIFI_MEM
    memset(lk_blk, 0, sizeof lk_blk);
    memset(wa_blk, 0, sizeof wa_blk);
    plat_link_mem(lk_blk);
    plat_wifi_ap_mem(wa_blk);
#endif
    radio_boot_note();
    ble_start();
    nw_ble_out = 1;
}
#if FM1B_LINK
static void lk_tick(void);
#endif
static uint32_t nw_dhcp_t;                      /* (radio_poll: a failed DHCP's time, to ask again) */
static uint8_t nw_maxst;                        /* the furthest join step reached (wifi_own.c WC_*): nw_status */
static uint8_t nw_bt_on = 1;                    /* Bluetooth as last given to the radio (radio_on starts it) */
static uint8_t nw_asked;                        /* TURN ON BLUETOOTH? opened this power-on */
#if FM1B_WIFI
/* ---- Guru-600 1.8: MIDI over Wi-Fi (RTP-MIDI, Apple's "Network Session"). The session code below is Arctic Scream's
 * net.c nm_* (Copyright (C) 2026 PolarPatch, GPL-3.0-only; from FM-1 Again, app/net.h, GPL-3.0-or-later), as the
 * Guru-600 takes it: its name, its rings, and SysEx both ways (the editor without a cable: usb.c sysex_from_net, the
 * replies by nw_sysex_out), which Arctic Scream leaves on USB. With an address (MENU > NETWORK JOIN's network, or
 * HOTSPOT's own), the FM-1 looks for a session on the network (an mDNS question for _apple-midi._udp, from its own
 * port so the answer comes back to it) and invites the first it finds: a Mac's (Audio MIDI Setup's network session), an
 * iPhone's or iPad's (an app's). A computer may invite it too (its address, port 5004). Then what goes out on USB-MIDI
 * goes there too (nw_out_tap), and what comes from it plays as MIDI in does (midi_enqueue, source 3). No journal. */
#define NM_CTL 5004u                            /* the session's two ports: control, then data */
#define NM_DATA 5005u
#define NM_MDNS 0xE00000FBu                     /* 224.0.0.251:5353 */
enum { NM_OFF, NM_SEARCH, NM_INV_CTL, NM_INV_DATA, NM_UP };
static struct {
    uint8_t st, tries, open;
    uint32_t ip, addr;                          /* the peer's address; ours when the ports were opened */
    uint16_t pctl, pdata, seq;                  /* its ports; our RTP sequence */
    uint32_t token, ssrc, at, heard, ck_at;     /* (ms: the last thing sent, heard from it, the last sync) */
    uint16_t qid;
    uint16_t sxn;                               /* a SysEx message coming in pieces: its bytes so far */
} nms;
static const char NM_NAME[] = "Guru-600";
#define NM_RING 64u
static uint32_t nm_i_buf[NM_RING], nm_i_w, nm_i_r;   /* in (from wifi_poll), to midi_enqueue: both the main loop */
static uint8_t nm_buf[600], nm_tmp[256], nm_inst[256], nm_sx[512];   /* (main loop only) */

static uint8_t *nm_u16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; return p + 2; }
static uint8_t *nm_u32(uint8_t *p, uint32_t v) { p = nm_u16(p, v >> 16); return nm_u16(p, v & 0xFFFFu); }
static uint32_t nm_g16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t nm_g32(const uint8_t *p) { return nm_g16(p) << 16 | nm_g16(p + 2); }
static uint64_t nm_now(void)                    /* the session's clock: 100 us steps (shifts: no 64-bit multiply) */
{
    uint64_t t = fm1_ms;
    return (t << 3) + (t << 1);
}
static void nm_word(const char *w, uint16_t ours, uint16_t port, uint32_t token)   /* IN, OK, BY */
{
    uint8_t b[16 + sizeof NM_NAME], *p = b;
    p = nm_u16(p, 0xFFFFu);
    *p++ = (uint8_t)w[0];
    *p++ = (uint8_t)w[1];
    p = nm_u32(p, 2u);
    p = nm_u32(p, token);
    p = nm_u32(p, nms.ssrc);
    if (w[0] != 'B') {
        memcpy(p, NM_NAME, sizeof NM_NAME);
        p += sizeof NM_NAME;
    }
    plat_net_udp_send(ours, nms.ip, port, b, (uint32_t)(p - b));
}
static void nm_ck(uint32_t count, const uint8_t *in)   /* a clock sync: count 0 starts it, 1 and 2 answer */
{
    uint8_t b[36], *p = b;
    uint64_t t = nm_now();
    int i;
    p = nm_u16(p, 0xFFFFu);
    *p++ = 'C';
    *p++ = 'K';
    p = nm_u32(p, nms.ssrc);
    *p++ = (uint8_t)count;
    *p++ = 0, *p++ = 0, *p++ = 0;
    if (in) memcpy(p, in, 24);
    else memset(p, 0, 24);
    for (i = 0; i < 8; i++) p[8u * count + (uint32_t)i] = (uint8_t)(t >> (56 - 8 * i));
    plat_net_udp_send(NM_DATA, nms.ip, nms.pdata, b, sizeof b);
}
static void nm_lost(void)
{
    nms.st = nms.open ? NM_SEARCH : NM_OFF;
    nms.at = 0;
    nm_live = 0;
    nms.sxn = 0;
    no_r = no_w;
}
/* a name in an mDNS message, read through its pointers into o as it goes on the wire; its length, 0 bad */
static uint32_t nm_name(const uint8_t *m, uint32_t n, uint32_t at, uint8_t *o, uint32_t room, uint32_t *after)
{
    uint32_t len = 0, hops = 0;
    int jumped = 0;
    while (at < n) {
        uint32_t l = m[at];
        if ((l & 0xC0u) == 0xC0u) {
            if (at + 1 >= n || ++hops > 8) return 0;
            if (!jumped && after) *after = at + 2;
            jumped = 1;
            at = (l & 0x3Fu) << 8 | m[at + 1];
            continue;
        }
        if (l > 63u || at + 1 + l > n || len + 1 + l + 1 > room) return 0;
        memcpy(o + len, m + at, 1 + l);
        len += 1 + l;
        at += 1 + l;
        if (!l) {
            if (!jumped && after) *after = at;
            return len;
        }
    }
    return 0;
}
static void nm_ask(const uint8_t *name, uint32_t nlen, uint32_t type)   /* an mDNS question, answered to our port */
{
    uint8_t b[300], *p = b;
    if (nlen + 16 > sizeof b) return;
    p = nm_u16(p, nms.qid);
    p = nm_u16(p, 0);
    p = nm_u16(p, 1);
    p = nm_u32(p, 0);
    p = nm_u16(p, 0);
    memcpy(p, name, nlen);
    p += nlen;
    p = nm_u16(p, type);
    p = nm_u16(p, 0x8001u);                     /* IN, an answer to us alone */
    plat_net_udp_send(NM_CTL, NM_MDNS, 5353, b, (uint32_t)(p - b));
}
static void nm_mdns(uint32_t src, const uint8_t *m, uint32_t n)   /* an answer: the session's port (SRV), or ask it */
{
    uint32_t i, at = 12, cnt, ilen = 0;
    if (n < 12 || nm_g16(m) != nms.qid || !(m[2] & 0x80u) || nms.st != NM_SEARCH) return;
    for (i = nm_g16(m + 4); i; i--) {           /* the questions again */
        if (!nm_name(m, n, at, nm_tmp, sizeof nm_tmp, &at)) return;
        at += 4;
    }
    cnt = nm_g16(m + 6) + nm_g16(m + 8) + nm_g16(m + 10);
    for (i = 0; i < cnt && at < n; i++) {
        uint32_t type, rl;
        if (!nm_name(m, n, at, nm_tmp, sizeof nm_tmp, &at) || at + 10 > n) return;
        type = nm_g16(m + at);
        rl = nm_g16(m + at + 8);
        at += 10;
        if (at + rl > n) return;
        if (type == 33u && rl >= 6u) {          /* SRV: the control port; the address is the one that answered */
            nms.ip = src;
            nms.pctl = (uint16_t)nm_g16(m + at + 4);
            nms.pdata = (uint16_t)(nms.pctl + 1u);
            nms.st = NM_INV_CTL, nms.tries = 0, nms.at = 0;
            return;
        }
        if (type == 12u && !ilen)               /* PTR: the session's own name, to ask its SRV */
            ilen = nm_name(m, n, at, nm_inst, sizeof nm_inst, 0);
        at += rl;
    }
    if (ilen) nm_ask(nm_inst, ilen, 33u);
}
/* a SysEx message from Wi-Fi MIDI (the main loop) into the same frames as USB's (usb.c sysex_byte): not while USB is
 * in the middle of one (dropped: the editor asks again) */
static void sysex_from_net(const uint8_t *p, uint32_t n)
{
    uint32_t f = irq_save(), i;
    if (!usb.sx_on) {
        sx_from_net = 1;
        for (i = 0; i < n; i++) sysex_byte(p[i]);
        sx_from_net = 0;
    }
    irq_restore(f);
}
/* (Guru-600 1.8, 9/12: the emulator's first request lost) the Mac puts messages sent close together in one packet, and
 * the editor's frame (usb.c sx_frame) holds one at a time: the short ones wait here, in order, and go one a main-loop
 * pass as the frame is free (radio_poll); a long one (an upload's piece, sent alone) goes at once */
#define NQ_N 6u
#define NQ_LEN 64u
static uint8_t nq_buf[NQ_N][NQ_LEN], nq_len[NQ_N], nq_r, nq_w;
static void nq_put(const uint8_t *p, uint32_t n)
{
    if (n > NQ_LEN || (nq_r == nq_w && !sx_ready)) {   /* (long, or nothing waits and the frame is free: at once) */
        sysex_from_net(p, n);
        return;
    }
    if ((uint8_t)(nq_w - nq_r) >= NQ_N)
        return;                                  /* (full: dropped, as before) */
    memcpy(nq_buf[nq_w % NQ_N], p, n);
    nq_len[nq_w % NQ_N] = (uint8_t)n;
    nq_w++;
}
static void nq_pump(void)                        /* radio_poll: the next one, once the frame is free */
{
    if (nq_r != nq_w && !sx_ready) {
        sysex_from_net(nq_buf[nq_r % NQ_N], nq_len[nq_r % NQ_N]);
        nq_r++;
    }
}
/* (Guru-600) the SysEx bytes in a command list: F0 .. F7 whole, or in pieces (F0 .. F0, F7 .. F0, F7 .. F7); a whole
 * message goes to the editor's frames (usb.c sysex_from_net) */
static uint32_t nm_sysex(const uint8_t *b, uint32_t at, uint32_t end)
{
    uint32_t s = at;
    int cont = b[at] == 0xF7u;                  /* (a piece after the first) */
    at++;
    while (at < end && b[at] != 0xF7u && b[at] != 0xF0u && b[at] != 0xF4u) at++;
    if (at >= end) { nms.sxn = 0; return end; }
    if (!cont) { nms.sxn = 0; nm_sx[nms.sxn++] = 0xF0u; }
    else if (!nms.sxn) return at + 1;            /* (a piece of one we did not see start) */
    for (s++; s < at && nms.sxn < sizeof nm_sx - 1u; s++) nm_sx[nms.sxn++] = b[s];
    if (b[at] == 0xF7u) {                       /* the end: the whole message */
        nm_sx[nms.sxn++] = 0xF7u;
        nq_put(nm_sx, nms.sxn);
        nms.sxn = 0;
    } else if (b[at] == 0xF4u)
        nms.sxn = 0;                             /* (cancelled) */
    return at + 1;
}
static void nm_midi_in(const uint8_t *b, uint32_t n)   /* the MIDI in a data packet, queued for radio_poll */
{
    uint32_t at, len, end, st = 0;
    int first = 1, z;
    if (n < 13 || (b[0] & 0xC0u) != 0x80u) return;
    at = 12u + 4u * (b[0] & 15u);
    if (at >= n) return;
    z = b[at] & 0x20;
    if (b[at] & 0x80u) {
        if (at + 1 >= n) return;
        len = (b[at] & 15u) << 8 | b[at + 1];
        at += 2;
    } else
        len = b[at++] & 15u;
    end = at + len < n ? at + len : n;
    while (at < end) {
        uint32_t d, c, k;
        if (!first || z)                        /* a delta time: up to four bytes */
            for (k = 0; k < 4u && at < end; k++)
                if (!(b[at++] & 0x80u)) break;
        first = 0;
        if (at >= end) break;
        if (b[at] == 0xF0u || (b[at] == 0xF7u && nms.sxn)) {   /* SysEx (Guru-600: to the editor) */
            at = nm_sysex(b, at, end);
            st = 0;
            continue;
        }
        if (b[at] & 0x80u) st = b[at++];
        if (st == 0xF0u || st == 0xF7u) {
            while (at < end && b[at] != 0xF7u && b[at] != 0xF0u && b[at] != 0xF4u) at++;
            at++;
            st = 0;
            continue;
        }
        if (!st) break;
        c = st >= 0xF8u || st == 0xF6u ? 0u : st == 0xF2u || st < 0xC0u || (st & 0xF0u) == 0xE0u ? 2u : 1u;
        if (at + c > end) break;
        d = (st >> 4) | st << 8;                /* (a USB-MIDI packet: its code index, as midi_enqueue takes it) */
        if (c > 0u) d |= (uint32_t)b[at] << 16;
        if (c > 1u) d |= (uint32_t)b[at + 1] << 24;
        if (st >= 0xF8u) d = 0xFu | st << 8;    /* (real time: one byte, CIN F) */
        at += c;
        if (st >= 0xF0u && st < 0xF8u) st = 0;
        if (nm_i_w - nm_i_r < NM_RING) nm_i_buf[nm_i_w++ % NM_RING] = d;
    }
}
static void nm_rx(void *ctx, uint32_t src, uint16_t sport, const uint8_t *p, uint32_t n, int64_t at_us)
{
    uint32_t data = (uint32_t)(uintptr_t)ctx;
    (void)at_us;
    if (!data && sport == 5353u) {
        nm_mdns(src, p, n);
        return;
    }
    if (n >= 4 && p[0] == 0xFF && p[1] == 0xFF) {   /* the session's words */
        if (p[2] == 'I' && p[3] == 'N' && n >= 16) {   /* invited: yes (one session: a new one takes its place) */
            if (!data || src != nms.ip) {
                nms.ip = src, nms.pctl = sport, nms.pdata = (uint16_t)(sport + 1u);
                nms.st = NM_INV_DATA, nms.tries = 0, nms.at = fm1_ms, nms.heard = fm1_ms;
                nm_live = 0;
            } else {
                nms.pdata = sport, nms.st = NM_UP, nms.ck_at = 0, nms.heard = fm1_ms;
                nm_live = 1;
            }
            nm_word("OK", data ? NM_DATA : NM_CTL, sport, nm_g32(p + 8));
            return;
        }
        if (src != nms.ip) return;
        nms.heard = fm1_ms;
        if (p[2] == 'O' && p[3] == 'K' && n >= 16 && nm_g32(p + 8) == nms.token) {
            if (nms.st == NM_INV_CTL)
                nms.st = NM_INV_DATA, nms.tries = 0, nms.at = 0;
            else if (nms.st == NM_INV_DATA && data)
                nms.st = NM_UP, nms.ck_at = 0, nm_live = 1;
        } else if ((p[2] == 'N' && p[3] == 'O') || (p[2] == 'B' && p[3] == 'Y'))
            nm_lost();
        else if (p[2] == 'C' && p[3] == 'K' && n >= 36 && data && p[8] < 2u)
            nm_ck(p[8] + 1u, p + 12);
        return;
    }
    if (data && src == nms.ip && nms.st == NM_UP) {
        nms.heard = fm1_ms;
        nm_midi_in(p, n);
    }
}
static void nm_header(uint8_t *b, uint32_t len)  /* an RTP-MIDI packet's 14 bytes: the long command list, B set */
{
    b[0] = 0x80, b[1] = 0x61;
    nm_u16(b + 2, nms.seq++);
    nm_u32(b + 4, (uint32_t)nm_now());
    nm_u32(b + 8, nms.ssrc);
    b[12] = (uint8_t)(0x80u | len >> 8);
    b[13] = (uint8_t)len;
}
static void nm_send(void)                       /* what went out since the last pass: one RTP-MIDI packet */
{
    uint8_t *b = nm_buf, *p = b + 14;
    uint32_t len, w = no_w;
    while (no_r != w) {
        uint32_t pk = no_buf[no_r % NO_RING], st = pk >> 8 & 0xFFu, c;
        if (st >= 0x80u && (st < 0xF0u || st >= 0xF8u)) {
            c = st >= 0xF8u ? 0u : (st & 0xF0u) == 0xC0u || (st & 0xF0u) == 0xD0u ? 1u : 2u;
            if (p + 2 + c > b + sizeof nm_buf) break;
            if (p != b + 14) *p++ = 0;          /* (a delta time of none) */
            *p++ = (uint8_t)st;
            if (c > 0u) *p++ = (uint8_t)(pk >> 16 & 0x7Fu);
            if (c > 1u) *p++ = (uint8_t)(pk >> 24 & 0x7Fu);
        }
        no_r++;
    }
    len = (uint32_t)(p - (b + 14));
    if (!len) return;
    nm_header(b, len);
    plat_net_udp_send(NM_DATA, nms.ip, nms.pdata, b, 14u + len);
}
/* (1.8) lcd.c lcd_blit, between the screen's parts (the main loop, out of radio_poll): what waits for the session goes
 * out now, not after the frame (a full redraw: ~45 ms). Sending only: nothing comes in here (no state changes mid-draw) */
static void nx_flush(void);
static void radio_quick(void)
{
    if (nm_live && nms.st == NM_UP) {
        if (no_r != no_w)
            nm_send();
        nx_flush();                              /* (the screen's strip just drawn, gathered) */
    }
}
/* (Guru-600) usb.c ota_wire_send, a request that came over Wi-Fi: the reply, F0 .. F7. 0 sent, -1 not.
 * (1.8, Screen and the emulator without a cable) a datagram is 512 bytes at most (wifi_own.c OWN_UDP_MAX), 498 of MIDI
 * after the header: a longer message goes in pieces, one a packet, as RTP-MIDI cuts SysEx (RFC 6295): F0 .. F0, then
 * F7 .. F0, then F7 .. F7 (the receiver joins them; usb.c's nm_sysex does the same for what comes in) */
#define NM_MAX 498u
/* (9/12, measured on the FM-1 while playing: ~240 packets a second, each with its own cost whatever its size, the FM-1
 * busy sending up to 0.7 s a second) the short messages are gathered into one packet, one after another (a delta time
 * of none between them, RFC 6295), sent when the next would not fit, between the screen's strips (radio_quick) and at
 * each main-loop pass (radio_poll): a tenth of the packets, or fewer */
static uint8_t nx_buf[14u + NM_MAX];
static uint32_t nx_len;
static uint32_t nx_us_all;                       /* (screen_mirror.c) us spent sending them, ever (wraps) */
static uint32_t nx_us16, nx_st_us;               /* (screen_mirror.c) us a byte on the air, 16ths, running mean; us sending */
static void nx_flush(void)
{
    if (nx_len && nm_live && nms.st == NM_UP) {
        uint32_t t0 = fm1_ticks(), us;
        nm_header(nx_buf, nx_len);
        plat_net_udp_send(NM_DATA, nms.ip, nms.pdata, nx_buf, 14u + nx_len);
        us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
        nx_st_us += us;
        nx_us_all += us;
        if (nx_len >= 128u) {
            uint32_t v = us * 16u / nx_len;
            nx_us16 = nx_us16 ? nx_us16 - nx_us16 / 8u + v / 8u : v;
        }
    }
    nx_len = 0;
}
static int nw_sysex_out(const uint8_t *p, uint32_t n)
{
    uint32_t i = 0;
    if (!nm_live || nms.st != NM_UP || n < 2u || p[0] != 0xF0u) return -1;
    if (n < NM_MAX) {                            /* short: gathered */
        if (nx_len && nx_len + 1u + n > NM_MAX) nx_flush();
        if (nx_len) nx_buf[14u + nx_len++] = 0;  /* (the delta time before a command after the first) */
        memcpy(nx_buf + 14u + nx_len, p, n);
        nx_len += n;
        return 0;
    }
    nx_flush();                                  /* (what was waiting first, in order) */
    nm_send();
    while (i < n) {
        uint8_t *o = nm_buf + 14;
        uint32_t k, len = 0, last;
        if (i) o[len++] = 0xF7u;                 /* (a piece after the first) */
        k = n - i;
        last = k <= NM_MAX - len;
        if (!last) k = NM_MAX - len - 1u;        /* (room for the F0 that says "more to come") */
        memcpy(o + len, p + i, k);
        len += k;
        i += k;
        if (!last) o[len++] = 0xF0u;
        nm_header(nm_buf, len);
        if (plat_net_udp_send(NM_DATA, nms.ip, nms.pdata, nm_buf, 14u + len)) return -1;
    }
    return 0;
}
static void nm_tick(void)                       /* main loop (radio_poll) */
{
    uint32_t now = fm1_ms, addr = radio_wanted && nw_wifi_get() ? plat_wifi_addr() : 0u;
    if (!nms.ssrc) nms.ssrc = 0x47360000u ^ now * 2654435761u;
    if (nms.open && addr != nms.addr) {           /* the network gone or changed: the ports go too */
        if (nms.st == NM_UP) nm_word("BY", NM_CTL, nms.pctl, nms.token);
        plat_net_udp_close(NM_CTL);
        plat_net_udp_close(NM_DATA);
        nms.open = 0;
        nm_lost();
    }
    if (addr && !nms.open) {
        if (plat_net_udp_open(NM_CTL, nm_rx, (void *)0) == 0 && plat_net_udp_open(NM_DATA, nm_rx, (void *)1) == 0) {
            nms.open = 1, nms.addr = addr, nms.st = NM_SEARCH, nms.at = 0;
        } else {
            plat_net_udp_close(NM_CTL);
            return;
        }
    }
    switch (nms.st) {
    case NM_SEARCH:                             /* ask every 2 s */
        if (!nms.at || now - nms.at >= 2000u) {
            static const uint8_t Q[] = "\013_apple-midi\004_udp\005local";
            nms.at = now;
            nms.qid = (uint16_t)(now | 1u);
            nm_ask(Q, sizeof Q, 12u);
        }
        break;
    case NM_INV_CTL:
    case NM_INV_DATA:                           /* invite, once a second, five times */
        if (!nms.at || now - nms.at >= 1000u) {
            if (nms.tries++ >= 5u) {
                nm_lost();
                break;
            }
            nms.at = now;
            if (nms.tries == 1u && nms.st == NM_INV_CTL) nms.token = now * 2246822519u + 1u;
            if (nms.st == NM_INV_CTL) nm_word("IN", NM_CTL, nms.pctl, nms.token);
            else nm_word("IN", NM_DATA, nms.pdata, nms.token);
        }
        break;
    case NM_UP:
        nm_send();
        if (!nms.ck_at || now - nms.ck_at >= 5000u) {   /* a sync every 5 s: its answers say it is there */
            nms.ck_at = now;
            nm_ck(0, 0);
        }
        if (now - nms.heard > 30000u) nm_lost(); /* nothing heard for 30 s: gone */
        break;
    default:
        break;
    }
}
#endif
static void kb_poll(void);                      /* (1.9: MENU > NETWORK > KEYBOARD, below) */
static void radio_poll(void)                    /* main.c: the main loop, every pass (and its UI wait) */
{
    uint32_t pkt, from, f, n = 0, bt = !(ui_prefs3 & (PREF_BT_OFF >> 24));
    if (!nw_asked && fm1_ms >= 3000u && !(ui_prefs3 & (PREF_BT_ASKED >> 24)) && !ui.confirm && !ui.menu) {
        nw_asked = 1;                           /* (once ever: the answer is kept, MENU > NETWORK changes it) */
        confirm_open(CF_BT, 0);
    }
    if (!radio_wanted) {                        /* (main.c calls it only once the power-on screen is over): the radio
                                                 * only for what uses it, else no start, no second of silence */
        if (fm1_ms >= 3000u && (bt || nw_wifi_get() || (uint32_t)song.g[G_CLOCK] == CK_LINK))
            radio_on();
        return;
    }
    if (bt != nw_bt_on || (!bt && plat_ble_connected() && (fm1_ms & 1023u) == 0u)) {
        nw_bt_on = (uint8_t)bt;                 /* (OFF given while it was starting: again, till it takes) */
        plat_ble_enable((int)bt);
    }
    nw_ble_out = (uint8_t)bt;
    ble_poll();
    kb_poll();                                  /* (1.9: MENU > NETWORK > KEYBOARD) */
#if FM1B_WIFI
    wifi_poll();
#endif
    while (bt && n++ < 32u && ble_midi_in(&pkt, &from)) {   /* Bluetooth MIDI in: channel and real-time messages */
        if ((pkt & 15u) < 8u)
            continue;
        f = irq_save();                         /* (midi_enqueue is the timer's too: USB, TRS) */
        midi_enqueue(pkt, 3u);
        irq_restore(f);
        nw_ble_in_n++;
        nw_ble_in_t = fm1_ms;
    }
#if FM1B_LINK
    lk_tick();
#endif
#if FM1B_WIFI
    nm_tick();                                  /* (1.8) Wi-Fi MIDI: the session, what goes out */
    nq_pump();                                  /* .. its SysEx waiting for the editor's frame */
    nx_flush();                                 /* .. and what was gathered to go out */
    n = 0;
    while (nm_i_r != nm_i_w && n++ < 32u) {     /* .. what came in: as MIDI in (source 3, as Bluetooth's) */
        pkt = nm_i_buf[nm_i_r++ % NM_RING];
        f = irq_save();
        midi_enqueue(pkt, 3u);
        irq_restore(f);
    }
    if (wc.st > nw_maxst && wc.st < WC_FAIL)    /* (the network's status: how far a join went) */
        nw_maxst = wc.st;
    if (wc.st == WC_UP && wl.on && wl.ip.dhcp_state == WIFI_IP_DHCP_FAILED) {   /* no address: asked again 3 s on (the */
        if (!nw_dhcp_t)                         /* stack stays failed, joined but without an address, for ever) */
            nw_dhcp_t = fm1_ms | 1u;
        else if (fm1_ms - nw_dhcp_t > 3000u) {
            nw_dhcp_t = 0;
            wl_send(wifi_ip_dhcp_start(&wl.ip, own_frame()));
            wl.ip.dhcp_t0 = own_us();
        }
    } else
        nw_dhcp_t = 0;
#endif
}

#if FM1B_LINK
/* ---- Ableton Link (Arctic Scream's net.c lk_*): CLK LINK (song.g[G_CLOCK] == CK_LINK, params.c N_CLOCK) runs Link and
 * plays on the session's beat. Its pulses go into the MIDI queue as a MIDI clock's would (source CK_LINK: seq.c
 * events_block), each when its time comes (the main loop: a few ms late at most, as USB's); the session's start at its
 * next bar (FA just before that pulse), its stop at once (FC). The tempo: another peer's comes to BPM, BPM turned goes
 * to the session (midi_clock_pulse leaves BPM alone in LINK). PLAY / STOP in LINK are the session's (lk_req) */
static struct {
    int64_t b;                                  /* the next pulse's beat (whole, in micro-beats) */
    int64_t fa_ub;                              /* the start's beat (-1: none waiting) */
    uint32_t k;                                 /* .. the next pulse's 24th in it */
    int32_t mpb, bpm;                           /* the session's tempo as last seen (us a beat); BPM as last told */
    uint8_t run, play, on;                      /* pulses going; the session's start / stop as last seen; Link asked */
} lk = {.fa_ub = -1};
static void lk_put(uint32_t st)
{
    uint32_t f = irq_save();
    midi_enqueue(0x0Fu | st << 8, CK_LINK);
    irq_restore(f);
}
static void lk_tick(void)
{
    int64_t now, b, ub, t, ph;
    int32_t mpb;
    uint32_t n, on = (uint32_t)song.g[G_CLOCK] == CK_LINK;
    int play;
    if (on != lk.on) {
        lk.on = (uint8_t)on;
        if (on)                                 /* (alone: our tempo is the session's) */
            plat_link_set_tempo(60000000 / clamp(song.g[G_BPM], 40, 240));
        plat_link_enable((int)on);
        lk.bpm = song.g[G_BPM], lk.mpb = 0, lk.play = 0;   /* (a session playing already: we at its next bar) */
    }
    if (!on || !plat_link_on()) {
        lk.run = 0, lk.fa_ub = -1, lk_req = 0;
        return;
    }
    if (lk_req) {
        plat_link_set_playing(lk_req == 1u);
        lk_req = 0;
    }
    now = plat_link_now();
    if ((b = plat_link_beat_at(now)) < 0)
        return;
    mpb = plat_link_mpb();
    if (mpb > 0 && lk.mpb && mpb != lk.mpb) {   /* another peer's tempo: ours */
        lk.mpb = mpb;
        song.g[G_BPM] = (int16_t)clamp((60000000 + mpb / 2) / mpb, 40, 240), lk.bpm = song.g[G_BPM];
    } else if (song.g[G_BPM] != lk.bpm || !lk.mpb) {   /* ours turned: the session's */
        if (song.g[G_BPM] != lk.bpm)
            plat_link_set_tempo(60000000 / clamp(song.g[G_BPM], 40, 240));
        lk.bpm = song.g[G_BPM], lk.mpb = plat_link_mpb();
    }
    if (!lk.run) {                              /* from the next pulse after now */
        ph = plat_link_phase(b, 1000000);
        lk.b = b - ph, lk.k = (uint32_t)(ph * 24 / 1000000) + 1u;
        if (lk.k >= 24u)
            lk.k = 0, lk.b += 1000000;
        if (lk.fa_ub >= 0) {                    /* (a start waiting: at the next bar of the beats as they are now) */
            ph = plat_link_phase(b, 4000000);
            lk.fa_ub = ph ? b - ph + 4000000 : b;
        }
        lk.run = 1;                             /* (not lk.play: a start asked just before a jump of the session's
                                                 * beats, as a peer joins, was missed: the FM-1 never started) */
    }
    play = plat_link_playing();
    if (play && !lk.play) {                     /* the session starts: we at its next bar */
        ph = plat_link_phase(b, 4000000);
        lk.fa_ub = ph ? b - ph + 4000000 : b;
    }
    if (!play && lk.play)                       /* .. stops: we too */
        lk.fa_ub = -1, lk_put(0xFCu);
    lk.play = (uint8_t)play;
    for (n = 0; n < 8u; n++) {                  /* the pulses due */
        ub = lk.b + (int64_t)((lk.k * 1000000u + 12u) / 24u);
        t = plat_link_time_at(ub);
        if (t > now)
            break;
        if (t < now - 200000) {                 /* (far behind: the main loop stood; on from now) */
            lk.run = 0;
            return;
        }
        if (lk.fa_ub >= 0 && ub >= lk.fa_ub)
            lk_put(0xFAu), lk.fa_ub = -1;       /* (START, then its downbeat) */
        lk_put(0xF8u);
        if (++lk.k >= 24u)
            lk.k = 0, lk.b += 1000000;
    }
}
#endif

#if FM1B_WIFI
/* ---- the network from the editor (USB SysEx F0 7D 4E 57 cmd .. F7, Arctic Scream's): 1 join: SSID 0 PASSWORD 0;
 * 2 forget them all; 3 the hotspot's password: PASSWORD 0 (none: a new one made); 4 the status only; 5 the mode: 0 OFF,
 * 1 JOIN (the networks given, the best one heard), 2 HOTSPOT (the FM-1 is the network). The answer: F0 7D 4E 57 cmd rc
 * then three lines (0 after each) F7. The password is never kept (its WPA2 key is), and wiped here once used */
static char *nw_s(char *o, const char *s)
{
    while (*s)
        *o++ = *s++;
    *o = 0;
    return o;
}
static char *nw_u(char *o, uint32_t v)
{
    char t[10];
    int i = 0;
    do t[i++] = (char)('0' + v % 10u), v /= 10u; while (v);
    while (i)
        *o++ = t[--i];
    *o = 0;
    return o;
}
static void nw_status(char *a, char *b, char *c, int diag)
{
    uint32_t ip;
    int st, m = plat_wifi_get_mode();
    char *p;
    *a = *b = *c = 0;
    if (!radio_wanted || radio_quiet) {
        nw_s(a, "THE RADIO IS STARTING");
        return;
    }
    if (m == WIFI_MODE_AP) {
        char nm[34], key[PLAT_WIFI_AP_KEY_MAX];
        int k = plat_wifi_ap_name(nm);
        nm[k > 0 && k < 33 ? k : 0] = 0;
        nw_s(nw_s(a, plat_wifi_ap_state() == WIFI_AP_UP ? "HOTSPOT " : "HOTSPOT STARTING "), nm);
        if (plat_wifi_ap_default_key(key))
            nw_s(nw_s(b, "PASSWORD "), key);
        else
            nw_s(b, "PASSWORD AS GIVEN");
    } else if (m == WIFI_MODE_AUTO) {
        st = plat_wifi_state();
        if (st == WIFI_CONNECTED && (ip = plat_wifi_ip()) != 0) {
            nw_s(nw_s(a, "JOINED "), plat_wifi_ssid());
            p = nw_u(b, ip & 255u), *p++ = '.', p = nw_u(p, ip >> 8 & 255u), *p++ = '.';
            p = nw_u(p, ip >> 16 & 255u), *p++ = '.', nw_u(p, ip >> 24);

        } else if (st == WIFI_FAILED)
            nw_s(a, "NOT JOINED"), nw_s(b, plat_wifi_why());
        else if (st == WIFI_JOINING || st == WIFI_ADDRESS)
            nw_s(nw_s(a, "JOINING "), plat_wifi_ssid());
        else {
            char s[34];
            nw_s(a, plat_wifi_saved(0, s) ? "LOOKING FOR THE NETWORK" : "NO NETWORK GIVEN YET");
        }
    } else
        nw_s(a, "WIFI OFF");
    if (diag && m == WIFI_MODE_AUTO && !(plat_wifi_state() == WIFI_CONNECTED && plat_wifi_ip())) {   /* (a join that fails:
                                                 * how far it went, and why: wifi_own.c WC_*, WCF_*) */
        p = nw_u(nw_s(c, "S"), wc.st), p = nw_u(nw_s(p, " M"), nw_maxst);
        p = nw_u(nw_s(p, " F"), wc.fails), p = nw_u(nw_s(p, " W"), wc.fail);
        p = nw_u(nw_s(nw_u(nw_s(p, " R"), nw_rx_prot), "/"), nw_rx_plain);
        p = nw_u(nw_s(p, " K"), wl.n_kept);
        p = nw_u(nw_s(nw_u(nw_s(p, " T"), wl.n_tx), "/"), wl.n_tx_err);
        nw_u(nw_s(nw_u(nw_s(p, " D"), (uint32_t)wl.ip.dhcp_state), "/"), wl.ip.dhcp_retries);
        return;
    }
#if FM1B_LINK
    if (lk.on && plat_link_on())
        nw_u(nw_s(c, "LINK PEERS "), plat_link_peers());
    else if (lk.on)
        nw_s(c, "LINK: WAITING FOR THE NETWORK");
#endif
}
static int nw_frame(const uint8_t *f, uint32_t n)   /* editor.c ed_service: 1 = a network frame, answered */
{
    static uint8_t out[400] PLAT_POOL;
    char a[40], b[80], c[80], ssid[33], pass[64];
    const char *L[3] = {a, b, c};
    uint32_t i, k, o = 0;
    int rc = -1;
    uint8_t cmd, diag;
    if (n < 4u || f[0] != 0x7Du || f[1] != 0x4Eu || f[2] != 0x57u)
        return 0;
    cmd = f[3] & 0x7Fu;
    diag = cmd == 4u && n > 4u && f[4] == 1u;
    if (!radio_wanted && f[3] == 1u)
        plat_wifi_mode(WIFI_MODE_AUTO);         /* (refused, the radio starting for it: asked again in a moment) */
    else if (f[3] == 1u) {
        for (i = 4u, k = 0; i < n && f[i] && k < 32u; i++)
            ssid[k++] = (char)f[i];
        ssid[k] = 0;
        for (i++, k = 0; i < n && f[i] && k < 63u; i++)
            pass[k++] = (char)f[i];
        pass[k] = 0;
        if (ssid[0]) {
            plat_wifi_mode(WIFI_MODE_AUTO);
            rc = plat_wifi_join(ssid, pass[0] ? pass : 0);
        }
        memset(pass, 0, sizeof pass);
    } else if (radio_wanted && f[3] == 2u) {
        char s[34];
        while (plat_wifi_saved(0, s))
            plat_wifi_forget(0);
        rc = 0;
    } else if (radio_wanted && f[3] == 3u) {
        for (i = 4u, k = 0; i < n && f[i] && k < 63u; i++)
            pass[k++] = (char)f[i];
        pass[k] = 0;
        if (k)
            rc = plat_wifi_ap_set(0, 0, pass);
        else
            plat_wifi_ap_forget(), rc = 0;
        memset(pass, 0, sizeof pass);
    } else if (f[3] == 4u)
        rc = 0;
    else if (f[3] == 6u) {                      /* 6 scan: the networks around (JOIN set if not: the scan is a station's) */
        if (plat_wifi_get_mode() != WIFI_MODE_AUTO)
            plat_wifi_mode(WIFI_MODE_AUTO);
        rc = radio_wanted ? plat_wifi_scan() : -1;
    } else if (f[3] == 7u) {                    /* 7 the networks heard, strongest first: the scans done (7 bits), then
                                                 * each: its name 0, -dBm, its security (0 other: not joinable, 1 WPA2, 2 open) */
        struct plat_wifi_ap ap;
        ota_frame_done();
        out[o++] = 0xF0u, out[o++] = 0x7Du, out[o++] = 0x4Eu, out[o++] = 0x57u, out[o++] = 7u;
        out[o++] = (uint8_t)(radio_wanted ? plat_wifi_scans() & 0x7Fu : 0u);
        for (i = 0; radio_wanted && i < 24u && plat_wifi_found_ap((int)i, &ap) && o + ap.ssid_len + 4u < sizeof out; i++) {
            if (!ap.ssid_len)
                continue;                       /* (a hidden network: no name to give) */
            for (k = 0; k < ap.ssid_len && k < 32u; k++)
                out[o++] = (uint8_t)(ap.ssid[k] & 0x7Fu ? ap.ssid[k] & 0x7Fu : '?');
            out[o++] = 0;
            out[o++] = (uint8_t)(-ap.rssi & 0x7F);
            out[o++] = ap.sec;
        }
        out[o++] = 0xF7u;
        (void)ota_wire_send(out, o);
        return 1;
    } else if (f[3] == 5u && n > 4u && f[4] < 3u) {   /* (the radio off: radio_poll starts it for the mode) */
        plat_wifi_mode(f[4] == 1u ? WIFI_MODE_AUTO : f[4] == 2u ? WIFI_MODE_AP : WIFI_MODE_OFF);
        rc = 0;
    }
    ota_frame_done();                           /* (the frame's buffer free before the answer: f no more read) */
    nw_status(a, b, c, diag);
    out[o++] = 0xF0u, out[o++] = 0x7Du, out[o++] = 0x4Eu, out[o++] = 0x57u;
    out[o++] = cmd, out[o++] = (uint8_t)(rc < 0 ? 1 : 0);
    for (k = 0; k < 3u; k++) {
        for (i = 0; L[k][i] && o < sizeof out - 4u; i++)
            out[o++] = (uint8_t)(L[k][i] & 0x7F);
        out[o++] = 0;
    }
    out[o++] = 0xF7u;
    (void)ota_wire_send(out, o);
    return 1;
}
#endif

/* ---- MENU > NETWORK (menu_items.c) and the power-on question */
static uint32_t nw_wifi_get(void)
{
    int m = plat_wifi_get_mode();
    return m == WIFI_MODE_AUTO ? 1u : m == WIFI_MODE_AP ? 2u : 0u;
}
static void nw_wifi_set(uint32_t v)             /* (radio_poll starts the radio for it, if it was off) */
{
    plat_wifi_mode(v == 1u ? WIFI_MODE_AUTO : v == 2u ? WIFI_MODE_AP : WIFI_MODE_OFF);
}
static uint32_t nw_sig(void)
{
    return radio_wanted ? (uint32_t)plat_wifi_state() * 7u + plat_wifi_ip() + (uint32_t)plat_wifi_ap_state() * 31u +
                          (lk.on && plat_link_on() ? plat_link_peers() * 131u + 1u : 0u) : 0u;
}
static const char *nw_row(uint32_t k)           /* 0 NETWORK, 1 ADDRESS, 2 PASSWORD, 3 LINK, 4 MIDI (1.8: the session) */
{
    static char s[34];
    char t[34];
    int m = plat_wifi_get_mode(), st = radio_wanted ? plat_wifi_state() : -1;
    uint32_t ip = st == WIFI_CONNECTED ? plat_wifi_ip() : 0u;
    char *p;
    s[0] = 0;
#if FM1B_WIFI
    if (k == 4u)
        return !radio_wanted || !nms.open ? "NO NETWORK" : nms.st == NM_UP ? "CONNECTED" :
               nms.st == NM_INV_CTL || nms.st == NM_INV_DATA ? "INVITING" : "SEARCHING";
#endif
    if (k == 3u)
        return (uint32_t)song.g[G_CLOCK] != CK_LINK ? "CLK NOT LINK" : !radio_wanted || !plat_link_on() ? "NO NETWORK" :
               !plat_link_peers() ? "ALONE" : (nw_u(s, plat_link_peers()), nw_s(s + str_len(s), " PEERS"), s);
    if (m == WIFI_MODE_AP) {
        if (k == 0u) {
            int n = radio_wanted ? plat_wifi_ap_name(s) : 0;
            s[n > 0 && n < 33 ? n : 0] = 0;
        } else if (k == 2u && radio_wanted && !plat_wifi_ap_default_key(s))
            nw_s(s, "AS GIVEN");
    } else if (m == WIFI_MODE_AUTO && radio_wanted) {
        if (k == 0u)
            nw_s(s, ip ? plat_wifi_ssid() : st == WIFI_FAILED ? "NOT FOUND" : st == WIFI_JOINING || st == WIFI_ADDRESS ?
                 "JOINING" : plat_wifi_saved(0, t) ? "SEARCHING" : "NONE GIVEN");
        else if (k == 1u && ip) {
            p = nw_u(s, ip & 255u), *p++ = '.', p = nw_u(p, ip >> 8 & 255u), *p++ = '.';
            p = nw_u(p, ip >> 16 & 255u), *p++ = '.', nw_u(p, ip >> 24);
        }
    } else if (k == 0u)
        return m == WIFI_MODE_OFF ? "WIFI OFF" : "STARTING";
    s[16] = 0;                                  /* (the row's room) */
    return s[0] ? s : "-";
}
/* ---- Guru-600 1.9: MENU > NETWORK > KEYBOARD, a Bluetooth MIDI keyboard on the FM-1 (Mister_Classic's ask; the
 * platform's central, bt_own_central.c: plat_ble_scan, plat_ble_found, plat_ble_connect). Its MIDI comes in as Bluetooth
 * MIDI's (ble_midi_in, source 3: MIDI IN's routing). The row's values: OFF, then the keyboard kept (if the scan does not
 * hear it now) and the devices the scan hears (the ones that offer the MIDI service, up to 8), by name. A device picked
 * is kept by its name (kb_name: favorites.factory[ENGI_DIGITAL][8..28], bytes the retired DIGITAL's stars never used,
 * 0 in every older setting) and connected as soon as the scan hears it: now while the row is selected, else at every
 * power-on and after a loss, scanning 4 s in 20 while no computer holds the Bluetooth link (one link at a time: while a
 * keyboard is connected, a computer cannot connect to the FM-1). A pairing that shows a code: the banner says it */
#define kb_name ((char *)&favorites.factory[ENGI_DIGITAL][9])   /* 20 characters at most, 0-ended; "" none */
#define KB_LEN 20u
#define KB_ROWS 9u                              /* OFF and up to 8 */
static uint8_t kb_scan, kb_dev, kb_key_said;
static uint32_t kb_t;
static int kb_ready(void) { return radio_wanted && nw_bt_on && plat_ble_state() == BLE_READY; }
static int kb_same(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < KB_LEN && a[i] == b[i]; i++)
        if (!a[i])
            return 1;
    return i == KB_LEN;
}
/* the row's list: OFF, the keyboard kept when the scan does not hear it, then the scan's (i: its index, -1 none) */
static uint32_t kb_list(uint32_t v, char *name, int *idx)
{
    char nm[24];
    uint32_t n = 1u, kept_heard = 0;
    int i;
    if (idx)
        *idx = -1;
    if (name)
        name[0] = 0;
    for (i = 0; kb_ready() && i < 8 && plat_ble_found(i, nm, 0); i++)
        kept_heard |= kb_name[0] && kb_same(nm, kb_name);
    if (kb_name[0] && !kept_heard) {
        if (v == n && name)
            str_cpy(name, kb_name, KB_LEN + 1u);
        n++;
    }
    for (i = 0; kb_ready() && i < 8 && plat_ble_found(i, nm, 0); i++, n++)
        if (v == n) {
            if (name)
                str_cpy(name, nm, KB_LEN + 1u);
            if (idx)
                *idx = i;
        }
    return n;
}
static uint32_t kb_n(void) { return kb_list(0xFFu, 0, 0); }
static uint32_t kb_get(void)                    /* the keyboard kept's place in the list, 0 none (OFF) */
{
    char nm[KB_LEN + 1u];
    uint32_t v, n = kb_n();
    for (v = 1u; kb_name[0] && v < n; v++) {
        kb_list(v, nm, 0);
        if (kb_same(nm, kb_name))
            return v;
    }
    return 0;
}
static const char *kb_row(uint32_t v)
{
    static char s[KB_LEN + 1u];
    if (!v)
        return !radio_wanted || !nw_bt_on ? "BT OFF" : "OFF";
    kb_list(v, s, 0);
    s[16] = 0;                                  /* (the row's room) */
    return s[0] ? s : "-";
}
static void kb_put(uint32_t v)                  /* (menu_items.c menu_put: kept by settings_save as the menu closes) */
{
    char nm[KB_LEN + 1u];
    if (!v) {                                   /* OFF: none kept, the one connected let go */
        memset(kb_name, 0, KB_LEN + 1u);
        if (kb_ready() && plat_ble_device() > BLE_DEV_SCANNING)
            plat_ble_disconnect();
        return;
    }
    kb_list(v, nm, 0);
    if (!nm[0] || kb_same(nm, kb_name))
        return;
    if (kb_ready() && plat_ble_device() > BLE_DEV_SCANNING)
        plat_ble_disconnect();                  /* (another one: this one goes, kb_poll connects the new one) */
    memset(kb_name, 0, KB_LEN + 1u);
    str_cpy(kb_name, nm, KB_LEN + 1u);
}
static void kb_poll(void)                       /* radio_poll, after ble_poll */
{
    char nm[24], b[16];
    int dev = kb_ready() ? plat_ble_device() : BLE_DEV_OFF, i, k;
    int busy = dev == BLE_DEV_CONNECTING || dev == BLE_DEV_SEARCHING || dev == BLE_DEV_READY;
    int list = ui.menu && ui.menu_sel == MI_BTKB && !busy;
    int want = list || (kb_name[0] && !busy && !plat_ble_linked() && (fm1_ms - kb_t) % 20000u < 4000u);
    if (!kb_ready()) {
        kb_scan = 0;
        kb_dev = BLE_DEV_OFF;
        return;
    }
    if (want != kb_scan) {
        kb_scan = (uint8_t)want;
        plat_ble_scan(want);
    }
    if (kb_scan && kb_name[0] && !busy)          /* the keyboard kept heard: connected (the connection ends the scan) */
        for (i = 0; i < 8 && plat_ble_found(i, nm, 0); i++)
            if (kb_same(nm, kb_name) && plat_ble_connect(i) == 0) {
                kb_scan = 0;
                break;
            }
    k = plat_ble_passkey();
    if (k >= 0 && !kb_key_said) {               /* a pairing asks for a code: shown in the banner */
        kb_key_said = 1;
        str_cpy(b, "CODE ", sizeof b);
        for (i = 100000; i; i /= 10)
            b[str_len(b) + 1u] = 0, b[str_len(b)] = (char)('0' + k / i % 10);
        ui_message(b);
    } else if (k < 0)
        kb_key_said = 0;
    if (dev != kb_dev) {
        if (dev == BLE_DEV_READY)
            ui_message("KEYBOARD ON");
        else if (kb_dev == BLE_DEV_READY) {
            ui_message("KEYBOARD LOST");
            kb_t = fm1_ms;                      /* (looked for again at once: a scan from now) */
        }
        kb_dev = (uint8_t)dev;
    }
}

static void nw_bt_answer(int yes)
{
    ui_prefs3 = (uint8_t)((ui_prefs3 & ~(PREF_BT_OFF >> 24)) | (yes ? 0u : PREF_BT_OFF >> 24) | PREF_BT_ASKED >> 24);
    settings_save();
}

static uint32_t nw_head(void)                   /* ui_draw.c head_net: the header's icons */
{
    int r;
    uint32_t w = 0;
    if (!radio_wanted || radio_quiet)
        return 0;
    if (plat_wifi_get_mode() == WIFI_MODE_AP)
        w = plat_wifi_ap_state() == WIFI_AP_UP ? 4u : 0u;
    else if (plat_wifi_state() == WIFI_CONNECTED && plat_wifi_ip())
        r = plat_wifi_rssi(), w = r > -60 ? 3u : r > -72 ? 2u : 1u;
    return w | (nw_bt_on && (plat_ble_connected() || plat_ble_device() == BLE_DEV_READY) ? 8u : 0u);   /* (1.9: or a keyboard) */
}
