//! Guru-600 Screen (Guru-600 1.6.0, 5/12/2026, Marc; the Guru-600 application's second mode, main.rs --screen): the real FM-1's screen, large on the computer, and its panel
//! played from it. The FM-1 sends what its screen draws over USB (Felucca/firmware/src/screen_mirror.c, Guru-600
//! SysEx frames); this rebuilds the picture and shows it on the FM-1's panel (panel.rs, the emulator's), or alone,
//! as large as the window. Clicks on the panel's buttons, keys and knobs (and the computer keyboard, as in the
//! emulator) go to the FM-1.
//!
//! The frames (screen_mirror.c): from the FM-1, F0 7D 47 36 48 sub ...: 0 a rectangle of one colour, 1 its pixels
//! (pack7 of an RLE), 2 the screen off / on; to it, F0 7D 47 36 48 on (asked again every second), 19 0 the keys held,
//! 19 1 an encoder turned.

use minifb::{Key, KeyRepeat, MouseButton, MouseMode, ScaleMode, Window, WindowOptions};
use crate::panel::{self, Ctl, ENCS, H, W};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{mpsc, Arc, Mutex};
use std::time::{Duration, Instant};

/// Pixels of vertical mouse drag per encoder click (as the emulator).
const DRAG_PER_CLICK: f32 = 12.0;

/// What the computer sends the FM-1.
enum Out {
    Keys { btn: u32, notes: u32 },
    Enc { enc: u8, clicks: i32 },
}

/// The picture as the FM-1's screen holds it (RGB565), and whether its screen is lit.
struct Screen {
    fb: Vec<u16>,
    lit: bool,
    frames: u64,
    /// The LEDs: lit, dim, breathing, mid, per column (bit r = row r of KEYMAP)
    leds: [u8; 45],
    /// The FM-1's THEME colour (RGB565, frame 8): the Dock icon's frame takes it
    theme: Option<u16>,
}

/// The SCREEN icon without its frame's colour (p600/icone/v2/make_screen_icon.py): 256 x 256 RGBA, the frame's shade,
/// the frame's mask
static ICON: &[u8] = include_bytes!("screen_icon.bin");

#[cfg(target_os = "macos")]
extern "C" {
    fn mfb_set_app_icon(rgba: *const u8, w: i32, h: i32);   // (vendor/minifb MacMiniFB.m)
}

/// The icon with its frame in colour c (RGB565)
fn icon_in(c: u16) -> Vec<u8> {
    let n = 256 * 256;
    let rgb = [((c >> 11) as u32 * 255 / 31) as f32, (((c >> 5) & 63) as u32 * 255 / 63) as f32, ((c & 31) as u32 * 255 / 31) as f32];
    let mut out = ICON[..n * 4].to_vec();
    for i in 0..n {
        let (t, m) = (ICON[n * 4 + i] as f32 / 255.0, ICON[n * 5 + i] as f32 / 255.0);
        for z in 0..3 {
            out[i * 4 + z] = (out[i * 4 + z] as f32 * (1.0 - m) + t * rgb[z] * m).round().clamp(0.0, 255.0) as u8;
        }
    }
    out
}

/// Key id at (column, row bit), as the FM-1's matrix (hal/fm1_input.h FM1_KEYMAP); -1 none.
const KEYMAP: [[i8; 11]; 6] = [
    [-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1],
    [5, 11, 4, 10, 3, 9, 2, 8, -1, -1, -1],
    [34, 35, 36, 37, 38, 40, 39, 13, 7, 6, 12],
    [23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33],
    [0, 1, 15, 14, 17, 16, 19, 18, 20, 21, 22],
    [-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1],
];

/// The LEDs as the panel draws them (the emulator's on-fraction: a lit LED is on 1 scan tick in 11); breath: 0..1.
/// l[44] (Guru-600 1.6.0, Marc: DIM LO / HI, INV LO / HI told apart): MENU > LEDS's level from the FM-1 (bits 0-2 the
/// glow's lit frames in 10, bit 3 the darker pulse and mid level, bit 4 set), as hal/fm1_input.h lights them; 0 from a
/// firmware without it (the levels then as before)
fn leds_of(l: &[u8; 45], breath: f32) -> [f32; 41] {
    let known = l[44] & 0x10 != 0;
    let (n, lo) = ((l[44] & 7) as f32, l[44] & 8 != 0);
    let dim = if known { (if lo { 1.0 / 60.0 } else { 1.0 / 30.0 }) + n / 10.0 } else { 0.15 };
    let mid = if known { if lo { 1.0 / 12.0 } else { 1.0 / 8.0 } } else { 0.5 };
    let pk = if known && lo { 0.3 } else { 0.6 };
    let mut out = [0f32; 41];
    for c in 0..11 {
        for r in 1..5 {
            // (PLAY's second, green LED: column 8, line 1, no key there; fm1-soc periph.rs counts it on PLAY)
            let id = if r == 1 && c == 8 { 12 } else { KEYMAP[r][c] };
            if id < 0 {
                continue;
            }
            let on = |k: usize| l[k * 11 + c] >> r & 1 != 0;
            let v = if on(0) {
                1.0
            } else {
                let g = if on(1) { dim } else if on(2) { pk * breath } else { 0.0 };
                (g + if on(3) { mid } else { 0.0 }).min(1.0)
            };
            let o = &mut out[id as usize];
            *o = o.max(v / 11.0);
        }
    }
    out
}

fn u14(p: &[u8]) -> usize {
    p[0] as usize | (p[1] as usize) << 7
}

/// One frame from the FM-1 (F0 .. F7) into the picture; false if it is not one of the screen's.
fn apply(s: &mut Screen, f: &[u8]) -> bool {
    if f.len() < 8 || f[0] != 0xF0 || f[f.len() - 1] != 0xF7 || f[1] != 0x7D || f[2] != 0x47 || f[3] != 0x36 || f[4] != 48 {
        return false;
    }
    s.frames += 1;
    if f[5] == 2 {
        s.lit = f[6] != 0;
        return true;
    }
    if f[5] == 3 {                                   // the LEDs: pack7 of 44 bytes (45: MENU > LEDS's level)
        let body = &f[6..f.len() - 1];
        let (mut i, mut k) = (0, 0);
        while i < body.len() && k < 45 {
            let hb = body[i];
            i += 1;
            for j in 0..7 {
                if i < body.len() && k < 45 {
                    s.leds[k] = body[i] | ((hb >> j) & 1) << 7;
                    i += 1;
                    k += 1;
                }
            }
        }
        return true;
    }
    if f[5] == 8 && f.len() >= 10 {                  // the THEME colour
        s.theme = Some((f[6] as u32 | (f[7] as u32) << 7 | (f[8] as u32) << 14) as u16);
        return true;
    }
    if !matches!(f[5], 0 | 1 | 4 | 6 | 7) {                // (other frames: not for this program, e.g. 5, the counters)
        return true;
    }
    if f.len() < 15 {
        return false;
    }
    let (x, y, w, h) = (u14(&f[6..]), u14(&f[8..]), u14(&f[10..]), u14(&f[12..]));
    if w == 0 || h == 0 || x + w > 240 || y + h > 240 {
        return false;
    }
    s.lit = true;
    if f[5] == 0 {
        let c = (f[14] as u32 | (f[15] as u32) << 7 | (f[16] as u32) << 14) as u16;
        for j in 0..h {
            s.fb[(y + j) * 240 + x..(y + j) * 240 + x + w].fill(c);
        }
        return true;
    }
    // pack7: a byte of high bits, then up to 7 bytes; then the RLE
    let body = &f[14..f.len() - 1];
    let mut raw = Vec::with_capacity(body.len());
    let mut i = 0;
    while i < body.len() {
        let hb = body[i];
        i += 1;
        let g = (body.len() - i).min(7);
        for j in 0..g {
            raw.push(body[i + j] | ((hb >> j) & 1) << 7);
        }
        i += g;
    }
    if f[5] == 7 {                                   // as frame 1, with runs as the row above (what the FM-1 sends)
        let (mut i, mut k, n) = (0usize, 0usize, w * h);
        while i < raw.len() {
            let t = raw[i];
            i += 1;
            if t >= 0xC0 {
                for _ in 0..(t & 0x3F) as usize + 1 {
                    let at = (y + k / w) * 240 + x + k % w;
                    if k < n && at >= 240 { s.fb[at] = s.fb[at - 240] }
                    k += 1;
                }
            } else if t >= 0x80 {
                if i + 2 > raw.len() { break }
                let c = (raw[i] as u16) << 8 | raw[i + 1] as u16;
                i += 2;
                for _ in 0..(t & 0x3F) as usize + 1 {
                    if k < n { s.fb[(y + k / w) * 240 + x + k % w] = c }
                    k += 1;
                }
            } else {
                for _ in 0..t as usize + 1 {
                    if i + 2 > raw.len() { break }
                    let c = (raw[i] as u16) << 8 | raw[i + 1] as u16;
                    i += 2;
                    if k < n { s.fb[(y + k / w) * 240 + x + k % w] = c }
                    k += 1;
                }
            }
        }
        return true;
    }
    if f[5] == 6 {                                   // rows at full size, a byte a pixel (an animation)
        let (mut i, mut k, n) = (0usize, 0usize, w * h);
        let col = |c: u8| -> u16 {
            let c = c.min(251) as u32;
            let (r, g, b) = (c / 42, c / 6 % 7, c % 6);
            ((r * 31 + 2) / 5 << 11 | (g * 63 + 3) / 6 << 5 | (b * 31 + 2) / 5) as u16
        };
        while i < raw.len() {
            let t = raw[i];
            i += 1;
            let r = (t & 0x7F) as usize + 1;
            if t & 0x80 != 0 {
                let Some(&c) = raw.get(i) else { break };
                i += 1;
                let c = col(c);
                for _ in 0..r {
                    if k < n { s.fb[(y + k / w) * 240 + x + k % w] = c }
                    k += 1;
                }
            } else {
                for _ in 0..r {
                    let Some(&c) = raw.get(i) else { break };
                    i += 1;
                    if k < n { s.fb[(y + k / w) * 240 + x + k % w] = col(c) }
                    k += 1;
                }
            }
        }
        return true;
    }
    if f[5] == 4 {                                   // a light picture (an animation): half size, a byte a pixel
        let (cw, ch) = ((w + 1) / 2, (h + 1) / 2);
        let mut q = vec![0u8; cw * ch];
        let (mut i, mut k) = (0usize, 0usize);
        while i < raw.len() {
            let t = raw[i];
            i += 1;
            let r = (t & 0x7F) as usize + 1;
            if t & 0x80 != 0 {
                let Some(&c) = raw.get(i) else { break };
                i += 1;
                for _ in 0..r {
                    if k < q.len() { q[k] = c }
                    k += 1;
                }
            } else {
                for _ in 0..r {
                    let Some(&c) = raw.get(i) else { break };
                    i += 1;
                    if k < q.len() { q[k] = c }
                    k += 1;
                }
            }
        }
        // r * 42 + g * 6 + b, r and b 0..5, g 0..6: to 0..255, then scaled back up (bilinear, within the frame)
        let rgb: Vec<[f32; 3]> = q.iter().map(|&c| {
            let c = c.min(251) as f32;
            let (r, g, b) = ((c / 42.0).floor(), ((c / 6.0).floor() % 7.0), c % 6.0);
            [r * 51.0, g * 42.5, b * 51.0]
        }).collect();
        for j in 0..h {
            let v = ((j as f32 + 0.5) / 2.0 - 0.5).clamp(0.0, (ch - 1) as f32);
            let (v0, fv) = (v.floor() as usize, v - v.floor());
            let v1 = (v0 + 1).min(ch - 1);
            for ii in 0..w {
                let u = ((ii as f32 + 0.5) / 2.0 - 0.5).clamp(0.0, (cw - 1) as f32);
                let (u0, fu) = (u.floor() as usize, u - u.floor());
                let u1 = (u0 + 1).min(cw - 1);
                let mut o = [0f32; 3];
                for z in 0..3 {
                    let top = rgb[v0 * cw + u0][z] * (1.0 - fu) + rgb[v0 * cw + u1][z] * fu;
                    let bot = rgb[v1 * cw + u0][z] * (1.0 - fu) + rgb[v1 * cw + u1][z] * fu;
                    o[z] = top * (1.0 - fv) + bot * fv;
                }
                let c = ((o[0] as u32 * 31 + 127) / 255) << 11 | ((o[1] as u32 * 63 + 127) / 255) << 5 | (o[2] as u32 * 31 + 127) / 255;
                s.fb[(y + j) * 240 + x + ii] = c as u16;
            }
        }
        return true;
    }
    let (mut i, mut k, n) = (0usize, 0usize, w * h);
    let put = |k: usize, c: u16, fb: &mut Vec<u16>| {
        if k < n {
            fb[(y + k / w) * 240 + x + k % w] = c;
        }
    };
    while i < raw.len() {
        let t = raw[i];
        i += 1;
        let r = (t & 0x7F) as usize + 1;
        if t & 0x80 != 0 {
            if i + 2 > raw.len() {
                break;
            }
            let c = (raw[i] as u16) << 8 | raw[i + 1] as u16;
            i += 2;
            for _ in 0..r {
                put(k, c, &mut s.fb);
                k += 1;
            }
        } else {
            for _ in 0..r {
                if i + 2 > raw.len() {
                    break;
                }
                let c = (raw[i] as u16) << 8 | raw[i + 1] as u16;
                i += 2;
                put(k, c, &mut s.fb);
                k += 1;
            }
        }
    }
    true
}

/// The FM-1's MIDI port: as the editor (guru-app.js), a name with Felucca, FM-1 or Guru; not this program's own.
fn is_fm1(name: &str) -> bool {
    let l = name.to_lowercase();
    (l.contains("felucca") || l.contains("fm-1") || l.contains("fm1") || l.contains("guru")) && !l.contains("screen")
        // (1.8, 9/12: the emulator linked over Wi-Fi froze: its LEDs' mirror took its own port and the emulated firmware
        // sent its screen to itself) never the application's own port, "Guru-600"; only the test program (guru-screen) may
        && (l != "guru-600" || std::env::var_os("GURU_SCREEN_ANY").is_some()
            || std::env::current_exe().map(|e| e.to_string_lossy().contains("guru-screen")).unwrap_or(false))
        // (the application's screen mode: never the emulator's own port, "Guru-600"; the test program still may)
}

/// (1.8) Screen over Wi-Fi (link.rs find_net): off, Marc 9/12
const SCREEN_WIFI: bool = false;

/// The link: finds the FM-1, keeps its screen coming, sends it the panel; again and again if it goes.
fn link(screen: Arc<Mutex<Screen>>, rx: mpsc::Receiver<Out>, status: Arc<Mutex<String>>, quit: Arc<AtomicBool>) {
    let mut held = (0u32, 0u32);
    let mut net_at = Instant::now() - Duration::from_secs(10);   // (1.8: the last look for an FM-1 over Wi-Fi)
    while !quit.load(Ordering::Relaxed) {
        let Ok(input) = midir::MidiInput::new("Guru-600 Screen") else { std::thread::sleep(Duration::from_secs(1)); continue };
        let Ok(output) = midir::MidiOutput::new("Guru-600 Screen") else { std::thread::sleep(Duration::from_secs(1)); continue };
        let mut pin = input.ports().into_iter().find(|p| input.port_name(p).map(|n| is_fm1(&n)).unwrap_or(false));
        let mut pout = output.ports().into_iter().find(|p| output.port_name(p).map(|n| is_fm1(&n)).unwrap_or(false));
        // (Guru-600 1.8, Marc 9/12) Screen by the USB cable only: over Wi-Fi the FM-1's radio holds the picture back now
        // and then (the emulator is the wireless way: it draws its own screen). The Wi-Fi way is kept, unused (SCREEN_WIFI)
        let mut net = false;
        if SCREEN_WIFI && (pin.is_none() || pout.is_none()) && net_at.elapsed() >= Duration::from_secs(3) {
            net_at = Instant::now();
            if let Some(n) = crate::link::find_net() {
                pin = input.ports().into_iter().find(|p| input.port_name(p).map(|m| m == n).unwrap_or(false));
                pout = output.ports().into_iter().find(|p| output.port_name(p).map(|m| m == n).unwrap_or(false));
                net = pin.is_some() && pout.is_some();
            }
        }
        let (Some(pin), Some(pout)) = (pin, pout) else {
            *status.lock().unwrap() = "waiting for the FM-1 (USB)".into();
        eprintln!("screen: the FM-1 went away");
            std::thread::sleep(Duration::from_millis(700));
            continue;
        };
        let name = input.port_name(&pin).unwrap_or_default();
        let mut input = input;
        input.ignore(midir::Ignore::None);
        let (ftx, frx) = mpsc::channel::<Vec<u8>>();
        let conn_in = {
            let mut sx: Vec<u8> = Vec::new();   // (a long SysEx may come in pieces)
            input.connect(&pin, "screen", move |_, msg, _| {
                for &b in msg {
                    if b == 0xF0 {
                        sx.clear();
                        sx.push(b);
                    } else if !sx.is_empty() {
                        sx.push(b);
                        if b == 0xF7 {
                            let _ = ftx.send(std::mem::take(&mut sx));
                        } else if b >= 0x80 && b < 0xF8 {
                            sx.clear();             // (another message: the SysEx was cut)
                        }
                    }
                }
            }, ())
        };
        let Ok(conn_in) = conn_in else { std::thread::sleep(Duration::from_secs(1)); continue };
        let Ok(mut conn_out) = output.connect(&pout, "screen") else { std::thread::sleep(Duration::from_secs(1)); continue };
        *status.lock().unwrap() = format!("connected to {name}");
        eprintln!("screen: connected to {name}");
        // off, then on: the FM-1 sends the whole screen again even if another program (or this one, just before)
        // kept it on within the last 3 s (screen_mirror.c redraws only when it goes from off to on)
        let _ = conn_out.send(&[0xF0, 0x7D, 0x47, 0x36, 48, 0, 0xF7]);
        std::thread::sleep(Duration::from_millis(40));   // (5/12: the FM-1 takes one frame at a time: « 48 1 » right after was lost)
        let mut last_on = Instant::now() - Duration::from_secs(5);
        let mut last_frame = Instant::now();
        let (mut heard, mut pinged) = (Instant::now(), Instant::now());   // (1.8, over Wi-Fi: its last word; the last ping)
        let mut ok = true;
        MIRROR_AGAIN.store(false, Ordering::Relaxed);
        while ok && !quit.load(Ordering::Relaxed) {
            if MIRROR_AGAIN.swap(false, Ordering::Relaxed) { break; }   // (the FM-1 started again: connect again)
            if last_on.elapsed() >= Duration::from_millis(900) {
                ok = conn_out.send(&[0xF0, 0x7D, 0x47, 0x36, 48, 1, 0xF7]).is_ok();
                if held != (0, 0) {                 // (the keys held, again: the FM-1 lets go of them without a word)
                    let (b, n) = held;
                    ok &= conn_out.send(&keys_frame(b, n)).is_ok();
                }
                last_on = Instant::now();
            }
            while let Ok(o) = rx.try_recv() {
                let f = match o {
                    Out::Keys { btn, notes } => {
                        held = (btn, notes);
                        keys_frame(btn, notes)
                    }
                    Out::Enc { enc, clicks } => vec![0xF0, 0x7D, 0x47, 0x36, 49, 1, enc, (clicks.clamp(-63, 63) + 64) as u8, 0xF7],
                };
                ok &= conn_out.send(&f).is_ok();
            }
            let mut got = false;
            {
                let mut s = screen.lock().unwrap();
                while let Ok(f) = frx.try_recv() {
                    heard = Instant::now();
                    got |= apply(&mut s, &f);
                }
            }
            if got {
                last_frame = Instant::now();
            }
            if net {                                    // (1.8: a session's port stays when the FM-1 goes: ask, and listen)
                if heard.elapsed() > Duration::from_secs(15) {
                    ok = false;
                } else if heard.elapsed() > Duration::from_secs(2) && pinged.elapsed() >= Duration::from_secs(2) {
                    pinged = Instant::now();
                    ok &= conn_out.send(&crate::link::PING).is_ok();
                }
                last_frame = Instant::now();            // (not the port's check below)
            }
            // the port gone (the FM-1 unplugged): look again (a still screen sends nothing: only the port tells)
            if last_frame.elapsed() > Duration::from_secs(4) {
                let still = midir::MidiInput::new("Guru-600 Screen probe")
                    .map(|i| i.ports().iter().any(|p| i.port_name(p).map(|n| n == name).unwrap_or(false)))
                    .unwrap_or(false);
                if !still {
                    ok = false;
                } else {
                    last_frame = Instant::now();
                    if screen.lock().unwrap().frames == 0 {
                        *status.lock().unwrap() = format!("connected to {name}, no picture: is it a Guru-600 1.6?");
                    }
                }
            }
            std::thread::sleep(Duration::from_millis(2));
        }
        let _ = conn_out.send(&[0xF0, 0x7D, 0x47, 0x36, 48, 0, 0xF7]);
        drop(conn_in);
        *status.lock().unwrap() = "waiting for the FM-1 (USB)".into();
        eprintln!("screen: the FM-1 went away");
    }
}

fn keys_frame(btn: u32, notes: u32) -> Vec<u8> {
    vec![0xF0, 0x7D, 0x47, 0x36, 49, 0, (btn & 0x7F) as u8, (btn >> 7 & 0x7F) as u8,
         (notes & 0x7F) as u8, (notes >> 7 & 0x7F) as u8, (notes >> 14 & 0x7F) as u8, (notes >> 21 & 0x7F) as u8, 0xF7]
}

fn piano(k: Key) -> Option<u8> {
    // C4 = note key 7 = matrix id 21 (as the emulator)
    let semis = match k {
        Key::A => 0, Key::W => 1, Key::S => 2, Key::E => 3, Key::D => 4, Key::F => 5, Key::T => 6,
        Key::G => 7, Key::Y => 8, Key::H => 9, Key::U => 10, Key::J => 11, Key::K => 12, Key::O => 13,
        Key::L => 14, Key::P => 15, Key::Semicolon => 16, Key::Apostrophe => 17,
        _ => return None,
    };
    Some(21 + semis)
}

fn button(k: Key) -> Option<u8> {
    Some(match k {
        Key::Left => 0, Key::Right => 1, Key::Space => 12, Key::R => 13,
        Key::Key1 => 2, Key::Key2 => 3, Key::Key3 => 4, Key::Key4 => 5, Key::Key5 => 6,
        Key::Key6 => 7, Key::Key7 => 8, Key::Key8 => 9, Key::Key9 => 10, Key::Key0 => 11,
        _ => return None,
    })
}

/// The screen alone, as large as the window allows (whole pixels when it can: sharp), on black.
/// `src`: a square picture of `sn` x `sn` pixels (0xRRGGBB).
fn draw_alone(buf: &mut Vec<u32>, ww: usize, wh: usize, src: &[u32], sn: usize) {
    buf.resize(ww * wh, 0);
    buf.fill(0);
    let side = ww.min(wh);
    let n = if side >= sn { side / sn * sn } else { side };
    let (ox, oy) = ((ww - n) / 2, (wh - n) / 2);
    for y in 0..n {
        let sy = y * sn / n;
        let row = &mut buf[(oy + y) * ww + ox..(oy + y) * ww + ox + n];
        for (x, px) in row.iter_mut().enumerate() {
            *px = src[sy * sn + x * sn / n];
        }
    }
}


// ---- the Guru-600 application's two modes (5/12/2026, Marc: « l'émulateur et le screen dans la même application ») ----
// main.rs starts this mode with --screen, or with no arguments when the last mode used was this one (the file "mode"
// next to the emulator's flash.bin); each mode's Mode menu starts the application again in the other one.

/// the file that keeps the last mode used: ~/Library/Application Support/Guru-600/mode (Mac), %APPDATA%\Guru-600\mode
pub fn mode_file() -> Option<std::path::PathBuf> {
    #[cfg(target_os = "macos")]
    let d = std::path::PathBuf::from(std::env::var_os("HOME")?).join("Library/Application Support/Guru-600");
    #[cfg(windows)]
    let d = std::path::PathBuf::from(std::env::var_os("APPDATA")?).join("Guru-600");
    #[cfg(not(any(target_os = "macos", windows)))]
    let d = std::path::PathBuf::from(std::env::var_os("HOME")?).join(".guru-600");
    let _ = std::fs::create_dir_all(&d);
    Some(d.join("mode"))
}

/// the last mode used was the FM-1's screen
pub fn saved_screen() -> bool {
    mode_file().and_then(|f| std::fs::read_to_string(f).ok()).map(|s| s.trim() == "screen").unwrap_or(false)
}

/// (Marc, 5/12) set by the link (link.rs) once the FM-1 it started again is back: Screen's connection made again
/// (the old one went with the FM-1's port)
pub static MIRROR_AGAIN: AtomicBool = AtomicBool::new(false);

/// the user's language, two letters
pub fn lang() -> String {
    #[cfg(target_os = "macos")]
    {
        let o = std::process::Command::new("/usr/bin/defaults").args(["read", "-g", "AppleLocale"]).output();
        return o.map(|o| String::from_utf8_lossy(&o.stdout).trim().to_lowercase()).unwrap_or_default().chars().take(2).collect();
    }
    #[cfg(windows)]
    {
        #[link(name = "kernel32")]
        extern "system" {
            fn GetUserDefaultLocaleName(name: *mut u16, len: i32) -> i32;
        }
        let mut b = [0u16; 85];
        let n = unsafe { GetUserDefaultLocaleName(b.as_mut_ptr(), b.len() as i32) };
        let s = if n > 1 { String::from_utf16_lossy(&b[..n as usize - 1]) } else { String::new() };
        return s.chars().take(2).collect::<String>().to_lowercase();
    }
    #[allow(unreachable_code)]
    String::new()
}

/// (Marc, 5/12: « un truc dans le menu qui permette d'indiquer les raccourcis clavier ou les actions ») Help >
/// Shortcuts and Gestures: the menu item, the window's title and its text, in the user's language
pub fn shortcuts() -> (&'static str, &'static str, &'static str) {
    match lang().as_str() {
        "fr" => ("Raccourcis et gestes…", "Raccourcis et gestes",
"À LA SOURIS
• Double-clic sur l'écran : de l'émulateur à Screen, et inversement
• Glisser la machine : la déplacer
• Languette sous le coin en bas à droite : agrandir ou réduire
• Boutons et touches : cliquer ; boutons rotatifs : glisser vers le haut ou le bas, ou la molette

AU CLAVIER DU MAC
• ctrl ⌘ F : plein écran ; Échap : en sortir
• A W S E D F T G Y H U J K O L P ; ' : les touches, du C4 au F5
• ← → : OCT− OCT+ ; Espace : PLAY ; R : REC
• 1 à 5 : FX SEL ENV LFO EDIT ; 6 à 0 : GLO HOME SAVE ARP SEQ
• [ ] : SELECT ; - = : PRESETS ; , . : ALGORITHM
• ⌘ Q : quitter (la mémoire est gardée)"),
        "de" => ("Tastenkürzel und Gesten…", "Tastenkürzel und Gesten",
"MIT DER MAUS
• Doppelklick auf das Display: vom Emulator zu Screen und zurück
• Gerät ziehen: verschieben
• Lasche unter der Ecke unten rechts: vergrößern oder verkleinern
• Tasten: klicken; Drehregler: nach oben oder unten ziehen, oder das Mausrad

MIT DER MAC-TASTATUR
• ctrl ⌘ F: Vollbild; Esc: beenden
• A W S E D F T G Y H U J K O L P ; ': die Tasten, von C4 bis F5
• ← →: OCT− OCT+; Leertaste: PLAY; R: REC
• 1 bis 5: FX SEL ENV LFO EDIT; 6 bis 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• ⌘ Q: beenden (der Speicher bleibt erhalten)"),
        "es" => ("Atajos y gestos…", "Atajos y gestos",
"CON EL RATÓN
• Doble clic en la pantalla: del emulador a Screen, y viceversa
• Arrastrar la máquina: moverla
• Lengüeta bajo la esquina inferior derecha: agrandar o reducir
• Botones y teclas: clic; potenciómetros: arrastrar hacia arriba o abajo, o la rueda

CON EL TECLADO DEL MAC
• ctrl ⌘ F: pantalla completa; Esc: salir
• A W S E D F T G Y H U J K O L P ; ': las teclas, de C4 a F5
• ← →: OCT− OCT+; Espacio: PLAY; R: REC
• 1 a 5: FX SEL ENV LFO EDIT; 6 a 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• ⌘ Q: salir (la memoria se conserva)"),
        "it" => ("Scorciatoie e gesti…", "Scorciatoie e gesti",
"CON IL MOUSE
• Doppio clic sullo schermo: dall'emulatore a Screen, e viceversa
• Trascinare la macchina: spostarla
• Linguetta sotto l'angolo in basso a destra: ingrandire o ridurre
• Pulsanti e tasti: clic; manopole: trascinare in alto o in basso, o la rotella

CON LA TASTIERA DEL MAC
• ctrl ⌘ F: schermo intero; Esc: uscirne
• A W S E D F T G Y H U J K O L P ; ': i tasti, da C4 a F5
• ← →: OCT− OCT+; Spazio: PLAY; R: REC
• da 1 a 5: FX SEL ENV LFO EDIT; da 6 a 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• ⌘ Q: uscire (la memoria viene conservata)"),
        "zh" => ("快捷键与手势…", "快捷键与手势",
"鼠标
• 双击屏幕：在模拟器与 Screen 之间切换
• 拖动机器：移动它
• 右下角下方的小标签：放大或缩小
• 按钮与按键：单击；旋钮：上下拖动，或使用滚轮

Mac 键盘
• ctrl ⌘ F：全屏；Esc：退出全屏
• A W S E D F T G Y H U J K O L P ; '：琴键，从 C4 到 F5
• ← →：OCT− OCT+；空格：PLAY；R：REC
• 1 至 5：FX SEL ENV LFO EDIT；6 至 0：GLO HOME SAVE ARP SEQ
• [ ]：SELECT；- =：PRESETS；, .：ALGORITHM
• ⌘ Q：退出（内存会保留）"),
        "ja" => ("ショートカットとジェスチャー…", "ショートカットとジェスチャー",
"マウス
• 画面をダブルクリック：エミュレーターと Screen を切り替え
• 本体をドラッグ：移動
• 右下の角の下のタブ：拡大・縮小
• ボタンと鍵盤：クリック；ノブ：上下にドラッグ、またはホイール

Mac のキーボード
• ctrl ⌘ F：フルスクリーン；Esc：フルスクリーンを終了
• A W S E D F T G Y H U J K O L P ; '：鍵盤、C4 から F5
• ← →：OCT− OCT+；スペース：PLAY；R：REC
• 1〜5：FX SEL ENV LFO EDIT；6〜0：GLO HOME SAVE ARP SEQ
• [ ]：SELECT；- =：PRESETS；, .：ALGORITHM
• ⌘ Q：終了（メモリは保持されます）"),
        _ => ("Shortcuts and Gestures…", "Shortcuts and Gestures",
"WITH THE MOUSE
• Double-click the screen: from the emulator to Screen, and back
• Drag the machine: move it
• Tab under the bottom right corner: make it larger or smaller
• Buttons and keys: click; knobs: drag up or down, or the wheel

WITH THE MAC'S KEYBOARD
• ctrl ⌘ F: full screen; Esc: leave it
• A W S E D F T G Y H U J K O L P ; ': the keys, from C4 to F5
• ← →: OCT− OCT+; Space: PLAY; R: REC
• 1 to 5: FX SEL ENV LFO EDIT; 6 to 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• ⌘ Q: quit (the memory is kept)"),
    }
}

/// (Guru-600 1.6.0) Help > Shortcuts and Gestures on Windows: a window there (no desk), F11 full screen, Alt F4 quits
pub fn shortcuts_win() -> (&'static str, &'static str, &'static str) {
    match lang().as_str() {
        "fr" => ("Raccourcis et gestes…", "Raccourcis et gestes",
"À LA SOURIS
• Double-clic sur l'écran : de l'émulateur à Screen, et inversement
• Agrandir ou réduire la fenêtre : la façade suit
• Boutons et touches : cliquer ; boutons rotatifs : glisser vers le haut ou le bas, ou la molette

AU CLAVIER
• F11 : plein écran ; Échap : en sortir
• A W S E D F T G Y H U J K O L P ; ' : les touches, du C4 au F5
• ← → : OCT− OCT+ ; Espace : PLAY ; R : REC
• 1 à 5 : FX SEL ENV LFO EDIT ; 6 à 0 : GLO HOME SAVE ARP SEQ
• [ ] : SELECT ; - = : PRESETS ; , . : ALGORITHM
• Alt F4 : quitter (la mémoire est gardée)"),
        "de" => ("Tastenkürzel und Gesten…", "Tastenkürzel und Gesten",
"MIT DER MAUS
• Doppelklick auf das Display: vom Emulator zu Screen und zurück
• Fenster vergrößern oder verkleinern: das Gerät folgt
• Tasten: klicken; Drehregler: nach oben oder unten ziehen, oder das Mausrad

MIT DER TASTATUR
• F11: Vollbild; Esc: beenden
• A W S E D F T G Y H U J K O L P ; ': die Tasten, von C4 bis F5
• ← →: OCT− OCT+; Leertaste: PLAY; R: REC
• 1 bis 5: FX SEL ENV LFO EDIT; 6 bis 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• Alt F4: beenden (der Speicher bleibt erhalten)"),
        "es" => ("Atajos y gestos…", "Atajos y gestos",
"CON EL RATÓN
• Doble clic en la pantalla: del emulador a Screen, y viceversa
• Agrandar o reducir la ventana: la máquina la sigue
• Botones y teclas: clic; potenciómetros: arrastrar hacia arriba o abajo, o la rueda

CON EL TECLADO
• F11: pantalla completa; Esc: salir
• A W S E D F T G Y H U J K O L P ; ': las teclas, de C4 a F5
• ← →: OCT− OCT+; Espacio: PLAY; R: REC
• 1 a 5: FX SEL ENV LFO EDIT; 6 a 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• Alt F4: salir (la memoria se conserva)"),
        "it" => ("Scorciatoie e gesti…", "Scorciatoie e gesti",
"CON IL MOUSE
• Doppio clic sullo schermo: dall'emulatore a Screen, e viceversa
• Ingrandire o ridurre la finestra: la macchina la segue
• Pulsanti e tasti: clic; manopole: trascinare in alto o in basso, o la rotella

CON LA TASTIERA
• F11: schermo intero; Esc: uscirne
• A W S E D F T G Y H U J K O L P ; ': i tasti, da C4 a F5
• ← →: OCT− OCT+; Spazio: PLAY; R: REC
• da 1 a 5: FX SEL ENV LFO EDIT; da 6 a 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• Alt F4: uscire (la memoria viene conservata)"),
        "zh" => ("快捷键与手势…", "快捷键与手势",
"鼠标
• 双击屏幕：在模拟器与 Screen 之间切换
• 放大或缩小窗口：机器随之缩放
• 按钮与按键：单击；旋钮：上下拖动，或使用滚轮

键盘
• F11：全屏；Esc：退出全屏
• A W S E D F T G Y H U J K O L P ; '：琴键，从 C4 到 F5
• ← →：OCT− OCT+；空格：PLAY；R：REC
• 1 至 5：FX SEL ENV LFO EDIT；6 至 0：GLO HOME SAVE ARP SEQ
• [ ]：SELECT；- =：PRESETS；, .：ALGORITHM
• Alt F4：退出（内存会保留）"),
        "ja" => ("ショートカットとジェスチャー…", "ショートカットとジェスチャー",
"マウス
• 画面をダブルクリック：エミュレーターと Screen を切り替え
• ウィンドウの拡大・縮小：本体も合わせて変わります
• ボタンと鍵盤：クリック；ノブ：上下にドラッグ、またはホイール

キーボード
• F11：フルスクリーン；Esc：フルスクリーンを終了
• A W S E D F T G Y H U J K O L P ; '：鍵盤、C4 から F5
• ← →：OCT− OCT+；スペース：PLAY；R：REC
• 1〜5：FX SEL ENV LFO EDIT；6〜0：GLO HOME SAVE ARP SEQ
• [ ]：SELECT；- =：PRESETS；, .：ALGORITHM
• Alt F4：終了（メモリは保持されます）"),
        _ => ("Shortcuts and Gestures…", "Shortcuts and Gestures",
"WITH THE MOUSE
• Double-click the screen: from the emulator to Screen, and back
• Make the window larger or smaller: the machine follows
• Buttons and keys: click; knobs: drag up or down, or the wheel

WITH THE KEYBOARD
• F11: full screen; Esc: leave it
• A W S E D F T G Y H U J K O L P ; ': the keys, from C4 to F5
• ← →: OCT− OCT+; Space: PLAY; R: REC
• 1 to 5: FX SEL ENV LFO EDIT; 6 to 0: GLO HOME SAVE ARP SEQ
• [ ]: SELECT; - =: PRESETS; , .: ALGORITHM
• Alt F4: quit (the memory is kept)"),
    }
}

/// (Marc, 5/12) the Mode menu's full screen, in the user's language
pub fn fullscreen_word() -> &'static str {
    match lang().as_str() {
        "fr" => "Plein écran", "de" => "Vollbild", "es" => "Pantalla completa", "it" => "Schermo intero",
        "zh" => "全屏", "ja" => "フルスクリーン", _ => "Full Screen",
    }
}

/// the Mode menu's words: its title, the emulator, the FM-1's screen
pub fn mode_words() -> [&'static str; 3] {
    // (Marc, 5/12: the applications' own names, in every language)
    let title = match lang().as_str() { "de" => "Modus", "es" => "Modo", "it" => "Modalità", "zh" => "模式", "ja" => "モード", _ => "Mode" };
    [title, "Guru-600 Emulator", "Guru-600 Screen"]
}

/// (the application's single window, main.rs) the FM-1's screen received while its Screen view shows (or zooms):
/// the same link as this module's own window, its own thread; stopped (and the FM-1 told) when dropped
pub struct Mirror {
    screen: Arc<Mutex<Screen>>,
    quit: Arc<AtomicBool>,
    th: Option<std::thread::JoinHandle<()>>,
    _tx: mpsc::Sender<Out>,
}
impl Mirror {
    pub fn start() -> Mirror {
        let screen = Arc::new(Mutex::new(Screen { fb: vec![0u16; 240 * 240], lit: true, frames: 0, leds: [0; 45], theme: None }));
        let quit = Arc::new(AtomicBool::new(false));
        let (tx, rx) = mpsc::channel::<Out>();
        let status = Arc::new(Mutex::new(String::new()));
        let th = { let (s, q) = (screen.clone(), quit.clone()); std::thread::spawn(move || link(s, rx, status, q)) };
        Mirror { screen, quit, th: Some(th), _tx: tx }
    }
    /// (Marc, 5/12: the emulator out of step with the FM-1) the FM-1's LEDs as received (frame 48 3), in the panel's
    /// scale (panel.rs: the time each is lit); None before any
    pub fn leds(&self, t: f32) -> Option<[f32; 41]> {
        let s = self.screen.lock().unwrap();
        if s.frames == 0 || s.leds[..44].iter().all(|&b| b == 0xFF) { return None; }
        let breath = 0.5 + 0.5 * (t * std::f32::consts::TAU / 3.0).sin();
        Some(leds_of(&s.leds, breath))
    }
    /// the picture as last received (RGB565, 240 x 240), whether the FM-1's screen is lit, and the frames so far
    pub fn picture(&self, out: &mut [u16]) -> (bool, u64) {
        let s = self.screen.lock().unwrap();
        out.copy_from_slice(&s.fb);
        (s.lit, s.frames)
    }
}
impl Drop for Mirror {
    fn drop(&mut self) {
        self.quit.store(true, Ordering::Relaxed);
        if let Some(t) = self.th.take() { let _ = t.join(); }
    }
}

/// the Dock icon: SCREEN (violet) while the FM-1's screen shows, the bundle's own (EMULATOR) otherwise
pub fn dock_icon(screen: bool) {
    #[cfg(target_os = "macos")]
    unsafe {
        if screen { let px = icon_in(VIOLET); mfb_set_app_icon(px.as_ptr(), 256, 256) } else { mfb_set_app_icon(std::ptr::null(), 0, 0) }
    }
    #[cfg(not(target_os = "macos"))]
    let _ = screen;
}

/// the FM-1's screen alone, as large as the buffer allows (whole pixels when it can), on black, into buf (ww x wh)
pub fn draw_screen(buf: &mut [u32], ww: usize, wh: usize, fb: &[u16], lit: bool) {
    let mut rgb = vec![0u32; 240 * 240];
    if lit {
        for (d, &p) in rgb.iter_mut().zip(fb.iter()) {
            let p = p as u32;
            *d = ((p >> 11) * 255 / 31) << 16 | (((p >> 5) & 63) * 255 / 63) << 8 | (p & 31) * 255 / 31;
        }
    }
    let mut v = Vec::new();
    draw_alone(&mut v, ww, wh, &rgb, 240);
    buf[..ww * wh].copy_from_slice(&v);
}

/// the Audio menu's two sounds: from the computer (the emulator), from the FM-1 (while linked)
pub fn sound_words() -> [&'static str; 2] {
    match lang().as_str() {
        "fr" => ["Son de l'ordinateur", "Son du FM-1"],
        "de" => ["Klang vom Computer", "Klang vom FM-1"],
        "es" => ["Sonido del ordenador", "Sonido del FM-1"],
        "it" => ["Suono dal computer", "Suono dal FM-1"],
        "zh" => ["电脑出声", "FM-1 出声"],
        "ja" => ["コンピューターから音", "FM-1 から音"],
        _ => ["Sound from the computer", "Sound from the FM-1"],
    }
}

/// the window's title while the FM-1's memory is read, and while linked
pub fn sync_word() -> &'static str {
    match lang().as_str() {
        "fr" => "lecture du FM-1…", "de" => "FM-1 wird gelesen…", "es" => "leyendo el FM-1…", "it" => "lettura del FM-1…",
        "zh" => "正在读取 FM-1…", "ja" => "FM-1 を読み込み中…", _ => "reading the FM-1…",
    }
}
pub fn linked_word() -> &'static str {
    match lang().as_str() {
        "fr" => "relié au FM-1", "de" => "mit dem FM-1 verbunden", "es" => "unido al FM-1", "it" => "collegato al FM-1",
        "zh" => "已连接 FM-1", "ja" => "FM-1 と連動", _ => "linked to the FM-1",
    }
}

/// the application started again in the other mode (kept for the next time); this one then quits
pub fn relaunch(screen: bool) {
    if let Some(f) = mode_file() {
        let _ = std::fs::write(f, if screen { "screen" } else { "emulator" });
    }
    if let Ok(exe) = std::env::current_exe() {
        let mut c = std::process::Command::new(exe);
        if screen {
            c.arg("--screen");
        }
        let _ = c.spawn();
    }
}

/// the SCREEN icon's violet (p600/icone/v2/make_screen_icon.py: 150, 60, 255) in RGB565
const VIOLET: u16 = (150 >> 3) << 11 | (60 >> 2) << 5 | (255 >> 3);

pub fn run() {
    let screen = Arc::new(Mutex::new(Screen { fb: vec![0u16; 240 * 240], lit: true, frames: 0, leds: [0; 45], theme: None }));
    let status = Arc::new(Mutex::new(String::from("waiting for the FM-1 (USB)")));
    let quit = Arc::new(AtomicBool::new(false));
    let (tx, rx) = mpsc::channel::<Out>();
    let th = {
        let (screen, status, quit) = (screen.clone(), status.clone(), quit.clone());
        std::thread::spawn(move || link(screen, rx, status, quit))
    };
    let opts = WindowOptions { resize: true, scale_mode: ScaleMode::AspectRatioStretch, ..WindowOptions::default() };
    let mut win = match Window::new("Guru-600 Screen", 720, 720, opts) {   // (the screen alone, 3x; resizable)
        Ok(w) => w,
        Err(e) => {
            eprintln!("window: {e}");
            return;
        }
    };
    win.set_target_fps(60);
    let in_app = std::env::args().any(|a| a == "--screen");   // (the application's mode; not the test program)
    if in_app {
        let w = mode_words();
        let mut m = minifb::Menu::new(w[0]).unwrap();
        m.add_item(w[1], 701).build();
        win.add_menu(&m);
    }
    let mut to_emulator = false;
    let alone = true;                                // (Marc, 5/12: only the screen, large; no panel)
    let base = panel::base();
    win.set_background_color(0, 0, 0);
    let mut buf = vec![0u32; W * H];
    let mut abuf: Vec<u32> = Vec::new();
    let mut rgb = vec![0u32; 240 * 240];
    let mut sq = vec![0u32; panel::LCD_N * panel::LCD_N];
    let mut down;
    let mut enc_clicks = [0i32; 7];
    let mut turning = [0u32; 8];
    let mut scroll_acc = [0f32; 8];
    let mut leds;
    let mut fb = vec![0u16; 240 * 240];
    let mut grab: Option<Ctl> = None;
    let mut was_pressed = false;
    let (mut last_y, mut drag_acc) = (0f32, 0f32);
    let mut last_title = Instant::now();
    let mut sent = (u32::MAX, u32::MAX);
    // (tests) GURU_SCREEN_SHOT=file.ppm: the picture received, written after GURU_SCREEN_MS (6000), then quit;
    // GURU_SCREEN_TAP=id@ms,...: a key or button (its matrix id) held 150 ms at that time, as a click would
    let shot = std::env::var("GURU_SCREEN_SHOT").ok();
    let shot_ms: u64 = std::env::var("GURU_SCREEN_MS").ok().and_then(|v| v.parse().ok()).unwrap_or(6000);
    let taps: Vec<(u8, u64)> = std::env::var("GURU_SCREEN_TAP").ok().map(|v| v.split(',').filter_map(|t| {
        let (a, b) = t.split_once('@')?;
        Some((a.parse().ok()?, b.parse().ok()?))
    }).collect()).unwrap_or_default();
    let t0 = Instant::now();
    let mut icon_theme: Option<u16> = None;

    while win.is_open() {
        if win.is_menu_pressed() == Some(701) {        // Mode > Emulator: the application again, as the emulator
            to_emulator = true;
            break;
        }
        let turn = |i: usize, clicks: i32, enc_clicks: &mut [i32; 7], turning: &mut [u32; 8]| {
            enc_clicks[i] += clicks;
            turning[i] = 10;
            let _ = tx.send(Out::Enc { enc: ENCS[i].1, clicks });
        };
        let pressed = win.get_mouse_down(MouseButton::Left);
        if !alone {
            if let Some((mx, my)) = win.get_mouse_pos(MouseMode::Clamp) {
                let (ww, wh) = win.get_size();
                let k = (ww.max(1) as f32 / W as f32).min(wh.max(1) as f32 / H as f32);
                let (ox, oy) = ((ww as f32 - W as f32 * k) / 2.0, (wh as f32 - H as f32 * k) / 2.0);
                let (mx, my) = (((mx - ox) / k).clamp(0.0, W as f32 - 1.0), ((my - oy) / k).clamp(0.0, H as f32 - 1.0));
                let ps = 1.0 / k;
                if pressed && !was_pressed {
                    grab = panel::hit(mx, my);
                    last_y = my;
                    drag_acc = 0.0;
                } else if pressed {
                    match grab {
                        Some(Ctl::Key(_)) => {
                            if let Some(Ctl::Key(k)) = panel::hit(mx, my) {
                                grab = Some(Ctl::Key(k));
                            }
                        }
                        Some(Ctl::Enc(i)) => {
                            drag_acc += (last_y - my) / ps;
                            while drag_acc >= DRAG_PER_CLICK {
                                drag_acc -= DRAG_PER_CLICK;
                                turn(i, 1, &mut enc_clicks, &mut turning);
                            }
                            while drag_acc <= -DRAG_PER_CLICK {
                                drag_acc += DRAG_PER_CLICK;
                                turn(i, -1, &mut enc_clicks, &mut turning);
                            }
                        }
                        _ => {}
                    }
                    last_y = my;
                }
                if let Some((_, dy)) = win.get_scroll_wheel() {
                    if let Some(Ctl::Enc(i)) = panel::hit(mx, my) {
                        scroll_acc[i] += dy;
                        while scroll_acc[i] >= 1.0 {
                            scroll_acc[i] -= 1.0;
                            turn(i, 1, &mut enc_clicks, &mut turning);
                        }
                        while scroll_acc[i] <= -1.0 {
                            scroll_acc[i] += 1.0;
                            turn(i, -1, &mut enc_clicks, &mut turning);
                        }
                    }
                }
            }
        }
        if !pressed {
            grab = None;
        }
        was_pressed = pressed;

        // the keys and buttons held: the computer keyboard and the mouse
        let mut want = [false; 41];
        for k in win.get_keys() {
            if let Some(id) = piano(k).or_else(|| button(k)) {
                want[id as usize] = true;
            }
        }
        if let Some(Ctl::Key(id) | Ctl::Btn(id)) = grab {
            want[id as usize] = true;
        }
        for &(id, at) in &taps {
            let e = t0.elapsed().as_millis() as u64;
            if id < 41 && e >= at && e < at + 150 {
                want[id as usize] = true;
            }
        }
        down = want;
        let (mut btn, mut notes) = (0u32, 0u32);
        for id in 0..41 {
            if down[id] {
                if id < 14 { btn |= 1 << id } else { notes |= 1 << (id - 14) }
            }
        }
        if (btn, notes) != sent {
            sent = (btn, notes);
            let _ = tx.send(Out::Keys { btn, notes });
        }
        for k in win.get_keys_pressed(KeyRepeat::Yes) {
            match k {
                Key::LeftBracket => turn(0, -1, &mut enc_clicks, &mut turning),
                Key::RightBracket => turn(0, 1, &mut enc_clicks, &mut turning),
                Key::Minus => turn(1, -1, &mut enc_clicks, &mut turning),
                Key::Equal => turn(1, 1, &mut enc_clicks, &mut turning),
                Key::Comma => turn(2, -1, &mut enc_clicks, &mut turning),
                Key::Period => turn(2, 1, &mut enc_clicks, &mut turning),
                _ => {}
            }
        }
        for t in turning.iter_mut() {
            *t = t.saturating_sub(1);
        }

        let (lit, frames, theme) = {
            let s = screen.lock().unwrap();
            fb.copy_from_slice(&s.fb);
            let breath = 0.5 - 0.5 * (t0.elapsed().as_secs_f32() * std::f32::consts::PI).cos();   // (the FM-1's: ~2 s)
            leds = leds_of(&s.leds, breath);
            (s.lit, s.frames, s.theme)
        };
        let _ = theme;
        if icon_theme.is_none() {                      // the Dock icon: SCREEN, violet (Marc, 5/12: the mode shows in the Dock)
            icon_theme = Some(VIOLET);
            let px = icon_in(VIOLET);
            if let Ok(p) = std::env::var("GURU_SCREEN_ICON") {   // (tests: the icon drawn, as a PPM-like raw file)
                let _ = std::fs::write(p, &px);
            }
            #[cfg(target_os = "macos")]
            unsafe { mfb_set_app_icon(px.as_ptr(), 256, 256) };
        }
        if let Some(path) = shot.as_ref() {
            if t0.elapsed().as_millis() as u64 >= shot_ms {
                let mut ppm = format!("P6 240 240 255\n").into_bytes();
                for &p in fb.iter() {
                    let p = p as u32;
                    ppm.extend([((p >> 11) * 255 / 31) as u8, (((p >> 5) & 63) * 255 / 63) as u8, ((p & 31) * 255 / 31) as u8]);
                }
                let _ = std::fs::write(path, ppm);
                if let Ok(pp) = std::env::var("GURU_SCREEN_PANEL") {   // (tests: the whole panel, LEDs too)
                    let st = panel::State { lcd: &fb, enc_clicks: &enc_clicks, pot: 900, down: &down, leds: &leds, turning: &turning };
                    panel::draw(&mut buf, &base, &st);
                    let mut ppm = format!("P6 {} {} 255\n", W, H).into_bytes();
                    for &p in buf.iter() {
                        ppm.extend([(p >> 16) as u8, (p >> 8) as u8, p as u8]);
                    }
                    let _ = std::fs::write(pp, ppm);
                }
                eprintln!("{} frames, {}", frames, status.lock().unwrap());
                break;
            }
        }
        if !lit {
            fb.fill(0);
        }
        let r = if alone {
            let (ww, wh) = win.get_size();
            let (ww, wh) = (ww.max(1), wh.max(1));
            if frames == 0 {                         // (nothing from the FM-1 yet: what to do, on its screen)
                let st = panel::State { lcd: &fb, enc_clicks: &enc_clicks, pot: 900, down: &down, leds: &leds, turning: &turning };
                panel::draw(&mut buf, &base, &st);
                let (cx, cy, s) = ((panel::LCD_X + panel::LCD_N / 2) as f32, (panel::LCD_Y + panel::LCD_N / 2) as f32, panel::S);
                panel::text(&mut buf, cx, cy - 30.0 * s as f32, "CONNECT THE FM-1", 3 * s, 0xD65440);
                panel::text(&mut buf, cx, cy + 6.0 * s as f32, "USB, GURU-600 1.6", 2 * s, 0xEEE8D8);
                let n = panel::LCD_N;
                for y in 0..n {
                    let at = (panel::LCD_Y + y) * W + panel::LCD_X;
                    sq[y * n..(y + 1) * n].copy_from_slice(&buf[at..at + n]);
                }
                draw_alone(&mut abuf, ww, wh, &sq[..n * n], n);
            } else {
                for (d, &p) in rgb.iter_mut().zip(fb.iter()) {
                    let p = p as u32;
                    *d = ((p >> 11) * 255 / 31) << 16 | (((p >> 5) & 63) * 255 / 63) << 8 | (p & 31) * 255 / 31;
                }
                draw_alone(&mut abuf, ww, wh, &rgb, 240);
            }
            win.update_with_buffer(&abuf, ww, wh)
        } else {
            let st = panel::State { lcd: &fb, enc_clicks: &enc_clicks, pot: 900, down: &down, leds: &leds, turning: &turning };
            panel::draw(&mut buf, &base, &st);
            if frames == 0 {                         // (nothing from the FM-1 yet: what to do, on its screen)
                let (cx, cy, s) = ((panel::LCD_X + panel::LCD_N / 2) as f32, (panel::LCD_Y + panel::LCD_N / 2) as f32, panel::S);
                panel::text(&mut buf, cx, cy - 30.0 * s as f32, "CONNECT THE FM-1", 3 * s, 0xD65440);
                panel::text(&mut buf, cx, cy + 6.0 * s as f32, "USB, GURU-600 1.6", 2 * s, 0xEEE8D8);
            }
            win.update_with_buffer(&buf, W, H)
        };
        if r.is_err() {
            break;
        }
        if last_title.elapsed() >= Duration::from_millis(500) {
            win.set_title(&format!("Guru-600 Screen — {}", status.lock().unwrap()));
            last_title = Instant::now();
        }
    }
    quit.store(true, Ordering::Relaxed);
    let _ = th.join();
    if to_emulator {
        relaunch(false);
    }
}
