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
#define FM1B_BLE_CENTRAL 0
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
static void nw_out_tap(uint32_t pkt)            /* usb.c midi_out_event: the main loop and the render */
{
    uint32_t f;
    if (!nw_ble_out || (pkt & 15u) < 8u) return;   /* (SysEx and the rest stay on USB) */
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
static const char *nw_row(uint32_t k)           /* 0 NETWORK, 1 ADDRESS, 2 PASSWORD, 3 LINK */
{
    static char s[34];
    char t[34];
    int m = plat_wifi_get_mode(), st = radio_wanted ? plat_wifi_state() : -1;
    uint32_t ip = st == WIFI_CONNECTED ? plat_wifi_ip() : 0u;
    char *p;
    s[0] = 0;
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
    return w | (nw_bt_on && plat_ble_connected() ? 8u : 0u);
}
