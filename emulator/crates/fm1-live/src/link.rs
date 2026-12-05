//! Guru-600 1.6.0 (5/12/2026, Marc: « l'intérêt d'un émulateur est d'émuler la machine : tout ce qu'on fait sur l'un est
//! répété sur l'autre, et vice-versa »): the emulator linked to a real FM-1 running the Guru-600 (1.6.0 or later).
//!
//! What the hands do on the FM-1's panel comes here and is played on the emulator's panel; what is done on the
//! emulator's panel (mouse, computer keyboard) goes to the FM-1, as if its own contacts were closed.
//!   to the FM-1:   F0 7D 47 36 50 01 F7 (again every 900 ms: it stops after 3 s without a word; 50 00 to stop),
//!                  F0 7D 47 36 49 00 b0 b1 n0 n1 n2 n3 F7 (the keys held here), 49 01 e c F7 (encoder e, c - 64 detents)
//!   from it:       F0 7D 47 36 50 00 b0 b1 n0 n1 n2 n3 F7 (its keys held), 50 01 e c F7 (its detents), 50 02 v0 v1 F7
//!                  (its MASTER pot) (Felucca/firmware/src/screen_mirror.c, the panel link)
//! Only each side's own hands travel: nothing goes round.
use std::sync::atomic::{AtomicBool, AtomicU32, Ordering};
use std::sync::{mpsc, Arc, Mutex};
use std::time::{Duration, Instant};

/// What goes to the FM-1.
pub enum ToFm1 {
    Keys { btn: u32, notes: u32 },
    Enc { enc: u8, clicks: i32 },
}

/// What the FM-1's hands do, as last heard.
#[derive(Default)]
pub struct Remote {
    pub btn: AtomicU32,
    pub notes: AtomicU32,
    /// the MASTER pot, 0..1023 (u32::MAX: not heard yet)
    pub pot: AtomicU32,
    /// detents turned, (matrix encoder, clicks), not yet played here
    pub enc: Mutex<Vec<(u8, i32)>>,
    pub linked: AtomicBool,
    /// the sound from the computer: this FM-1 silent while linked (its MASTER back when the link stops)
    pub mute_fm1: AtomicBool,
    /// synchronising: the FM-1's memory being read (the window's title says so)
    pub syncing: AtomicBool,
    /// (Marc, 5/12) the FM-1's memory taken by the emulator: at once, or once the "Attention" window was answered
    /// (main.rs): the link waits for it before the emulator's start is counted
    pub imported: AtomicBool,
    /// (Marc, 5/12) the emulator may become the FM-1: only once the emulator is chosen or shown (main.rs); in Screen,
    /// the FM-1 is neither started again nor read: its screen shows at once, never held up
    pub allow: AtomicBool,
    /// an FM-1 is connected (its ports found): the emulator, chosen, waits for its memory before it starts
    pub present: AtomicBool,
    /// the emulator in its own start (its splash, the application opening): the link waits for its end (main.rs)
    pub emu_booting: AtomicBool,
    /// (Marc, 5/12: presses lost) every change of the FM-1's keys, in order: main.rs plays one a frame, so that a
    /// press and its release that came together are both seen
    pub keys: Mutex<std::collections::VecDeque<(u32, u32)>>,
}

/// The FM-1's USB MIDI port (the Guru-600 calls it "Felucca"); never the emulator's own ("Guru-600"), nor the
/// Guru-600 Screen's or this program's
pub fn is_fm1(name: &str) -> bool {
    let l = name.to_lowercase();
    (l.contains("felucca") || l.contains("fm-1") || l.contains("fm1")) && !l.contains("fm1-live") && !l.contains("screen")
        && l != "guru-600"
}

fn frame_keys(btn: u32, notes: u32) -> [u8; 13] {
    [0xF0, 0x7D, 0x47, 0x36, 49, 0, (btn & 0x7F) as u8, (btn >> 7 & 0x7F) as u8, (notes & 0x7F) as u8,
     (notes >> 7 & 0x7F) as u8, (notes >> 14 & 0x7F) as u8, (notes >> 21 & 0x7F) as u8, 0xF7]
}

/// The link, in its own thread: finds the FM-1, asks for its panel, sends ours; again when it comes back.
/// Felucca's editor frames (F0 7D 46 4C cmd .. F7): the complete backup's LIST and GET (web/fm1backup.js, the editor's
/// guru-backupio.js): the FM-1 captures what it plays at LIST (editor_backup.c ed_bk_capture), then gives it in pieces
fn u32_7(n: u32) -> [u8; 5] { [ (n & 127) as u8, (n >> 7 & 127) as u8, (n >> 14 & 127) as u8, (n >> 21 & 127) as u8, (n >> 28 & 15) as u8 ] }
fn r32_7(a: &[u8], o: usize) -> Option<u32> {
    if a.len() < o + 5 || a[o + 4] > 15 { return None }
    Some(a[o] as u32 | (a[o + 1] as u32) << 7 | (a[o + 2] as u32) << 14 | (a[o + 3] as u32) << 21 | (a[o + 4] as u32) << 28)
}
fn crc32(b: &[u8]) -> u32 {
    let mut c = 0xffff_ffffu32;
    for &x in b { c ^= x as u32; for _ in 0..8 { c = if c & 1 != 0 { c >> 1 ^ 0xedb8_8320 } else { c >> 1 } } }
    !c
}
fn request(out: &mut midir::MidiOutputConnection, ed: &mpsc::Receiver<Vec<u8>>, cmd: u8, args: &[u8], ms: u64) -> Option<Vec<u8>> {
    while ed.try_recv().is_ok() {}
    let mut f = vec![0xF0, 0x7D, 0x46, 0x4C, cmd];
    f.extend_from_slice(args);
    f.push(0xF7);
    if std::env::var_os("GURU_LINK_DEBUG").is_some() { eprintln!("out {:02X?}", &f[..f.len().min(12)]); }
    out.send(&f).ok()?;
    let t0 = Instant::now();
    while t0.elapsed() < Duration::from_millis(ms) {
        if let Ok(a) = ed.recv_timeout(Duration::from_millis(20)) {
            if a.first() == Some(&cmd) { return Some(a[1..].to_vec()) }
        }
    }
    None
}
/// the FM-1's complete memory, as the editor's backup has it: (object, bytes)
pub fn capture(out: &mut midir::MidiOutputConnection, ed: &mpsc::Receiver<Vec<u8>>) -> Result<Vec<(u32, Vec<u8>)>, String> {
    capture_with(out, ed, &|_, _, _| None)
}
/// capture(), an object already known (its id, size and CRC) taken from `known` instead of read
fn capture_with(out: &mut midir::MidiOutputConnection, ed: &mpsc::Receiver<Vec<u8>>, known: &dyn Fn(u32, usize, u32) -> Option<Vec<u8>>) -> Result<Vec<(u32, Vec<u8>)>, String> {
    let a = request(out, ed, 65, &[], 3000).ok_or("no answer from the FM-1")?;
    if a.len() < 3 || a[0] != 1 { return Err("unexpected backup list".into()) }
    match a[1] { 0 => {}, 3 => return Err("stop the playback on the FM-1".into()), rc => return Err(format!("backup error {rc}")) }
    let n = a[2] as usize;
    if a.len() < 3 + n * 11 { return Err("short backup list".into()) }
    let mut objs = Vec::new();
    for i in 0..n {
        let p = 3 + i * 11;
        let (id, size, crc) = (a[p] as u32, r32_7(&a, p + 1).ok_or("bad size")? as usize, r32_7(&a, p + 6).ok_or("bad crc")?);
        if size > 0 {
            if let Some(b) = known(id, size, crc) { objs.push((id, b)); continue; }
        }
        let mut bytes = vec![0u8; size];
        let mut off = 0usize;
        while off < size {
            let k = (size - off).min(256);
            let mut args = vec![id as u8];
            args.extend_from_slice(&u32_7(off as u32));
            args.extend_from_slice(&[(k & 127) as u8, (k >> 7) as u8]);
            let mut r = None;
            for _ in 0..2 { r = request(out, ed, 66, &args, 1000); if r.is_some() { break } }
            let r = r.ok_or("the FM-1 stopped answering")?;
            if r.len() < 9 || r[0] as u32 != id || r[1] != 0 || r32_7(&r, 2) != Some(off as u32) || (r[7] as usize | (r[8] as usize) << 7) != k {
                return Err("unexpected backup piece".into());
            }
            let (mut i2, mut j) = (9usize, off);       // (7-bit groups: a byte of high bits, then up to 7 bytes)
            while j < off + k {
                let g = (off + k - j).min(7);
                let mask = *r.get(i2).ok_or("short piece")?; i2 += 1;
                for q in 0..g { bytes[j] = r.get(i2).copied().ok_or("short piece")? | ((mask >> q) & 1) << 7; i2 += 1; j += 1; }
            }
            off += k;
        }
        if crc32(&bytes) != crc { return Err("the FM-1 changed during the copy: try again with it stopped".into()) }
        objs.push((id, bytes));
    }
    Ok(objs)
}

/// (Marc, 5/12) capture(), reading only the objects whose size and CRC the FM-1's list gives differently from the
/// last copy kept (fm1-cache.bin next to the flash: id, crc, size, bytes, little-endian); the copy kept again after
fn capture_cached(out: &mut midir::MidiOutputConnection, ed: &mpsc::Receiver<Vec<u8>>) -> Result<Vec<(u32, Vec<u8>)>, String> {
    let path = crate::screen::mode_file().map(|f| f.with_file_name("fm1-cache.bin"));
    let mut cache: Vec<(u32, u32, Vec<u8>)> = Vec::new();
    if let Some(d) = path.as_ref().and_then(|p| std::fs::read(p).ok()) {
        let rd = |a: &[u8], o: usize| a.get(o..o + 4).map(|b| u32::from_le_bytes([b[0], b[1], b[2], b[3]]));
        let mut o = 0usize;
        while let (Some(id), Some(crc), Some(n)) = (rd(&d, o), rd(&d, o + 4), rd(&d, o + 8)) {
            let n = n as usize;
            let Some(b) = d.get(o + 12..o + 12 + n) else { break };
            cache.push((id, crc, b.to_vec()));
            o += 12 + n;
        }
    }
    let objs = capture_with(out, ed, &|id, size, crc| cache.iter().find(|c| c.0 == id && c.1 == crc && c.2.len() == size).map(|c| c.2.clone()))?;
    if let Some(p) = path {
        let mut f = Vec::new();
        for (id, b) in &objs {
            f.extend(id.to_le_bytes());
            f.extend((if b.is_empty() { 0 } else { crc32(b) }).to_le_bytes());
            f.extend((b.len() as u32).to_le_bytes());
            f.extend(b);
        }
        let _ = std::fs::write(&p, f);
    }
    Ok(objs)
}

pub fn start(remote: Arc<Remote>, rx: mpsc::Receiver<ToFm1>, quit: Arc<AtomicBool>, sync: mpsc::Sender<Vec<(u32, Vec<u8>)>>) -> std::thread::JoinHandle<()> {
    remote.pot.store(u32::MAX, Ordering::Relaxed);
    std::thread::spawn(move || {
        let mut restarted = false;                       // (this connection's FM-1 already started again from its memory)
        while !quit.load(Ordering::Relaxed) {
            let (Ok(mut mi), Ok(mo)) = (midir::MidiInput::new("Guru-600 link"), midir::MidiOutput::new("Guru-600 link")) else { return };
            mi.ignore(midir::Ignore::None);                   // (SysEx: midir ignores it unless asked)
            let pin = mi.ports().into_iter().find(|p| mi.port_name(p).map(|n| is_fm1(&n)).unwrap_or(false));
            let pout = mo.ports().into_iter().find(|p| mo.port_name(p).map(|n| is_fm1(&n)).unwrap_or(false));
            let (Some(pin), Some(pout)) = (pin, pout) else {
                while rx.try_recv().is_ok() {}   // (not "restarted = false": the FM-1 is gone a moment as it starts again)
                remote.present.store(false, Ordering::Relaxed);
                std::thread::sleep(Duration::from_millis(700));
                continue;
            };
            let name = mi.port_name(&pin).unwrap_or_default();
            remote.present.store(true, Ordering::Relaxed);
            let r = remote.clone();
            let mut buf: Vec<u8> = Vec::new();
            let (etx, erx) = mpsc::channel::<Vec<u8>>();
            let Ok(_cin) = mi.connect(&pin, "link", move |_, msg, _| {
                if std::env::var_os("GURU_LINK_DEBUG").is_some() { eprintln!("in {} bytes: {:02X?}", msg.len(), &msg[..msg.len().min(8)]); }
                for &b in msg {
                    if b == 0xF0 { buf.clear(); buf.push(b); continue; }
                    if buf.is_empty() || b >= 0xF8 { continue; }
                    buf.push(b);
                    if b != 0xF7 { if buf.len() > 4096 { buf.clear(); } continue; }
                    let f = std::mem::take(&mut buf);
                    if f.len() >= 6 && f[1..4] == [0x7D, 0x46, 0x4C] { let _ = etx.send(f[4..f.len() - 1].to_vec()); continue; }
                    if f.len() < 7 || f[1..5] != [0x7D, 0x47, 0x36, 50] { continue; }
                    match f[5] {
                        0 if f.len() >= 13 => {
                            r.btn.store(f[6] as u32 | (f[7] as u32) << 7, Ordering::Relaxed);
                            r.notes.store(f[8] as u32 | (f[9] as u32) << 7 | (f[10] as u32) << 14 | (f[11] as u32) << 21, Ordering::Relaxed);
                            let mut q = r.keys.lock().unwrap();
                            if q.len() < 256 { q.push_back((r.btn.load(Ordering::Relaxed), r.notes.load(Ordering::Relaxed))); }
                        }
                        1 if f.len() >= 9 => r.enc.lock().unwrap().push((f[6], f[7] as i32 - 64)),
                        2 if f.len() >= 9 => r.pot.store(f[6] as u32 | (f[7] as u32) << 7, Ordering::Relaxed),
                        _ => {}
                    }
                }
            }, ()) else { std::thread::sleep(Duration::from_secs(1)); continue };
            let Ok(mut out) = mo.connect(&pout, "link") else { std::thread::sleep(Duration::from_secs(1)); continue };
            // (Marc, 5/12) not while the FM-1's screen alone shows: wait for the emulator (the FM-1 still there)
            let mut gone = false;
            let mut probe_at = Instant::now();
            while !remote.allow.load(Ordering::Relaxed) {
                if quit.load(Ordering::Relaxed) { return }
                while rx.try_recv().is_ok() {}
                if probe_at.elapsed() >= Duration::from_secs(1) {
                    probe_at = Instant::now();
                    gone = !midir::MidiInput::new("Guru-600 probe").map(|p| p.ports().iter().any(|q| p.port_name(q).map(|n| n == name).unwrap_or(false))).unwrap_or(true);
                    if gone { break; }
                }
                std::thread::sleep(Duration::from_millis(100));
            }
            if gone { restarted = false; remote.present.store(false, Ordering::Relaxed); continue; }
            eprintln!("linked to the FM-1 ({name}): reading its memory");
            // first, this emulator becomes that FM-1: its whole memory (sounds, music, settings, places, samples)
            // read and put here; the machine starts again with it (main.rs Bk::Objs), then the panels go together
            remote.syncing.store(true, Ordering::Relaxed);
            std::thread::sleep(Duration::from_millis(500));   // (the connection settled: else the first request is lost)
            if !restarted {
                // once per connection: the FM-1 keeps what it plays in its flash and starts again (firmware
                // screen_mirror.c lnk_restart), so that both machines start from the very same memory and state, menus
                // and pages too (a tab's row, a page's own state: only in RAM); (Marc, 5/12: « 1 à 2 secondes près »)
                // a quick start, no splash (firmware main.c boot_quick): its port watched, gone then back
                restarted = true;
                let _ = out.send(&[0xF0, 0x7D, 0x47, 0x36, 50, 3, 0xF7]);
                drop(out);
                drop(_cin);
                let t0 = Instant::now();
                let here = || midir::MidiInput::new("Guru-600 probe").map(|p| p.ports().iter().any(|q| p.port_name(q).map(|n| is_fm1(&n)).unwrap_or(false))).unwrap_or(false);
                while here() && t0.elapsed() < Duration::from_millis(1500) { std::thread::sleep(Duration::from_millis(50)); }
                while !here() && t0.elapsed() < Duration::from_secs(6) { std::thread::sleep(Duration::from_millis(50)); }
                crate::screen::MIRROR_AGAIN.store(true, Ordering::Relaxed);   // (Screen: its connection made again)
                continue;
            }
            // its memory read, only what changed since the last time (the cache, kept on the disk: the samples once)
            let _ = out.send(&[0xF0, 0x7D, 0x47, 0x36, 50, 0, 0xF7]);
            let got = loop {
                if quit.load(Ordering::Relaxed) { return }
                match capture_cached(&mut out, &erx) {
                    Ok(objs) => break objs,
                    Err(e) => { eprintln!("FM-1 memory: {e}"); std::thread::sleep(Duration::from_secs(2)); }
                }
            };
            // (Marc, 5/12: the FM-1 and the emulator out of step from the start) the FM-1 tells its panel from now on,
            // while the emulator takes its memory and starts: what is done on it meanwhile waits here (main.rs plays
            // it once linked), instead of being lost
            let on = |m: bool| [0xF0, 0x7D, 0x47, 0x36, 50, 1, m as u8, 0xF7];
            let _ = out.send(&[0xF0, 0x7D, 0x47, 0x36, 50, 0, 0xF7]);   // (off, then on: everything as it is now)
            let _ = out.send(&on(remote.mute_fm1.load(Ordering::Relaxed)));
            remote.imported.store(false, Ordering::Relaxed);
            let _ = sync.send(got);
            while !remote.imported.load(Ordering::Relaxed) && !quit.load(Ordering::Relaxed) {
                while rx.try_recv().is_ok() {}
                std::thread::sleep(Duration::from_millis(50));
            }
            // the emulator's start (run fast, or its splash at the opening): nothing played meanwhile
            let t0 = Instant::now();
            let mut last_on = Instant::now();
            while (t0.elapsed() < Duration::from_millis(1000) || (remote.emu_booting.load(Ordering::Relaxed) && t0.elapsed() < Duration::from_secs(10)))
                && !quit.load(Ordering::Relaxed) {
                while rx.try_recv().is_ok() {}
                if last_on.elapsed() >= Duration::from_millis(900) {   // (the FM-1's link kept on meanwhile)
                    last_on = Instant::now();
                    let _ = out.send(&on(remote.mute_fm1.load(Ordering::Relaxed)));
                }
                std::thread::sleep(Duration::from_millis(50));
            }
            remote.syncing.store(false, Ordering::Relaxed);
            remote.linked.store(true, Ordering::Relaxed);
            let _ = out.send(&on(remote.mute_fm1.load(Ordering::Relaxed)));
            let (mut last_on, mut last_check) = (Instant::now(), Instant::now());
            loop {
                if quit.load(Ordering::Relaxed) {
                    let _ = out.send(&frame_keys(0, 0));
                    let _ = out.send(&[0xF0, 0x7D, 0x47, 0x36, 50, 0, 0xF7]);
                    return;
                }
                while let Ok(m) = rx.try_recv() {
                    let ok = match m {
                        ToFm1::Keys { btn, notes } => out.send(&frame_keys(btn, notes)).is_ok(),
                        ToFm1::Enc { enc, clicks } => out.send(&[0xF0, 0x7D, 0x47, 0x36, 49, 1, enc, (clicks.clamp(-63, 63) + 64) as u8, 0xF7]).is_ok(),
                    };
                    if !ok { break; }
                }
                if last_on.elapsed() >= Duration::from_millis(900) {
                    last_on = Instant::now();
                    if out.send(&on(remote.mute_fm1.load(Ordering::Relaxed))).is_err() { break; }
                }
                if last_check.elapsed() >= Duration::from_secs(1) {   // (the FM-1 unplugged: its port is gone)
                    last_check = Instant::now();
                    let still = midir::MidiInput::new("Guru-600 probe").map(|p| p.ports().iter().any(|q| p.port_name(q).map(|n| n == name).unwrap_or(false))).unwrap_or(true);
                    if !still { break; }
                }
                std::thread::sleep(Duration::from_millis(4));
            }
            eprintln!("the FM-1 went away");
            restarted = false;
            remote.present.store(false, Ordering::Relaxed);
            remote.linked.store(false, Ordering::Relaxed);
            remote.syncing.store(false, Ordering::Relaxed);
            remote.btn.store(0, Ordering::Relaxed);
            remote.notes.store(0, Ordering::Relaxed);
            { let mut q = remote.keys.lock().unwrap(); q.clear(); q.push_back((0, 0)); }
        }
    })
}
