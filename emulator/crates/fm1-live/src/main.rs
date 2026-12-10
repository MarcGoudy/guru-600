#![cfg_attr(windows, windows_subsystem = "windows")]   // Guru-600: no console window behind the synth
//! Play the emulated FM-1 live.
//!
//!   fm1-live [--bin work/felucca_xip.bin] [--entry 0x02000120] [--mhz 240]
//!   fm1-live --bench 3000          # headless: how fast does it run?
//!   fm1-live --fwsc FM-1.fwsc [--syx bank.syx]   # M-VAVE's stock firmware, from its package
//!   fm1-live ... --flash unit.bin  # the flash chip from this file (if it is there), back to it at the end
//!
//! The emulator runs on its own thread, paced to the wall clock: its
//! emulated time stays a little ahead of real time and the I2S output is
//! streamed to the default audio device. The window is the FM-1's front
//! panel (panel.rs): click or drag across the keys, click buttons, drag a
//! knob up/down or scroll over it; MASTER is the volume pot. Button and key
//! LEDs follow the firmware's LED lines.
//!
//! Keyboard: A W S E D F T G Y H U J K O L P ; ' = C4..F5 (piano layout),
//! Z / X = OCT- / OCT+, Space = PLAY, R = REC, 1..0 = FX SEL ENV LFO EDIT
//! GLO HOME SAVE ARP SEQ, Left/Right = SELECT, Up/Down = PRESETS,
//! , / . = ALGORITHM, Esc quits.
//!
//! MIDI: every MIDI input of this computer plays the synth through its MIDI IN jack
//! (`--midi none` turns that off, `--midi NAME` takes the inputs whose name contains NAME);
//! `--midi-ch N` sends channel messages to channel N (M-VAVE's firmware listens on 2).
//!
//! `--flaky-core1 RATE [--seed N]`: core 1 misreads RAM now and then, as on some units
//! (fm1_soc::flaky), for trying a firmware's fallback to one core.

use cpal::traits::{DeviceTrait, HostTrait, StreamTrait};
use fm1_core::{Bus, Cpu};
use fm1_soc::{machine, Action, Soc, VEC_BASE};
use minifb::{Key, KeyRepeat, MouseButton, MouseMode, ScaleMode, Window, WindowOptions};
use panel::{Ctl, ENCS, H, W};
/// Guru-600: on the Mac, the FM-1 panel drawn twice as fine as its window (panel.rs), sharp on a
/// Retina screen; on Windows at the window's size (GDI's stretch would spoil the halving)
const PANEL_SCALE: usize = if cfg!(windows) { 1 } else { 2 };

mod backup;
#[path = "../../fm1-emu/src/buildinfo.rs"]
mod buildinfo;
mod panel;
mod panel_smk;
mod screen;
mod link;
mod intro;
#[cfg(windows)]
mod win;
use std::collections::VecDeque;
use std::sync::atomic::{AtomicBool, AtomicU64, Ordering};
use std::sync::{mpsc, Arc, Mutex};
use std::time::{Duration, Instant};

const RAM_BASE: u32 = 0x01c0_0000;
const RAM_SIZE: usize = 1 << 20;
/// How far emulated time runs ahead of the wall clock before audio starts.
const LEAD_MS: f64 = 60.0;
/// Once the firmware streams audio, the emulator runs whenever less than
/// this much sound is queued: the audio device sets the pace.
const AUDIO_TARGET_MS: f64 = 50.0;
/// Guru-600: the audio kept ahead, ms (the menu Audio: 20, 35, 50; AUDIO_TARGET_MS by default), kept in the file
/// `latency` next to the flash file
static TARGET_MS: std::sync::atomic::AtomicU32 = std::sync::atomic::AtomicU32::new(AUDIO_TARGET_MS as u32);
fn target_ms() -> f64 { TARGET_MS.load(std::sync::atomic::Ordering::Relaxed) as f64 }
fn lead_ms() -> f64 { LEAD_MS - AUDIO_TARGET_MS + target_ms() }
fn latency_file(o: &Opts) -> Option<std::path::PathBuf> {
    o.flash.as_ref().and_then(|f| std::path::Path::new(f).parent().map(|d| d.join("latency")))
}
/// Guru-600: the panel's colour (the menu Color: M-VAVE's six, panel::COLOURS), kept in the file
/// `colour` next to the flash file
fn colour_file(o: &Opts) -> Option<std::path::PathBuf> {
    o.flash.as_ref().and_then(|f| std::path::Path::new(f).parent().map(|d| d.join("colour")))
}
fn load_colour(o: &Opts) {
    if let Some(i) = colour_file(o).and_then(|f| std::fs::read_to_string(f).ok()).and_then(|s| s.trim().parse::<usize>().ok()) {
        panel::set_colour(i);
    }
}

#[derive(Clone)]
struct Opts {
    bin: String,
    entry: u32,
    mhz: u64,
    bench: Option<u64>,
    /// Headless: run this many ms with a chord held, save the panel image.
    shot: Option<u64>,
    /// What runs, for the window title.
    name: String,
    /// M-VAVE's stock firmware from its update package (fm1_soc::stock_from_package)
    fwsc: Option<String>,
    /// a DX7 32-voice bank for the stock firmware's slots 1-32
    syx: Option<String>,
    /// MIDI inputs to play from: "all", "none", or part of an input's name
    midi: String,
    /// channel messages sent to this channel (1-16; 0 = as sent)
    midi_ch: u8,
    /// a flaky core 1 (fm1_soc::flaky): the chance that one of its RAM loads misreads
    flaky_core1: Option<f64>,
    /// its generator's seed (default 1)
    seed: Option<u64>,
    /// --flash FILE: the flash chip's contents from FILE at the start (if it exists; after the
    /// package is installed), written back to it at the end (bench, shot, or the window closed)
    flash: Option<String>,
    /// Guru-600: --help-menu TITLE ITEM FILE: a menu TITLE whose ITEM opens FILE (the user guide)
    help: Option<(String, String, String)>,
    /// Guru-600: --backup-menu TITLE EXPORT IMPORT: the memory as a Felucca web editor backup, and back (backup.rs)
    backup: Option<(String, String, String)>,
    /// Guru-600: --window-menu TITLE: the Window menu, added last (minifb makes each menu added the Mac's window menu:
    /// its Fill, Center, Move & Resize... go there, not into Audio or Backup)
    window_menu: Option<String>,
}

/// The firmware catalog web/firmwares.json as (id, name, version, image path): each image is
/// reference/firmwares/<id>.xip.bin (tools/fetch_firmwares.mjs). A small scan for the string
/// fields, enough for this file; no JSON dependency.
fn catalog() -> Vec<(String, String, String, String)> {
    let Ok(text) = std::fs::read_to_string("web/firmwares.json") else { return Vec::new() };
    let field = |obj: &str, key: &str| -> Option<String> {
        let at = obj.find(&format!("\"{key}\": \""))? + key.len() + 5;
        Some(obj[at..at + obj[at..].find('"')?].to_string())
    };
    text.split("{ \"id\"").skip(1).filter_map(|chunk| {
        let obj = format!("{{ \"id\"{chunk}");
        if obj.contains("\"byo\": true") {
            return None; // M-VAVE's own, brought by the user: --fwsc FM-1.fwsc
        }
        let id = field(&obj, "id")?;
        let path = format!("reference/firmwares/{id}.xip.bin");
        Some((id, field(&obj, "name")?, field(&obj, "version")?, path))
    }).collect()
}

/// Guru-600 on the Mac: the program is the app's executable itself (Contents/MacOS/Guru-600), so that macOS's
/// "Open Anyway" covers it: a shell launcher that exec'd a second program got that one blocked with no way to allow
/// it. Started with no arguments, it makes the options the launcher gave: the firmware and the user guide in
/// Contents/Resources, the flash memory kept in ~/Library/Application Support/Guru-600/flash.bin, the menus in the
/// user's language.
#[cfg(target_os = "macos")]
fn mac_default_args() -> Option<Vec<String>> {
    use std::path::PathBuf;
    let exe = std::env::current_exe().ok()?;
    let res: PathBuf = exe.parent()?.parent()?.join("Resources");
    let fwsc = res.join("guru-600.fwsc");
    if !fwsc.exists() {
        return None;
    }
    let data = PathBuf::from(std::env::var_os("HOME")?).join("Library/Application Support/Guru-600");
    let _ = std::fs::create_dir_all(&data);
    let loc = std::process::Command::new("/usr/bin/defaults").args(["read", "-g", "AppleLocale"]).output()
        .map(|o| String::from_utf8_lossy(&o.stdout).to_lowercase()).unwrap_or_default();
    let w: [&str; 7] = match loc.get(..2).unwrap_or("") {
        "fr" => ["Aide", "Notice d'utilisation du Guru-600", "Sauvegarde", "Exporter une sauvegarde…", "Importer une sauvegarde…", "Fenêtre", "À propos du Guru-600"],
        "de" => ["Hilfe", "Guru-600 Bedienungsanleitung", "Backup", "Backup exportieren…", "Backup importieren…", "Fenster", "Über Guru-600"],
        "es" => ["Ayuda", "Manual de usuario del Guru-600", "Copia de seguridad", "Exportar copia de seguridad…", "Importar copia de seguridad…", "Ventana", "Acerca de Guru-600"],
        "it" => ["Aiuto", "Manuale d'uso del Guru-600", "Backup", "Esporta backup…", "Importa backup…", "Finestra", "Informazioni su Guru-600"],
        _ => ["Help", "Guru-600 User Guide", "Backup", "Export Backup…", "Import Backup…", "Window", "About Guru-600"],
    };
    let s = |p: PathBuf| p.to_string_lossy().into_owned();
    let f = res.join("Notice").join("fonts");
    Some(vec![
        "Guru-600".into(),
        "--fwsc".into(), s(fwsc),
        "--flash".into(), s(data.join("flash.bin")),
        "--help-menu".into(), w[0].into(), w[1].into(), s(res.join("Notice").join("index.html")),
        "--backup-menu".into(), w[2].into(), w[3].into(), w[4].into(),
        "--window-menu".into(), w[5].into(),
        "--about".into(), w[6].into(), "guru-600".into(), "A PROPHET-600 TRIBUTE".into(), match option_env!("GURU_VERSION") { Some(v) => format!("by Marc Massé, v{v}"), None => "by Marc Massé".into() },   // (21/11/2026 : la version du firmware, donnée par make_dossier.sh ; elle était écrite en dur, restée à 1.1.0)
        "based on Felucca by Leo Kuroshita".into(), s(f.join("MonRong.ttf")), s(f.join("InterTight.ttf")),
    ])
}

fn parse() -> Option<Opts> {
    let a: Vec<String> = std::env::args().filter(|x| x != "--screen").collect();   // (--screen: main's, the view)
    #[cfg(windows)]
    let a = if a.len() == 1 { win::default_args().unwrap_or(a) } else { a };   // Guru-600: a double-click on Guru-600.exe
    #[cfg(target_os = "macos")]
    let a = if a.len() == 1 { mac_default_args().unwrap_or(a) } else { a };   // Guru-600: the app's own executable, double-clicked
    let mut o = Opts { bin: "work/felucca_xip.bin".into(), entry: 0x0200_0120, mhz: 240, bench: None, shot: None,
                       name: "Felucca".into(), fwsc: None, syx: None, midi: "all".into(), midi_ch: 0,
                       flaky_core1: None, seed: None, flash: None, help: None, backup: None, window_menu: None };
    let mut i = 1;
    while i < a.len() {
        match a[i].as_str() {
            "--bin" => {
                o.bin = a.get(i + 1)?.clone();
                o.name = o.bin.rsplit('/').next().unwrap_or("").trim_end_matches(".bin").trim_end_matches(".xip").to_string();
            }
            "--fw" => {
                // a firmware from web/firmwares.json by id (`--fw list` lists them)
                let want = a.get(i + 1)?;
                let cat = catalog();
                if want == "list" {
                    for (id, name, ver, path) in &cat {
                        let have = if std::path::Path::new(path).exists() { "" } else { "  (missing: node tools/fetch_firmwares.mjs)" };
                        println!("{id:14} {name} {ver}{have}");
                    }
                    std::process::exit(0);
                }
                let (_, name, ver, path) = cat.into_iter().find(|f| &f.0 == want)?;
                o.bin = path;
                o.name = format!("{name} {ver}");
            }
            "--fwsc" => {
                let path = a.get(i + 1)?;
                o.fwsc = Some(path.clone());
                // (the window's title: the package's name, `FM-1` for M-VAVE's own FM-1.fwsc)
                o.name = std::path::Path::new(path).file_stem().map_or("".into(), |s| s.to_string_lossy().into_owned());
            }
            "--syx" => o.syx = Some(a.get(i + 1)?.clone()),
            "--midi" => o.midi = a.get(i + 1)?.clone(),
            "--midi-ch" => o.midi_ch = a.get(i + 1)?.parse().ok().filter(|c| *c <= 16)?,
            "--entry" => o.entry = u32::from_str_radix(a.get(i + 1)?.trim_start_matches("0x"), 16).ok()?,
            "--mhz" => o.mhz = a.get(i + 1)?.parse().ok()?,
            "--bench" => o.bench = Some(a.get(i + 1)?.parse().ok()?),
            "--shot" => o.shot = Some(a.get(i + 1)?.parse().ok()?),
            "--flaky-core1" => o.flaky_core1 = Some(a.get(i + 1)?.parse::<f64>().ok().filter(|r| (0.0..=1.0).contains(r))?),
            "--seed" => o.seed = Some(a.get(i + 1)?.parse().ok()?),
            "--flash" => o.flash = Some(a.get(i + 1)?.clone()),
            "--help-menu" => {
                o.help = Some((a.get(i + 1)?.clone(), a.get(i + 2)?.clone(), a.get(i + 3)?.clone()));
                i += 2;
            }
            "--window-menu" => o.window_menu = Some(a.get(i + 1)?.clone()),
            "--about" => {
                // Guru-600: --about TITLE NAME LINE1 LINE2 LINE3 LOGO_FONT TEXT_FONT: the About item's title and its window
                // (the vendored minifb's GuruAbout reads them from the environment, as the menu bar is made)
                for (j, k) in ["GURU_ABOUT_TITLE", "GURU_ABOUT_NAME", "GURU_ABOUT_LINE1", "GURU_ABOUT_LINE2", "GURU_ABOUT_LINE3",
                               "GURU_ABOUT_LOGO_FONT", "GURU_ABOUT_TEXT_FONT"].iter().enumerate() {
                    std::env::set_var(k, a.get(i + 1 + j)?);
                }
                i += 6;
            }
            "--backup-menu" => {
                o.backup = Some((a.get(i + 1)?.clone(), a.get(i + 2)?.clone(), a.get(i + 3)?.clone()));
                i += 2;
            }
            _ => return None,
        }
        i += 2;
    }
    Some(o)
}

/// The machine: cpu0 + SoC, stepped with interrupts and the peripheral clock; cpu1 once
/// the firmware releases it.
struct Machine {
    cpu: Cpu,
    /// The second core, from when cpu0 releases it (fm1_soc::machine).
    cpu1: Option<Cpu>,
    soc: Soc,
    /// FM1_SKIP_LOG: where idle skips happen (pc -> count).
    skip_log: Option<std::collections::HashMap<u32, u64>>,
    /// Run micro-ops in blocks (FM1_NO_BLOCKS=1: the reference per-step loop).
    blocks: bool,
    pending_tick: bool,
    /// FM1_WATCH_LEDPUT=after_ms: report led_put(…, 25, on) calls (debug)
    watch_call: Option<(u32, u64)>,
    watch_hits: u32,
    /// Guru-600: how it was started, for a restart the firmware asks for (`reboot`)
    opts: Opts,
}

impl Machine {
    fn new(o: &Opts) -> std::io::Result<Self> {
        let stock = match &o.fwsc {
            Some(path) => {
                let syx = o.syx.as_ref().map(std::fs::read).transpose()?;
                let pkg = std::fs::read(path)?;
                let st = fm1_soc::stock_from_package(&pkg, syx.as_deref())
                    .map_err(|e| std::io::Error::new(std::io::ErrorKind::InvalidData, format!("{path}: {e}")))?;
                Some(st)
            }
            None => None,
        };
        let image = match &stock {
            Some(st) => st.xip.clone(),
            None => std::fs::read(&o.bin)?,
        };
        let mut soc = Soc::new(RAM_SIZE, image);
        soc.periph.hz = o.mhz * 1_000_000;
        soc.periph.skip_idle = true;
        soc.flaky_core1 = o.flaky_core1.map(|rate| fm1_soc::flaky::FlakyCore1::new(rate, o.seed.unwrap_or(1)));
        let mut cpu = Cpu::new(stock.as_ref().map_or(o.entry, |st| st.entry));
        cpu.jit_on = std::env::var("FM1_NO_JIT").is_err();
        // the SPL hands cpu0 over in user mode (see fm1-emu)
        cpu.user = std::env::var_os("FM1_SUPERVISOR_START").is_none();
        // the SPL's boot-parameter struct (see fm1-emu): an all-zero pair
        let params = RAM_BASE + 0x7fc00;
        soc.write32(params, params + 0x40);
        cpu.regs[0] = params;
        if let Some(st) = &stock {
            cpu.regs[0] = fm1_soc::stock_boot(&mut soc, &st.flash, params, st.board);
        }
        if let Some(path) = o.flash.as_ref().filter(|p| std::path::Path::new(p).exists()) {
            let f = std::fs::read(path)?;
            if f.len() != fm1_soc::FLASH_SIZE {
                return Err(std::io::Error::new(std::io::ErrorKind::InvalidData, format!("{path}: not a {} byte flash image", fm1_soc::FLASH_SIZE)));
            }
            // Guru-600: the firmware is the one given (--fwsc), the file brings back the data above it only (an
            // older firmware kept in the file would replace a newer one, and a mixed image does not boot)
            let mut f = f;
            let keep = (fm1_soc::XIP_FLASH_OFFSET + soc.xip.len() + 4095) & !4095;
            f[..keep.min(fm1_soc::FLASH_SIZE)].copy_from_slice(&soc.flash.mem[..keep.min(fm1_soc::FLASH_SIZE)]);
            soc.restore_flash(&f);
        }
        let skip_log = std::env::var("FM1_SKIP_LOG").ok().map(|_| Default::default());
        let blocks = std::env::var("FM1_NO_BLOCKS").is_err();
        let watch_call = std::env::var("FM1_WATCH_LEDPUT").ok().and_then(|v| v.parse().ok()).map(|ms| (0x0201_ad60u32, ms));
        let blocks = blocks && watch_call.is_none();
        Ok(Self { cpu, cpu1: None, soc, skip_log, blocks, pending_tick: false, watch_call, watch_hits: 0, opts: o.clone() })
    }

    /// Guru-600: the machine started again with this flash (an imported backup: backup.rs), as a FM-1 that restarts
    fn restart_with(&mut self, flash: &[u8]) -> Result<(), String> {
        let mut o = self.opts.clone();
        o.flash = None;
        let mut m = Machine::new(&o).map_err(|e| e.to_string())?;
        m.soc.restore_flash(flash);
        m.soc.periph.adc_value = self.soc.periph.adc_value;
        *self = m;
        Ok(())
    }

    /// Guru-600: the chip reset the firmware asked for (hal fm1_reboot, after RESET GURU-600 or a crash): the machine
    /// started again with the flash as it is now, as a FM-1 that restarts. False when none was asked for
    /// (Marc, 6/12/2026: « attendre 1 minute, personne ne le fera jamais ») before the memory goes to its file as
    /// the application quits or is switched off: the Guru-600 firmware told to keep what it plays now (F0 7D 47 36 50 3
    /// F7, screen_mirror.c lnk_restart: the autosave, the settings, the places, then a restart), run until that
    /// restart (its sign it is done) or 1.5 s; a firmware that does not know it just runs on. The restart is not done
    fn keep_now(&mut self) {
        self.soc.usb.out_q.extend(fm1_soc::usb::packets(&[0xF0, 0x7D, 0x47, 0x36, 50, 3, 0xF7]));
        let t0 = Instant::now();
        while !self.soc.p33.reset_req && t0.elapsed() < Duration::from_millis(1500) {
            if self.run(200_000).is_err() {
                break;
            }
            self.soc.periph.audio.clear();
            self.soc.usb.in_q.clear();
        }
    }

    fn reboot_if_asked(&mut self) -> bool {
        if !self.soc.p33.reset_req {
            return false;
        }
        let flash = self.soc.flash.mem.to_vec();
        let mut o = self.opts.clone();
        o.flash = None;
        match Machine::new(&o) {
            Ok(mut m) => {
                m.soc.restore_flash(&flash);
                m.soc.periph.adc_value = self.soc.periph.adc_value; // (the MASTER pot where it is)
                *self = m;
                true
            }
            Err(e) => {
                eprintln!("restart: {e}");
                self.soc.p33.reset_req = false;
                false
            }
        }
    }

    /// Run n instructions of cpu0, and of cpu1 alongside once it is running
    /// (fm1_soc::machine). FM1_NO_BLOCKS: the per-step reference loop, cpu0 only.
    fn run(&mut self, n: u32) -> Result<(), String> {
        if !self.blocks {
            return self.run_steps(n);
        }
        let jit = self.cpu.jit_on;
        let Machine { cpu, cpu1, soc, pending_tick, .. } = self;
        machine::run_dual(cpu1, soc, n, RAM_SIZE, jit, |soc, k| machine::run_blocks(cpu, soc, k, pending_tick))
    }

    /// The reference loop: one instruction per iteration.
    fn run_steps(&mut self, n: u32) -> Result<(), String> {
        for _ in 0..n {
            if self.soc.periph.tick() {
                self.soc.advance(0);
            }
            self.soc.periph.in_isr = !self.cpu.irq_levels.is_empty();
            if self.soc.periph.any_pending() {
                if let Some((irq, prio)) = self.soc.pending_irq() {
                    if self.cpu.irq_ready(prio) {
                        let handler = self.soc.read32(VEC_BASE + 4 * irq as u32);
                        self.cpu.interrupt(handler, prio);
                    }
                }
            }
            if let Some((bpc, after)) = self.watch_call {
                if self.cpu.pc == bpc && self.cpu.regs[2] != 0 && self.soc.periph.ms() >= after && self.watch_hits < 60 {
                    self.watch_hits += 1;
                    println!("led_put(arr {:#x}, id {}, on {}) from {:#010x}", self.cpu.regs[0], self.cpu.regs[1], self.cpu.regs[2], self.cpu.rets);
                }
            }
            let (pc, sk) = (self.cpu.pc, self.soc.periph.skipped);
            if let Err(e) = self.cpu.step(&mut self.soc) {
                return Err(format!("{e:?} at pc {:#010x}", self.cpu.pc));
            }
            if self.skip_log.is_some() && self.soc.periph.skipped != sk {
                *self.skip_log.as_mut().unwrap().entry(pc).or_insert(0) += 1;
            }
        }
        Ok(())
    }
}

/// Ask for a performance core: macOS runs default-QoS background threads on
/// the efficiency cores, which made the emulator ~40% slower than on main.
fn high_priority() {
    #[cfg(windows)]
    win::high_priority();                            // (Guru-600: the emulation ahead of ordinary work on Windows too)
    #[cfg(target_os = "macos")]
    {
        extern "C" {
            fn pthread_set_qos_class_self_np(qos_class: u32, relative_priority: i32) -> i32;
        }
        const QOS_CLASS_USER_INTERACTIVE: u32 = 0x21;
        unsafe {
            pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
        }
    }
}

fn bench(o: &Opts, ms: u64) {
    let mut m = match Machine::new(o) {
        Ok(m) => m,
        Err(e) => { eprintln!("cannot read {}: {e}", o.bin); std::process::exit(1); },
    };
    if std::env::var("FM1_BENCH_NOKEYS").is_ok() {
        m.soc.periph.script.clear();
    } else if script_keys(&mut m) {
    } else {
    m.soc.periph.script.push_back((m.soc.periph.cycle_of_ms(800), Action::Key { id: 21, down: true }));
    m.soc.periph.script.push_back((m.soc.periph.cycle_of_ms(900), Action::Key { id: 25, down: true }));
    m.soc.periph.script.push_back((m.soc.periph.cycle_of_ms(1000), Action::Key { id: 28, down: true }));
    }
    m.cpu.profile = std::env::var("FM1_BENCH_ROUTES").is_ok();
    let warmup = std::env::var("FM1_WARMUP_MS").ok().and_then(|v| v.parse::<u64>().ok()).unwrap_or(1000).min(ms.saturating_sub(1));
    let mut steady = None;
    let t = Instant::now();
    let mut insns = 0u64;
    let mut pcs: std::collections::HashMap<u32, u64> = std::collections::HashMap::new();
    let sample = std::env::var("FM1_BENCH_PCS").is_ok();
    let panel = std::env::var_os("FM1_BENCH_PANEL").is_some();
    let mut led_tail = false;
    while m.soc.periph.ms() < ms {
        if panel && !led_tail && m.soc.periph.ms() + 40 >= ms {
            // (the LEDs' on-fractions from here: the last 40 ms, as --shot shows them)
            let _ = m.soc.periph.led_take();
            led_tail = true;
        }
        if steady.is_none() && m.soc.periph.ms() >= warmup {
            steady = Some((Instant::now(), m.soc.periph.ms()));
        }
        if sample && m.soc.periph.ms() > ms / 2 {
            for _ in 0..1000 {
                if let Err(e) = m.run(97) {
                    halted(&e);
                    std::process::exit(1);
                }
                *pcs.entry(m.cpu.pc).or_insert(0) += 1;
            }
            insns += 97_000;
            continue;
        }
        if let Err(e) = m.run(100_000) {
            halted(&e);
            std::process::exit(1);
        }
        insns += 100_000;
        if let Some(c1) = m.cpu1.as_mut() {
            c1.profile = m.cpu.profile;
        }
        if std::env::var_os("FM1_BENCH_TRACE").is_some() {
            // a checkpoint to diff between runs (JIT against the interpreter)
            eprintln!("cp {insns} cyc {} pc {:#010x} sp {:#x} r {:x?}", m.soc.periph.cycles, m.cpu.pc, m.cpu.sp, &m.cpu.regs[..8]);
        }
    }
    if sample {
        let mut v: Vec<_> = pcs.into_iter().collect();
        v.sort_by(|a, b| b.1.cmp(&a.1));
        let tot: u64 = v.iter().map(|x| x.1).sum();
        for (pc, n) in v.iter().take(25) {
            println!("pc {pc:#010x} {:5.1}%", 100.0 * *n as f64 / tot as f64);
        }
    }
    let wall = t.elapsed().as_secs_f64();
    let steady_rt = steady.map(|(t, start)| (m.soc.periph.ms() - start) as f64 / 1000.0 / t.elapsed().as_secs_f64());
    let frames = m.soc.periph.audio.len() / 2;
    println!("steady: {:?}x real time; {frames} real audio frames", steady_rt);
    if let Ok(path) = std::env::var("FM1_BENCH_JSON") {
        let json = format!("{{\"emulatedMs\":{},\"wallSeconds\":{wall},\"realtime\":{},\"audioFrames\":{frames},\"steadyRealtime\":{}}}\n",
            m.soc.periph.ms(), m.soc.periph.ms() as f64 / 1000.0 / wall,
            steady_rt.map_or_else(|| "null".to_owned(), |v| v.to_string()));
        std::fs::write(path, json).expect("write benchmark JSON");
    }
    println!("icache: {} decodes for {} instructions", m.cpu.decodes, insns);
    if let Some(c1) = &m.cpu1 {
        println!("cpu1: {} instructions ({:.1} M per emulated s)", c1.insn_count, c1.insn_count as f64 / 1e3 / ms as f64);
    }
    let ls = &m.soc.loop_skip;
    if ls.enabled {
        println!("loop skip: {:.1}% of cycles ({} probes, {} found a loop)", 100.0 * ls.skipped as f64 / m.soc.periph.cycles.max(1) as f64, ls.probes, ls.hits);
    }
    if let Some(f) = &m.soc.flaky_core1 {
        println!("flaky core 1: {} misreads in {} RAM loads", f.misreads, f.loads);
    }
    if let Ok(path) = std::env::var("FM1_BENCH_WAV") {
        let bytes: Vec<u8> = m.soc.periph.audio.iter().flat_map(|s| s.to_le_bytes()).collect();
        let _ = std::fs::write(&path, bytes);
        println!("audio: {} samples -> {path}", m.soc.periph.audio.len());
    }
    dump_ram(&mut m);
    if let Ok(path) = std::env::var("FM1_BENCH_PANEL") {
        let leds = m.soc.periph.led_take();
        match write_panel(&mut m, &[false; 41], &leds, &path) {
            Ok(()) => println!("panel at {} ms -> {path}", m.soc.periph.ms()),
            Err(e) => eprintln!("{path}: {e}"),
        }
    }
    if std::env::var("FM1_BENCH_KEEP").is_ok() {       // (the test of keep_now: the end as the application quits)
        m.keep_now();
    }
    save_flash(&m, o.flash.as_ref());
    if m.cpu.profile {
        println!("JIT cpu0: {}", m.cpu.jit_profile_json());
        if let Some(c1) = &m.cpu1 { println!("JIT cpu1: {}", c1.jit_profile_json()); }
        let tot: u64 = m.cpu.route_hist.iter().sum();
        println!("slow path: {} of {} instructions ({:.1}%)", tot, insns, 100.0 * tot as f64 / insns as f64);
        for (i, n) in m.cpu.route_hist.iter().enumerate().filter(|(_, n)| **n > 0) {
            println!("route {i:2}: {:5.1}%", 100.0 * *n as f64 / tot as f64);
        }
        let mut v: Vec<_> = m.cpu.slow_hist.iter().collect();
        v.sort_by(|a, b| b.1.cmp(a.1));
        for (name, n) in v.iter().take(40) {
            println!("slow {name:28} {:5.2}%", 100.0 * **n as f64 / tot as f64);
        }
        if let Some(c1) = &m.cpu1 {
            let t1: u64 = c1.route_hist.iter().sum();
            let mut v: Vec<_> = c1.slow_hist.iter().collect();
            v.sort_by(|a, b| b.1.cmp(a.1));
            println!("cpu1 slow path: {} of {} counted", t1 - c1.route_hist[31], t1);
            for (name, n) in v.iter().take(25) {
                println!("cpu1 slow {name:28} {:5.2}%", 100.0 * **n as f64 / t1.max(1) as f64);
            }
        }
    }
    let p = &m.soc.periph;
    println!(
        "{} ms emulated at {} MHz in {:.2} s wall: {:.2}x real time, {:.1} M instructions/s, {:.0}% of cycles skipped as idle",
        p.ms(),
        o.mhz,
        wall,
        p.ms() as f64 / 1000.0 / wall,
        insns as f64 / wall / 1e6,
        100.0 * p.skipped as f64 / p.cycles.max(1) as f64
    );
}

// ---------------------------------------------------------------- audio --

struct AudioRing {
    q: Mutex<VecDeque<i16>>,
    /// Set once the firmware has produced sound (silence before that is boot).
    started: AtomicBool,
    underruns: AtomicU64,
}

fn start_audio(ring: Arc<AudioRing>) -> Result<cpal::Stream, String> {
    let host = cpal::default_host();
    let dev = host.default_output_device().ok_or("no audio output device")?;
    let cfg = dev.default_output_config().map_err(|e| e.to_string())?;
    if cfg.sample_format() != cpal::SampleFormat::F32 {
        return Err(format!("output format {:?} not handled (f32 only)", cfg.sample_format()));
    }
    let channels = cfg.channels() as usize;
    let rate = cfg.sample_rate().0 as f64;
    let step = 44_100.0 / rate; // source frames per output frame
    let (mut pos, mut cur, mut next) = (0.0f64, (0.0f32, 0.0f32), (0.0f32, 0.0f32));
    let stream = dev
        .build_output_stream(
            &cfg.config(),
            move |out: &mut [f32], _| {
                let mut q = ring.q.lock().unwrap();
                let mut starved = false;
                for frame in out.chunks_mut(channels) {
                    pos += step;
                    while pos >= 1.0 {
                        pos -= 1.0;
                        cur = next;
                        next = match (q.pop_front(), q.pop_front()) {
                            (Some(l), Some(r)) => (l as f32 / 32768.0, r as f32 / 32768.0),
                            _ => {
                                starved = true;
                                (0.0, 0.0)
                            }
                        };
                    }
                    let f = pos as f32;
                    let (l, r) = (cur.0 + (next.0 - cur.0) * f, cur.1 + (next.1 - cur.1) * f);
                    let (l, r) = if EMU_MUTE.load(Ordering::Relaxed) { (0.0, 0.0) } else { (l, r) };
                    for (c, s) in frame.iter_mut().enumerate() {
                        *s = if c % 2 == 0 { l } else { r };
                    }
                }
                if starved && ring.started.load(Ordering::Relaxed) {
                    ring.underruns.fetch_add(1, Ordering::Relaxed);
                }
            },
            |e| eprintln!("audio: {e}"),
            None,
        )
        .map_err(|e| e.to_string())?;
    stream.play().map_err(|e| e.to_string())?;
    Ok(stream)
}

/// Headless panel picture: C4-E4-G4 held from 0.8 s, PLAY pressed at 1.2 s,
/// the panel drawn at `ms` into work/panel.ppm.
/// FM1_BENCH_KEYS=ms:id[,ms:id^,ms:eN:clicks...]: queue key presses (`^`: release) and
/// encoder turns, `ms:mHEX` MIDI bytes into the MIDI IN jack. False when the variable is unset.
/// Guru-600: a request of the Backup menu: the file to write, or to read
enum Bk {
    Export(String),
    Import(String),
    /// (Guru-600 1.6.0) the linked FM-1's memory, read from it (link.rs capture): this emulator becomes that FM-1
    Objs(Vec<(u32, Vec<u8>)>),
    /// (Marc, 5/12) the same, once this emulator's own memory, as it plays now, is saved to that file
    SaveThen(String, Vec<(u32, Vec<u8>)>),
    /// (1.8) a frame for this emulator's own firmware, through its USB-MIDI (the linked FM-1's place, frame 49 6)
    Sysex(Vec<u8>),
}

/// (Marc, 5/12) an FM-1 linked while the emulator runs: "Attention", its memory is about to replace the emulator's;
/// a backup of it first? The file chosen (Some), or none (replace without one). Asked again if the file dialog is
/// cancelled. In the user's language (screen.rs lang)
fn ask_replace() -> Option<String> {
    let (title, text, save, replace, yes_no) = match screen::lang().as_str() {
        "fr" => ("Attention", "Un FM-1 vient d'être connecté. Le contenu de l'émulateur (sons, morceau, réglages, places) va être remplacé par celui du FM-1.\n\nVoulez-vous d'abord faire une sauvegarde du contenu de l'émulateur ?",
                 "Sauvegarder d'abord…", "Remplacer sans sauvegarder", "Oui : sauvegarder d'abord. Non : remplacer sans sauvegarder."),
        "de" => ("Achtung", "Ein FM-1 wurde gerade verbunden. Der Inhalt des Emulators (Sounds, Song, Einstellungen, Plätze) wird durch den des FM-1 ersetzt.\n\nMöchten Sie den Inhalt des Emulators zuerst sichern?",
                 "Zuerst sichern…", "Ohne Sicherung ersetzen", "Ja: zuerst sichern. Nein: ohne Sicherung ersetzen."),
        "es" => ("Atención", "Se acaba de conectar un FM-1. El contenido del emulador (sonidos, canción, ajustes, posiciones) será reemplazado por el del FM-1.\n\n¿Desea hacer antes una copia de seguridad del contenido del emulador?",
                 "Guardar primero…", "Reemplazar sin guardar", "Sí: guardar primero. No: reemplazar sin guardar."),
        "it" => ("Attenzione", "È stato appena collegato un FM-1. Il contenuto dell'emulatore (suoni, brano, impostazioni, posizioni) sarà sostituito da quello del FM-1.\n\nVolete prima fare un backup del contenuto dell'emulatore?",
                 "Salva prima…", "Sostituisci senza salvare", "Sì: salva prima. No: sostituisci senza salvare."),
        "zh" => ("注意", "刚刚连接了一台 FM-1。模拟器的内容（音色、乐曲、设置、位置）将被 FM-1 的内容替换。\n\n是否先备份模拟器的内容？",
                 "先备份…", "直接替换", "是：先备份。否：直接替换。"),
        "ja" => ("注意", "FM-1 が接続されました。エミュレーターの内容（音色、曲、設定、位置）は FM-1 の内容に置き換えられます。\n\n先にエミュレーターの内容をバックアップしますか？",
                 "先にバックアップ…", "バックアップせずに置き換え", "はい：先にバックアップ。いいえ：バックアップせずに置き換え。"),
        _ => ("Attention", "An FM-1 has just been connected. The emulator's content (sounds, song, settings, places) is about to be replaced by the FM-1's.\n\nDo you want to back up the emulator's content first?",
              "Back Up First…", "Replace Without Backup", "Yes: back up first. No: replace without a backup."),
    };
    loop {
        #[cfg(windows)]
        let first = { let _ = (save, replace); win::ask(title, &format!("{text}\n\n{yes_no}")) };
        #[cfg(not(windows))]
        let first = {
            let _ = yes_no;
            let q = |s: &str| s.replace('\\', "\\\\").replace('"', "\\\"");
            let script = format!("display alert \"{}\" message \"{}\" as critical buttons {{\"{}\", \"{}\"}} default button 2",
                                 q(title), q(text), q(replace), q(save));   // (an AppleScript string keeps its line breaks)
            let out = std::process::Command::new("osascript").arg("-e").arg(&script).output();
            out.map(|o| String::from_utf8_lossy(&o.stdout).contains(save)).unwrap_or(false)
        };
        if !first { return None; }
        if let Some(p) = choose_file(true) { return Some(p); }
    }
}

#[cfg(target_os = "macos")]
extern "C" {
    fn mfb_set_transparent(window: *mut std::ffi::c_void);   // (vendor/minifb MacMiniFB.m: Guru-600, the machine on the desk)
    fn mfb_resize_anchor(window: *mut std::ffi::c_void, width: f64, height: f64, fx: f64, fy: f64);   // (its corner grip)
    fn mfb_set_ignore_mouse(window: *mut std::ffi::c_void, ignore: i32);   // (clicks through its see-through part)
    fn mfb_fit_screen(window: *mut std::ffi::c_void, part: f64);   // (as large as the screen's visible part allows, centred)
    fn mfb_fullscreen(window: *mut std::ffi::c_void, on: i32) -> i32;   // (on a black screen, menu bar and Dock hidden)
}

/// (Guru-600 1.6.0) the emulator silent: the linked FM-1 sounds instead (Audio > Sound from the FM-1)
static EMU_MUTE: AtomicBool = AtomicBool::new(false);
/// the firmware's splash at power-on, in emulated ms (Felucca main.c: 6.5 s, then the controls fade in)
const SPLASH_MS: f64 = 6700.0;

/// Guru-600: the Mac's own file dialog (osascript): where to save the backup (`save`), or which one to open
fn choose_file(save: bool) -> Option<String> {
    if let Ok(p) = std::env::var(if save { "FM1_BK_EXPORT" } else { "FM1_BK_IMPORT" }) {
        return Some(p);                                // (the tests: the file given, no dialog)
    }
    #[cfg(windows)]
    return win::choose_file(save);
    #[cfg(not(windows))]
    {
    let script = if save {
        "POSIX path of (choose file name default name \"Guru-600 backup.json\")"
    } else {
        "POSIX path of (choose file of type {\"public.json\", \"json\"})"
    };
    let out = std::process::Command::new("osascript").arg("-e").arg(script).output().ok()?;
    let p = String::from_utf8_lossy(&out.stdout).trim().to_string();
    (out.status.success() && !p.is_empty()).then(|| if save && !p.ends_with(".json") { format!("{p}.json") } else { p })
    }
}

/// Guru-600: a message the Mac shows (osascript), for a backup that could not be read or written
fn alert(msg: &str) {
    #[cfg(windows)]
    return win::message("Guru-600", msg);
    #[cfg(not(windows))]
    {
        let m = msg.replace('\\', "\\\\").replace('"', "\\\"");
        let _ = std::process::Command::new("osascript").arg("-e").arg(format!("display alert \"Guru-600\" message \"{m}\"")).spawn();
    }
}

/// --flash: the flash chip back to its file; and how many erases / programs it saw
fn save_flash(m: &Machine, path: Option<&String>) {
    let f = &m.soc.flash;
    if f.ops > 0 || path.is_some() {
        let cut = if f.cut() { format!(", power cut at op {}", f.cut_at.unwrap_or(0)) } else { String::new() };
        println!("flash: {} erases / programs{cut}", f.ops);
    }
    if let Some(path) = path {
        // (a new file renamed over the old: a run killed mid-save leaves the last save whole)
        let tmp = format!("{path}.tmp");
        if let Err(e) = std::fs::write(&tmp, &f.mem).and_then(|_| std::fs::rename(&tmp, path)) {
            eprintln!("{path}: {e}");
        }
    }
}

/// A halt, with the binary that halted: a stale one is the first suspect.
fn halted(e: &str) {
    eprintln!("halt: {e}");
    eprintln!("{}", buildinfo::halt_note("fm1-live"));
}

fn script_keys(m: &mut Machine) -> bool {
    let Ok(keys) = std::env::var("FM1_BENCH_KEYS") else { return false };
    fm1_soc::script::queue(&mut m.soc, &keys);
    true
}

fn shot(o: &Opts, ms: u64) {
    load_colour(o);
    let mut m = match Machine::new(o) {
        Ok(m) => m,
        Err(e) => return eprintln!("cannot read {}: {e}", o.bin),
    };
    if std::env::var("FM1_NO_SKIP").is_ok() {
        m.soc.periph.skip_idle = false;
    }
    let scripted = script_keys(&mut m);
    let held: &[u8] = if scripted { &[] } else { &[21u8, 25, 28] };
    let key_at: u64 = std::env::var("FM1_KEY_AT").ok().and_then(|v| v.parse().ok()).unwrap_or(800);
    let key_up: Option<u64> = std::env::var("FM1_KEY_UP").ok().and_then(|v| v.parse().ok());
    for &id in held {
        let at = m.soc.periph.cycle_of_ms(key_at);
        m.soc.periph.script.push_back((at, Action::Key { id, down: true }));
        if let Some(up) = key_up {
            let at = m.soc.periph.cycle_of_ms(up);
            m.soc.periph.script.push_back((at, Action::Key { id, down: false }));
        }
    }
    m.soc.periph.script.make_contiguous().sort_by_key(|(c, _)| *c);
    if std::env::var("FM1_NO_PLAY").is_err() && !scripted {
        let at = m.soc.periph.cycle_of_ms(1200);
        m.soc.periph.script.push_back((at, Action::Key { id: 12, down: true }));
        let at = m.soc.periph.cycle_of_ms(1350);
        m.soc.periph.script.push_back((at, Action::Key { id: 12, down: false }));
    }
    let skip_from: u64 = std::env::var("FM1_SKIP_FROM").ok().and_then(|v| v.parse().ok()).unwrap_or(0);
    let want_skip = m.soc.periph.skip_idle;
    m.soc.periph.skip_idle = want_skip && skip_from == 0;
    // FM1_USB_CC=FROM-TO: a CC23 on channel 1 every 50 ms over the USB cable from FROM to TO ms (the boot freeze, 17/11)
    let usb_cc: Option<(u64, u64)> = std::env::var("FM1_USB_CC").ok().and_then(|v| {
        let (a, b) = v.split_once('-')?;
        Some((a.parse().ok()?, b.parse().ok()?))
    });
    let mut usb_cc_next = usb_cc.map_or(u64::MAX, |(a, _)| a);
    // FM1_USB_SYX=MS:F07D473632 03F7: those bytes over the USB cable at MS (the tests: the link's frames)
    let mut usb_syx: Option<(u64, Vec<u8>)> = std::env::var("FM1_USB_SYX").ok().and_then(|v| {
        let (t, h) = v.split_once(':')?;
        let h: String = h.chars().filter(|c| c.is_ascii_hexdigit()).collect();
        Some((t.parse().ok()?, (0..h.len() / 2).filter_map(|i| u8::from_str_radix(&h[i * 2..i * 2 + 2], 16).ok()).collect()))
    });
    while m.soc.periph.ms() + 40 < ms {
        if usb_syx.as_ref().map(|u| m.soc.periph.ms() >= u.0).unwrap_or(false) {
            let (_, b) = usb_syx.take().unwrap();
            m.soc.usb.out_q.extend(fm1_soc::usb::packets(&b));
            println!("usb syx at {} ms", m.soc.periph.ms());
        }
        if let Some((_, to)) = usb_cc {
            let now = m.soc.periph.ms();
            if now >= usb_cc_next && now <= to {
                m.soc.usb.out_q.extend(fm1_soc::usb::packets(&[0xb0, 23, (now / 50 % 128) as u8]));
                usb_cc_next += 50;
            }
        }
        if want_skip && m.soc.periph.ms() >= skip_from {
            m.soc.periph.skip_idle = true;
        }
        if let Err(e) = m.run(100_000) {
            return halted(&e);
        }
        if m.reboot_if_asked() {
            println!("restart at {} ms (the firmware's chip reset)", ms);
            m.soc.periph.skip_idle = want_skip;
            if let Ok(k) = std::env::var("FM1_BENCH_KEYS_AFTER_RESET") {
                fm1_soc::script::queue(&mut m.soc, &k);
            }
        }
    }
    println!("irq levels at the end: {:?}, ie {}, skipped {} cycles", m.cpu.irq_levels, m.cpu.ie, m.soc.periph.skipped);
    if usb_cc.is_some() {
        println!("usb: ready {}, {} bytes still queued, pc {:#010x}", m.soc.usb.ready(), m.soc.usb.out_q.len(), m.cpu.pc);
    }
    let _ = m.soc.periph.led_take();
    let (mut in_isr, mut total) = (0u64, 0u64);
    while m.soc.periph.ms() < ms {
        if let Err(e) = m.run(1) {
            return halted(&e);
        }
        total += 1;
        if !m.cpu.irq_levels.is_empty() {
            in_isr += 1;
        }
    }
    println!(
        "last 40 ms: {:.0}% of instructions in ISRs = {:.1} M ISR instructions per second (clock {} MHz)",
        100.0 * in_isr as f64 / total.max(1) as f64,
        in_isr as f64 / 0.04 / 1e6,
        m.soc.periph.hz / 1_000_000
    );
    let leds = m.soc.periph.led_take();
    if let Some(log) = &m.skip_log {
        let mut v: Vec<_> = log.iter().collect();
        v.sort_by(|a, b| b.1.cmp(a.1));
        for (pc, n) in v.iter().take(12) {
            println!("skip at {:#010x} x{n}", pc);
        }
    }
    let mut down = [false; 41];
    if key_up.is_none() {
        for &id in held {
            down[id as usize] = true;
        }
    }
    if let Some(a) = std::env::var("FM1_DUMP").ok().and_then(|v| u32::from_str_radix(v.trim_start_matches("0x"), 16).ok()) {
        let w: Vec<String> = (0..4).map(|i| format!("{:08x}", m.soc.read32(a + 4 * i))).collect();
        println!("dump {a:#x}: {}", w.join(" "));
    }
    dump_ram(&mut m);
    let fr: Vec<String> = (0..41).filter(|&i| leds[i] > 0.0).map(|i| format!("{i}:{:.3}", leds[i])).collect();
    println!("LED on-fractions: {}", fr.join(" "));
    if m.soc.board == fm1_soc::Board::Smk37 {
        let p = &m.soc.periph.smk;
        let pads: Vec<String> = p.pads.iter().map(|c| format!("{c:06x}")).collect();
        println!("SMK-37 pads ({} frames): {}", p.pad_frames, pads.join(" "));
    }
    let lit: Vec<usize> = (0..41).filter(|&i| leds[i] > 0.01).collect();
    match write_panel(&mut m, &down, &leds, "work/panel.ppm") {
        Ok(()) => {
            let a = &m.soc.periph.audio;
            let tail = &a[a.len().saturating_sub(44_100)..];
            let peak = tail.iter().map(|s| s.unsigned_abs()).max().unwrap_or(0);
            println!("work/panel.ppm at {} ms; LEDs lit: {lit:?}; audio peak over the last 0.5 s: {peak}", m.soc.periph.ms())
        }
        Err(e) => eprintln!("work/panel.ppm: {e}"),
    }
    if std::env::var("FM1_BENCH_KEEP").is_ok() {       // (the test of keep_now: the end as the application quits)
        m.keep_now();
    }
    save_flash(&m, o.flash.as_ref());
}

/// FM1_DUMPRAM=FILE: the RAM as the run left it.
fn dump_ram(m: &mut Machine) {
    if let Ok(path) = std::env::var("FM1_DUMPRAM") {
        let bytes: Vec<u8> = (0..RAM_SIZE as u32 / 4).flat_map(|i| m.soc.read32(RAM_BASE + 4 * i).to_le_bytes()).collect();
        let _ = std::fs::write(&path, bytes);
    }
}

/// The panel as the machine shows it now, keys `down` held and `leds` lit, as a PPM file.
fn write_panel(m: &mut Machine, down: &[bool; 41], leds: &[f32; 41], path: &str) -> std::io::Result<()> {
    let st = panel::State {
        lcd: &m.soc.lcd.fb,
        enc_clicks: &[0, 0, 0, 3, -2, 0, 5],
        pot: m.soc.periph.adc_value[4],
        down,
        leds,
        turning: &[0, 0, 0, 0, 0, 0, 0, 0],
    };
    let (pw, ph) = if m.soc.board == fm1_soc::Board::Smk37 { (panel_smk::W, panel_smk::H) } else { (W, H) };
    let mut buf = vec![0u32; pw * ph];
    if m.soc.board == fm1_soc::Board::Smk37 {
        let p = &mut m.soc.periph.smk;
        let leds = p.led_take();
        let (pads, force, faders) = (p.pads, std::array::from_fn(|i| p.analog(i as u8)), std::array::from_fn(|i| p.analog(16 + i as u8)));
        let mut sdown = [false; 64];
        sdown[..55].copy_from_slice(&p.down);
        let st = panel_smk::State {
            lcd: &m.soc.lcd.fb,
            enc_clicks: &[0; 8],
            turning: &[0; 8],
            down: &sdown,
            leds: &leds,
            pads: &pads,
            pad_force: &force,
            faders: &faders,
            pitch: p.analog(fm1_soc::smk::ANALOG_PITCH),
            modw: p.analog(fm1_soc::smk::ANALOG_MOD),
        };
        println!("SMK-37 button LEDs: {}", leds.iter().enumerate().filter(|(_, &f)| f > 0.01).map(|(k, f)| format!("{k}:{f:.2}")).collect::<Vec<_>>().join(" "));
        panel_smk::draw(&mut buf, &panel_smk::base(), &st);
    } else {
        panel::draw(&mut buf, &panel::base(), &st);
    }
    let mut ppm = format!("P6\n{pw} {ph}\n255\n").into_bytes();
    for p in &buf {
        ppm.extend_from_slice(&[(p >> 16) as u8, (p >> 8) as u8, *p as u8]);
    }
    std::fs::write(path, ppm)
}

// ---------------------------------------------------------------- input --

fn piano(k: Key) -> Option<u8> {
    // C4 = note key 7 = matrix id 21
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
        Key::Left => 0, Key::Right => 1, Key::Space => 12, Key::R => 13,   // (OCT- OCT+ on the arrows: Guru-600, 10/11)
        Key::Key1 => 2, Key::Key2 => 3, Key::Key3 => 4, Key::Key4 => 5, Key::Key5 => 6,
        Key::Key6 => 7, Key::Key7 => 8, Key::Key8 => 9, Key::Key9 => 10, Key::Key0 => 11,
        _ => return None,
    })
}

/// Connect the MIDI inputs `--midi` asks for: their bytes go to the MIDI IN jack. The
/// connections live as long as the returned value.
fn midi_inputs(o: &Opts, tx: &mpsc::Sender<Action>) -> Vec<midir::MidiInputConnection<()>> {
    let mut conns = Vec::new();
    if o.midi == "none" {
        return conns;
    }
    let probe = match midir::MidiInput::new("fm1-live") {
        Ok(m) => m,
        Err(e) => {
            eprintln!("MIDI in: {e}");
            return conns;
        }
    };
    for port in probe.ports() {
        let Ok(name) = probe.port_name(&port) else { continue };
        if o.midi != "all" && !name.to_lowercase().contains(&o.midi.to_lowercase()) {
            continue;
        }
        if link::is_fm1(&name) {                         // (Guru-600 1.6.0: the FM-1 is linked, link.rs: its keys come
            continue;                                    // as its panel's, not again as MIDI notes)
        }
        let Ok(mut input) = midir::MidiInput::new("fm1-live") else { continue };
        input.ignore(midir::Ignore::None);
        let (tx, ch) = (tx.clone(), o.midi_ch);
        let pname = name.clone();
        let got = input.connect(&port, "fm1-live in", move |_, msg, _| {
            if *link::NET_PORT.lock().unwrap() == pname { return; }   // (1.8: the FM-1 linked over Wi-Fi: not twice)
            for (i, &b) in msg.iter().enumerate() {
                let b = if i == 0 && ch != 0 && (0x80..0xf0).contains(&b) { (b & 0xf0) | (ch - 1) } else { b };
                let _ = tx.send(Action::Midi { b });
            }
        }, ());
        match got {
            Ok(c) => {
                eprintln!("MIDI in: {name}");
                conns.push(c);
            }
            Err(e) => eprintln!("MIDI in: {name}: {e}"),
        }
    }
    if conns.is_empty() {
        eprintln!("MIDI in: no inputs{}", if o.midi == "all" { String::new() } else { format!(" matching {:?}", o.midi) });
    }
    conns
}

/// Guru-600: the port a MIDI program sends to (a CoreMIDI destination named "Guru-600"): each message as USB-MIDI
/// packets for the emulated cable. Lives as long as the returned value.
#[cfg(not(windows))]
fn usb_port_in(tx: mpsc::Sender<Vec<u8>>) -> Option<midir::MidiInputConnection<()>> {
    use midir::os::unix::VirtualInput;
    let mut input = midir::MidiInput::new("Guru-600").ok()?;
    input.ignore(midir::Ignore::None);
    match input.create_virtual("Guru-600", move |_, msg, _| { let _ = tx.send(fm1_soc::usb::packets(msg)); }, ()) {
        Ok(c) => Some(c),
        Err(e) => {
            eprintln!("USB MIDI in: {e}");
            None
        }
    }
}

/// Guru-600: the port a MIDI program listens to (a CoreMIDI source named "Guru-600"): what the firmware sends over USB.
#[cfg(not(windows))]
fn usb_port_out() -> Option<midir::MidiOutputConnection> {
    use midir::os::unix::VirtualOutput;
    match midir::MidiOutput::new("Guru-600").ok()?.create_virtual("Guru-600") {
        Ok(c) => Some(c),
        Err(e) => {
            eprintln!("USB MIDI out: {e}");
            None
        }
    }
}

/// (Windows has no virtual MIDI ports: no "Guru-600" port there; the MIDI inputs still play the synth)
#[cfg(windows)]
fn usb_port_in(_tx: mpsc::Sender<Vec<u8>>) -> Option<midir::MidiInputConnection<()>> { None }
#[cfg(windows)]
fn usb_port_out() -> Option<midir::MidiOutputConnection> { None }

/// Pixels of vertical mouse drag per encoder click.
const DRAG_PER_CLICK: f32 = 12.0;

/// The window's title, before its status: `FM-1 · NAME`, or just `Guru-600` for the Guru-600 (its own name)
fn title_head(name: &str) -> String {
    if name.eq_ignore_ascii_case("guru-600") { "Guru-600".into() } else { format!("FM-1 · {name}") }
}

const USAGE: &str = "usage: fm1-live --fwsc FIRMWARE.fwsc   (a firmware package: a community firmware, or M-VAVE's own)
       fm1-live --fw ID | --fw list    (the page's list, in a checkout: node tools/fetch_firmwares.mjs)
       fm1-live --bin XIP.bin [--entry 0x02000120]
options: [--mhz 240] [--syx BANK.syx] [--midi all|none|NAME] [--midi-ch N] [--flash FILE]
         [--flaky-core1 RATE [--seed N]] [--version] [--help]
headless: --bench MS   run MS emulated ms as fast as it goes, report the speed
          --shot MS    run MS ms, then write the panel to work/panel.ppm
env: FM1_BENCH_KEYS='T[-T2]:PLAY,T:n7,T:enc0:+3,T:pot:512,T:ms:mHEX'  scripted input (--bench, --shot;
                         times in ms, mHEX: MIDI bytes into the DIN jack)
     FM1_BENCH_WAV=FILE    --bench: the audio (44.1 kHz stereo s16le, no header)
     FM1_BENCH_PANEL=FILE  --bench: the panel at the end (PPM)
     FM1_DUMPRAM=FILE      --bench, --shot: the 1 MiB of RAM at the end
     FM1_BENCH_JSON=FILE   --bench: the speed as JSON
     FM1_BENCH_NOKEYS, FM1_WARMUP_MS=N (1000), FM1_BENCH_THREAD, FM1_BENCH_TRACE, FM1_BENCH_PCS,
     FM1_BENCH_ROUTES      --bench: no default keys, the steady-speed start, a thread, checkpoints, profiles
     FM1_KEY_AT, FM1_KEY_UP, FM1_NO_PLAY, FM1_NO_SKIP, FM1_SKIP_FROM, FM1_DUMP=ADDR  --shot
     FM1_NO_JIT            the interpreter (byte-identical, slower); FM1_NO_BLOCKS: a step at a time
     FM1_NO_LOOPSKIP       run polling loops round by round instead of skipping them (byte-identical, slower)
     FM1_FLASH_CUT=N       cut the power half way through the Nth flash erase / program (--flash keeps what is left)";

fn main() {
    if std::env::args().any(|a| a == "--version" || a == "-V") {
        println!("{}", buildinfo::version("fm1-live"));
        if let Some(w) = buildinfo::stale() {
            println!("warning: {w}");
        }
        return;
    }
    if std::env::args().any(|a| a == "--help" || a == "-h") {
        println!("{USAGE}");
        return;
    }
    // (5/12/2026, 1.6.0) the FM-1's screen, the application's second mode: asked, or the last one used (a double-click)
    // (Guru-600 1.6.0) the FM-1's screen: the application's second view, in the same window (the camera on it): asked,
    // or the last one used (a double-click)
    // (Marc, 5/12: the opening each time, no mode kept from the last time; --screen: straight to it, for tests)
    let start_screen = std::env::args().any(|a| a == "--screen");
    #[cfg(windows)]
    win::fine_timer();                                   // (Guru-600: 1 ms waits, not ~16 ms: win.rs)
    let Some(o) = parse() else {
        eprintln!("{USAGE}");
        std::process::exit(2);
    };
    if o.seed.is_some() && o.flaky_core1.is_none() {
        eprintln!("error: --seed needs --flaky-core1 (it seeds its misreads)");
        std::process::exit(2);
    }
    if let Some(ms) = o.shot {
        return shot(&o, ms);
    }
    if let Some(ms) = o.bench {
        if std::env::var("FM1_BENCH_THREAD").is_ok() {
            let o2 = Opts { bin: o.bin.clone(), ..o };
            return std::thread::spawn(move || { high_priority(); bench(&o2, ms) }).join().unwrap();
        }
        return bench(&o, ms);
    }
    let mut m = match Machine::new(&o) {
        Ok(m) => m,
        Err(e) => {
            eprintln!("cannot read {}: {e}", o.bin);
            if std::env::args().len() == 1 {
                eprintln!("(no firmware given)\n{USAGE}");
            }
            std::process::exit(1);
        }
    };
    let mut pot = m.soc.periph.adc_value[4];

    let ring = Arc::new(AudioRing { q: Mutex::new(VecDeque::new()), started: AtomicBool::new(false), underruns: AtomicU64::new(0) });
    let _stream = match start_audio(ring.clone()) {
        Ok(s) => Some(s),
        Err(e) => {
            eprintln!("audio off: {e}");
            None
        }
    };
    let lcd = Arc::new(Mutex::new(vec![0u16; 240 * 240]));
    let leds = Arc::new(Mutex::new([0f32; 41]));
    let pads = Arc::new(Mutex::new([0u32; 16]));
    let board = m.soc.board;
    let status = Arc::new(Mutex::new(String::from("booting")));
    let quit = Arc::new(AtomicBool::new(false));
    // (Marc, 5/12: the machine off during the opening, then switched on as a mode is chosen: the Guru-600's own
    // start, its splash, as on the FM-1)
    let opening = o.help.is_some() && !start_screen;
    let power = Arc::new(AtomicBool::new(!opening));       // Guru-600 (24/11/2026, Marc): Power > On / Off, the FM-1's switch
    let (tx, rx) = mpsc::channel::<Action>();
    let _midi = midi_inputs(&o, &tx);
    // Guru-600: a MIDI port "Guru-600", the emulated FM-1's USB cable: what a MIDI program sends to it reaches the
    // firmware over its USB-MIDI (fm1-soc usb.rs), what the firmware sends goes back out of it (the editor's link)
    let (utx, urx) = mpsc::channel::<Vec<u8>>();
    let _usb_in = usb_port_in(utx);
    let (btx, brx) = mpsc::channel::<Bk>();             // Guru-600: the backup menu's requests, for the machine's thread

    let audio_ok = _stream.is_some();
    let emu = {
        let (ring, lcd, leds, pads, status, quit) = (ring.clone(), lcd.clone(), leds.clone(), pads.clone(), status.clone(), quit.clone());
        let power = power.clone();
        let flash = o.flash.clone();
        std::thread::spawn(move || {
            high_priority();
            let mut usb_out = usb_port_out();
            let mut usb_sx = Vec::new();
            let start = Instant::now();
            let mut offset_ms = 0.0f64; // wall-clock time given up after falling behind
            let mut last_lcd = Instant::now();
            let (mut led_hist, mut led_at) = ([[0f32; 41]; 5], 0usize);
            let mut last_stat = Instant::now();
            let (mut stat_emu, mut stat_wall) = (0u64, Instant::now());
            let (mut last_save, mut saved_ops) = (Instant::now(), 0u64);
            let mut was_on = power.load(Ordering::Relaxed);   // (off from the start: nothing to save, a power-on to come)
            // (Marc, 5/12: the splash but once, as the application starts) a memory put in (the linked FM-1's, a backup)
            // restarts the machine: its start run at once, silent, the screen kept as it was, up to where it was (the
            // splash going on, if it was) or to its end; ff_to: there, in emulated ms
            let mut ff_to: Option<f64> = None;
            // (Marc, 5/12) the emulator's memory to save before the FM-1's replaces it: the firmware told to keep what
            // it plays (F0 7D 47 36 50 3 F7, screen_mirror.c lnk_restart, as the FM-1 as it links), its restart
            // awaited, then the file written, then the FM-1's memory put in
            let mut pending_save: Option<(String, Vec<(u32, Vec<u8>)>, Instant)> = None;
            let emu_now = |m: &Machine| m.soc.periph.cycles as f64 * 1000.0 / m.soc.periph.hz as f64;
            'emu: while !quit.load(Ordering::Relaxed) {
                // Guru-600: Power Off: the memory saved, the screen, the LEDs and the sound out, nothing run; On: the
                // FM-1 started again on its memory, as a real power-on
                if !power.load(Ordering::Relaxed) {
                    if was_on {
                        was_on = false;
                        m.keep_now();
                        save_flash(&m, flash.as_ref());
                        saved_ops = m.soc.flash.ops as u64;
                        lcd.lock().unwrap().fill(0);
                        *leds.lock().unwrap() = [0f32; 41];
                        ring.q.lock().unwrap().clear();
                        ring.started.store(false, Ordering::Relaxed);   // (no sound while off: no underrun counted)
                        *status.lock().unwrap() = String::from("off");
                    }
                    while rx.try_recv().is_ok() {}          // (keys and knobs do nothing while it is off)
                    std::thread::sleep(Duration::from_millis(10));
                    continue;
                }
                if !was_on {
                    was_on = true;
                    let f = m.soc.flash.mem.to_vec();
                    if let Err(e) = m.restart_with(&f) {
                        eprintln!("power on: {e}");
                    }
                    offset_ms = start.elapsed().as_secs_f64() * 1000.0;   // (the emulated clock from 0 again)
                    saved_ops = m.soc.flash.ops as u64;
                    stat_emu = 0;                                // (the title's speed from the new clock)
                    stat_wall = Instant::now();
                }
                // Guru-600: the flash back to its file every 5 s it changed, not only at the end
                // (a run killed or crashed keeps what was saved on the device)
                if flash.is_some() && last_save.elapsed().as_secs() >= 5 && m.soc.flash.ops as u64 != saved_ops {
                    saved_ops = m.soc.flash.ops as u64;
                    save_flash(&m, flash.as_ref());
                    last_save = Instant::now();
                }
                while let Ok(a) = rx.try_recv() {
                    m.soc.periph.apply(&a);
                }
                while let Ok(p) = urx.try_recv() {             // Guru-600: the USB cable, from the computer
                    if m.soc.usb.out_q.len() < 1 << 16 {
                        m.soc.usb.out_q.extend(p);
                    }
                }
                if !m.soc.usb.in_q.is_empty() {                 // and to it
                    let pk = std::mem::take(&mut m.soc.usb.in_q);
                    for msg in fm1_soc::usb::messages(&pk, &mut usb_sx) {
                        if let Some(c) = usb_out.as_mut() {
                            let _ = c.send(&msg);
                        }
                    }
                }
                while let Ok(b) = brx.try_recv() {          // Guru-600: Backup > Export / Import
                    match b {
                        Bk::Export(path) => {
                            if let Err(e) = std::fs::write(&path, backup::export(&m.soc.flash.mem)) {
                                alert(&format!("{path}: {e}"));
                            }
                        }
                        Bk::Sysex(f) => m.soc.usb.out_q.extend(fm1_soc::usb::packets(&f)),
                        Bk::SaveThen(path, objs) => {
                            m.soc.usb.out_q.extend(fm1_soc::usb::packets(&[0xF0, 0x7D, 0x47, 0x36, 50, 3, 0xF7]));
                            pending_save = Some((path, objs, Instant::now()));
                        }
                        Bk::Objs(objs) => {
                            let prev = emu_now(&m);
                            let mut f = m.soc.flash.mem.to_vec();
                            match backup::import(&mut f, &objs).and_then(|_| m.restart_with(&f)) {
                                Ok(()) => {
                                    ff_to = Some(prev.min(SPLASH_MS));
                                    offset_ms = start.elapsed().as_secs_f64() * 1000.0;
                                    save_flash(&m, flash.as_ref());
                                    saved_ops = m.soc.flash.ops as u64;
                                }
                                Err(e) => eprintln!("FM-1 memory: {e}"),
                            }
                        }
                        Bk::Import(path) => {
                            let prev = emu_now(&m);
                            let r = std::fs::read_to_string(&path).map_err(|e| e.to_string()).and_then(|t| backup::read(&t)).and_then(|objs| {
                                let mut f = m.soc.flash.mem.to_vec();
                                backup::import(&mut f, &objs)?;
                                m.restart_with(&f)
                            });
                            match r {
                                Ok(()) => {
                                    ff_to = Some(prev.min(SPLASH_MS));
                                    offset_ms = start.elapsed().as_secs_f64() * 1000.0;
                                    save_flash(&m, flash.as_ref());
                                    saved_ops = m.soc.flash.ops as u64;
                                }
                                Err(e) => alert(&e),
                            }
                        }
                    }
                }
                if pending_save.as_ref().map(|p| m.soc.p33.reset_req || p.2.elapsed() > Duration::from_secs(5)).unwrap_or(false) {
                    let (path, objs, _) = pending_save.take().unwrap();
                    if let Err(e) = std::fs::write(&path, backup::export(&m.soc.flash.mem)) {
                        alert(&format!("{path}: {e}"));
                    }
                    let mut f = m.soc.flash.mem.to_vec();
                    match backup::import(&mut f, &objs).and_then(|_| m.restart_with(&f)) {
                        Ok(()) => {
                            ff_to = Some(SPLASH_MS);
                            save_flash(&m, flash.as_ref());
                            saved_ops = m.soc.flash.ops as u64;
                        }
                        Err(e) => eprintln!("FM-1 memory: {e}"),
                    }
                }
                if let Some(to) = ff_to {
                    let t0 = Instant::now();
                    while emu_now(&m) < to && t0.elapsed() < Duration::from_millis(30) {
                        if let Err(e) = m.run(200_000) {
                            *status.lock().unwrap() = format!("halted: {e}");
                            halted(&e);
                            break 'emu;
                        }
                        m.soc.periph.audio.clear();
                        m.reboot_if_asked();
                    }
                    if emu_now(&m) >= to {
                        ff_to = None;
                        offset_ms = start.elapsed().as_secs_f64() * 1000.0 - emu_now(&m);   // (on time again from here)
                    }
                    continue;
                }
                let real = start.elapsed().as_secs_f64() * 1000.0 - offset_ms;
                let emu_ms = m.soc.periph.cycles as f64 * 1000.0 / m.soc.periph.hz as f64;
                if real - emu_ms > 250.0 {
                    offset_ms += real - emu_ms - lead_ms(); // too far behind: resync, do not race
                }
                let buffered = ring.q.lock().unwrap().len() as f64 / 88.2;
                let behind = if audio_ok && m.soc.periph.audio_halves > 0 {
                    buffered < target_ms()
                } else {
                    emu_ms < real + lead_ms()
                };
                if behind {
                    if let Err(e) = m.run(20_000) {
                        *status.lock().unwrap() = format!("halted: {e}");
                        halted(&e);
                        break;
                    }
                    if pending_save.is_none() && m.reboot_if_asked() {   // (a save awaited: that restart is its sign)
                        offset_ms = start.elapsed().as_secs_f64() * 1000.0;   // (the emulated clock from 0 again)
                    }
                } else {
                    std::thread::sleep(Duration::from_millis(1));
                }
                if !m.soc.periph.audio.is_empty() {
                    let mut q = ring.q.lock().unwrap();
                    q.extend(m.soc.periph.audio.drain(..));
                    ring.started.store(true, Ordering::Relaxed);
                    let cap = 44_100 * 2 / 4; // 250 ms
                    if q.len() > cap {
                        let extra = q.len() - cap;
                        q.drain(..extra);
                    }
                }
                if last_lcd.elapsed() >= Duration::from_millis(16) {
                    lcd.lock().unwrap().copy_from_slice(&m.soc.lcd.fb);
                    if m.soc.board == fm1_soc::Board::Smk37 {
                        let mut l = [0f32; 41];
                        l[..fm1_soc::smk::NLED].copy_from_slice(&m.soc.periph.smk.led_take());
                        *leds.lock().unwrap() = l;
                        *pads.lock().unwrap() = m.soc.periph.smk.pads;
                    } else {
                        // (Marc, 5/12: the dimmed keys flickered) their light averaged over the last 5 takes (~80 ms):
                        // the firmware's dimming beat against the 16 ms of a take
                        let now = m.soc.periph.led_take();
                        led_hist[led_at % 5] = now;
                        led_at += 1;
                        let k = led_at.min(5);
                        let mut avg = [0f32; 41];
                        for h in led_hist.iter().take(k) { for i in 0..41 { avg[i] += h[i] / k as f32; } }
                        *leds.lock().unwrap() = avg;
                    }
                    last_lcd = Instant::now();
                }
                if last_stat.elapsed() >= Duration::from_millis(500) {
                    let e = m.soc.periph.ms();
                    let speed = (e - stat_emu) as f64 / stat_wall.elapsed().as_secs_f64() / 1000.0;
                    let buffered = ring.q.lock().unwrap().len() as f64 / 88.2;
                    *status.lock().unwrap() = format!(
                        "{:.2}x real time | {} MHz | audio {:.0} ms buffered, {} underruns",
                        speed, m.soc.periph.hz / 1_000_000, buffered, ring.underruns.load(Ordering::Relaxed)
                    );
                    if e / 2000 != stat_emu / 2000 {
                        eprintln!("[{:5.1} s] {}", e as f64 / 1000.0, status.lock().unwrap());
                    }
                    stat_emu = e;
                    stat_wall = Instant::now();
                    last_stat = Instant::now();
                }
            }
            if power.load(Ordering::Relaxed) && pending_save.is_none() {
                m.keep_now();
            }
            save_flash(&m, flash.as_ref());
        })
    };

    if board == fm1_soc::Board::Smk37 {
        window_smk(&o, &tx, &lcd, &leds, &pads, &status);
        quit.store(true, Ordering::Relaxed);
        let _ = emu.join();
        return;
    }
    // (Guru-600, 17/11: the window can be resized with the mouse; the panel follows at its own proportions,
    // the rest of the window in the colour around the body)
    // (Guru-600 1.6.0, 5/12/2026, Marc) the application's machine « posée directement sur le bureau, avec une ombre portée »:
    // no window around it (Mac: see-through, panel.rs desk_masks), dragged by its body
    let desk = cfg!(target_os = "macos") && o.help.is_some();
    let resizable = if desk {
        WindowOptions { borderless: true, title: false, resize: false, scale_mode: ScaleMode::AspectRatioStretch, ..WindowOptions::default() }
    } else {
        WindowOptions { resize: true, scale_mode: ScaleMode::AspectRatioStretch, ..WindowOptions::default() }
    };
    let mut win = match Window::new(&format!("{} (emulated)", title_head(&o.name)), W / PANEL_SCALE, H / PANEL_SCALE, resizable) {
        Ok(w) => w,
        Err(e) => {
            eprintln!("window: {e}");
            quit.store(true, Ordering::Relaxed);
            let _ = emu.join();
            return;
        }
    };
    win.set_target_fps(60);
    #[cfg(target_os = "macos")]
    if desk {
        unsafe { mfb_set_transparent(win.get_window_handle()) };
        unsafe { mfb_fit_screen(win.get_window_handle(), 0.8) };   // (Marc, 5/12: each start large, 0.8 of what the screen allows)
    }
    // (Windows, Marc, 5/12: each start large, 0.8 of the screen, centred) after the first frame: minifb ties the window
    // to its size there (WM_SIZE before it was lost, the picture drawn at the old size, cut)
    #[cfg(windows)]
    let mut fit_pending = o.help.is_some();
    let mut fullscreen = false;
    let mut esc_was = false;
    let (dcov, dalpha) = if desk { panel::desk_masks() } else { (Vec::new(), Vec::new()) };
    let mut drag: Option<(f32, f32)> = None;
    let mut drag_was = false;
    // the corner grip (Marc, 5/12): bottom right, just outside the body: the machine larger or smaller, its proportions
    // kept, its top left corner where it is; (Marc, 5/12, later) not kept: each start at the default size, centred on the
    // screen (minifb's [window center]), so that the machine never starts out of the screen
    let base_size = ((W / PANEL_SCALE) as f64, (H / PANEL_SCALE) as f64);
    let mut resizing: Option<((f32, f32), (f64, f64))> = None;
    let mut tab_out = 0f32;
    let mut intro_was = false;
    let mut through = false;                             // (the clicks going through the window, to what is under it)
    if let Some(v) = latency_file(&o).and_then(|f| std::fs::read_to_string(f).ok()).and_then(|s| s.trim().parse::<u32>().ok()) {
        if [20, 35, 50].contains(&v) {
            TARGET_MS.store(v, Ordering::Relaxed);
        }
    }
    if let Some((title, export, import)) = o.backup.as_ref() {   // Guru-600: the memory as an editor backup, and back
        let mut menu = minifb::Menu::new(title).unwrap();
        menu.add_item(export, 201).build();
        menu.add_item(import, 202).build();
        win.add_menu(&menu);
    }
    {                                                    // Guru-600: Audio > latency (the sound kept ahead)
        let mut menu = minifb::Menu::new("Audio").unwrap();
        let w = screen::sound_words();                   // (Guru-600 1.6.0: with a linked FM-1, which one sounds)
        menu.add_item(w[0], 601).build();
        menu.add_item(w[1], 602).build();
        menu.add_separator();
        menu.add_item("Latency 20 ms (fastest)", 20).build();
        menu.add_item("Latency 35 ms", 35).build();
        menu.add_item("Latency 50 ms (safest)", 50).build();
        win.add_menu(&menu);
    }
    {                                                    // Guru-600 (24/11/2026, Marc): Power > On / Off
        let mut menu = minifb::Menu::new("Power").unwrap();
        menu.add_item("On / Off", 401).build();
        win.add_menu(&menu);
    }
    load_colour(&o);
    {                                                    // Guru-600: Color > M-VAVE's six colours of the FM-1
        let mut menu = minifb::Menu::new("Color").unwrap();
        for (i, c) in panel::COLOURS.iter().enumerate() {
            menu.add_item(c.name, 301 + i).build();
        }
        win.add_menu(&menu);
    }
    let in_app = o.help.is_some();                       // (the application, not a test run: its Mode menu)
    if in_app {                                          // Guru-600 1.6.0: Mode > the FM-1's screen (screen.rs)
        let w = screen::mode_words();
        let mut menu = minifb::Menu::new(w[0]).unwrap();
        menu.add_item(w[1], 701).build();
        menu.add_item(w[2], 702).build();
        #[cfg(target_os = "macos")]
        if desk {                                        // (Marc, 5/12) full screen: Mode > Full Screen, or ctrl cmd F; Esc back
            menu.add_separator();
            menu.add_item(screen::fullscreen_word(), 703).shortcut(Key::F, minifb::MENU_KEY_COMMAND | minifb::MENU_KEY_CTRL).build();
        }
        #[cfg(windows)]
        {                                                // (Windows: Mode > Full Screen, or F11; Esc back)
            menu.add_separator();
            menu.add_item(&format!("{}\tF11", screen::fullscreen_word()), 703).build();
        }
        win.add_menu(&menu);
    }
    // the camera: 0 the whole panel (the emulator), 1 the FM-1's screen alone (Screen), between them a zoom
    // (Guru-600 1.6.0) the opening (intro.rs), on a double-click: the FM-1 drawn in wire, the two buttons
    let mut intro_on: Option<intro::Intro> = if in_app && !std::env::args().any(|a| a == "--screen") { Some(intro::Intro::new()) } else { None };
    let mut view_screen = start_screen && in_app && intro_on.is_none();
    let mut cam_t: f32 = if view_screen { 1.0 } else { 0.0 };
    let mut cam_at = Instant::now();
    let mut mirror: Option<screen::Mirror> = if view_screen || intro_on.is_some() { Some(screen::Mirror::start()) } else { None };
    let mut mfb = vec![0u16; 240 * 240];
    let (mut boot_wait, mut boot_at, mut got_objs): (Option<Instant>, Option<Instant>, bool) = (None, None, false);
    let (mut mode_req, mut dclick_was, mut dclick_at): (Option<bool>, bool, Option<Instant>) = (None, false, None);
    let started = Instant::now();                        // (the LEDs' breathing, linked)
    let mut emu_used = false;
    let mut remote_keys = (0u32, 0u32);                  // (the FM-1's keys as last played here)                            // (the emulator played this time: "Attention" before replacing it)
    let mut ask: Option<(mpsc::Receiver<Option<String>>, Vec<(u32, Vec<u8>)>)> = None;   // (the "Attention" window's answer)
    let mut scene = vec![0u32; W * H];
    screen::dock_icon(view_screen);
    // (Guru-600 1.6.0) the real FM-1, linked: its panel played here, this panel played on it (link.rs)
    let remote = Arc::new(link::Remote::default());
    let (ltx, lrx) = mpsc::channel::<link::ToFm1>();
    let lquit = Arc::new(AtomicBool::new(false));
    let (stx, srx) = mpsc::channel::<Vec<(u32, Vec<u8>)>>();
    let lth = link::start(remote.clone(), lrx, lquit.clone(), stx);
    let sound_file = screen::mode_file().map(|f| f.with_file_name("sound"));
    let mut sound_fm1 = sound_file.as_ref().and_then(|f| std::fs::read_to_string(f).ok()).map(|s| s.trim() != "computer").unwrap_or(true);
    let mut sent_keys = (0u32, 0u32);
    let mut remote_pot = u32::MAX;
    if let Some(title) = o.window_menu.as_ref() {
        win.add_menu(&minifb::Menu::new(title).unwrap());
    }
    if let Some((title, item, _)) = o.help.as_ref() {     // Guru-600: the user guide, the last menu (as on the Mac)
        let mut menu = minifb::Menu::new(title).unwrap();
        menu.add_item(item, 1).build();
        #[cfg(target_os = "macos")]
        if desk { menu.add_item(screen::shortcuts().0, 3).build(); }   // (Marc, 5/12: the shortcuts and gestures)
        #[cfg(windows)]
        menu.add_item(screen::shortcuts_win().0, 3).build();
        #[cfg(windows)]
        menu.add_item(&win::about_title(), 2).build();   // (on the Mac, About is in the application's menu)
        win.add_menu(&menu);
    }
    let mut base = panel::base();
    let around = |win: &mut Window, base: &[u32]| win.set_background_color((base[0] >> 16) as u8, (base[0] >> 8) as u8, base[0] as u8);
    around(&mut win, &base);
    let mut buf = vec![0u32; W * H];
    let mut down = [false; 41];
    let mut enc_clicks = [0i32; 7];
    let mut turning = [0u32; 8];
    let mut scroll_acc = [0f32; 8];
    let mut shown_leds = [0f32; 41];
    let mut lcd_copy = vec![0u16; 240 * 240];   // (Guru-600: the screen copied at once, drawn after: below)
    let mut grab: Option<Ctl> = None;
    let mut was_pressed = false;
    let (mut last_y, mut drag_acc) = (0f32, 0f32);
    let mut last_title = Instant::now();
    eprintln!("mouse: click/drag the keys, click buttons, drag or scroll the knobs (MASTER = volume)");
    eprintln!("keys: A W S E D F T G Y H U J K O L P ; ' = C4..F5, arrows OCT- OCT+, Space PLAY, R REC, 1..0 buttons FX..SEQ, [ ] SELECT, - = PRESETS, , . ALGORITHM; Esc quits");

    // (Esc: in the application, out of full screen only (Marc, 5/12), never quitting it: cmd Q does; a test run, it quits)
    while win.is_open() && !(win.is_key_down(Key::Escape) && !in_app) {
        {
            let esc = win.is_key_down(Key::Escape);
            #[cfg(target_os = "macos")]
            if esc && !esc_was && fullscreen {
                fullscreen = unsafe { mfb_fullscreen(win.get_window_handle(), 0) } != 0;
            }
            #[cfg(windows)]
            {
                let f11 = win.is_key_pressed(Key::F11, KeyRepeat::No);
                if (esc && !esc_was && fullscreen) || (f11 && in_app) {
                    fullscreen = win::fullscreen(win.get_window_handle(), !fullscreen);
                    if fullscreen { win.set_background_color(0, 0, 0); } else { around(&mut win, &base); }
                }
            }
            esc_was = esc;
        }
        match win.is_menu_pressed() {
            Some(1) => {
                if let Some((_, _, file)) = o.help.as_ref() {
                    #[cfg(windows)]
                    win::open(file);
                    #[cfg(not(windows))]
                    let _ = std::process::Command::new("open").arg(file).spawn();
                }
            }
            #[cfg(windows)]
            Some(2) => win::about(),
            #[cfg(target_os = "macos")]
            Some(3) => {
                let (_, t, x) = screen::shortcuts();
                let q = |s: &str| s.replace('\\', "\\\\").replace('"', "\\\"");
                let _ = std::process::Command::new("osascript").arg("-e")
                    .arg(format!("display dialog \"{}\" with title \"{}\" buttons {{\"OK\"}} default button 1", q(x), q(t))).spawn();
            }
            Some(id @ (201 | 202)) => {                  // Guru-600: Backup > Export / Import (the file chosen here)
                if let Some(path) = choose_file(id == 201) {
                    let _ = btx.send(if id == 201 { Bk::Export(path) } else { Bk::Import(path) });
                }
            }
            Some(id @ 301..=309) => {                    // Guru-600: Color > one of the nine (24/11/2026: three more)
                panel::set_colour(id - 301);
                base = panel::base();
                around(&mut win, &base);
                if let Some(f) = colour_file(&o) {
                    let _ = std::fs::write(f, (id - 301).to_string());
                }
            }
            Some(id @ (601 | 602)) => {                  // Guru-600 1.6.0: Audio > the sound from the computer, or the FM-1
                sound_fm1 = id == 602;
                if let Some(f) = sound_file.as_ref() {
                    let _ = std::fs::write(f, if sound_fm1 { "fm1" } else { "computer" });
                }
            }
            Some(id @ (701 | 702)) => mode_req = Some(id == 702),   // Guru-600 1.6.0: Mode > the emulator, or the FM-1's screen
            #[cfg(target_os = "macos")]
            Some(703) => fullscreen = unsafe { mfb_fullscreen(win.get_window_handle(), !fullscreen as i32) } != 0,
            #[cfg(windows)]
            Some(703) => {
                fullscreen = win::fullscreen(win.get_window_handle(), !fullscreen);
                if fullscreen { win.set_background_color(0, 0, 0); } else { around(&mut win, &base); }
            }
            #[cfg(windows)]
            Some(3) => { let (_, t, x) = screen::shortcuts_win(); win::message(t, x); }
            Some(401) => {                               // Guru-600: Power > On / Off
                power.store(!power.load(Ordering::Relaxed), Ordering::Relaxed);
            }
            Some(ms @ (20 | 35 | 50)) => {
                TARGET_MS.store(ms as u32, Ordering::Relaxed);
                if let Some(f) = latency_file(&o) {
                    let _ = std::fs::write(f, ms.to_string());
                }
            }
            _ => {}
        }
        let turn = |i: usize, clicks: i32, enc_clicks: &mut [i32; 7], turning: &mut [u32; 8]| {
            enc_clicks[i] += clicks;
            turning[i] = 10;
            let _ = tx.send(Action::Enc { enc: ENCS[i].1, clicks });
            let _ = ltx.send(link::ToFm1::Enc { enc: ENCS[i].1, clicks });   // (and on the linked FM-1)
        };
        while let Ok(objs) = srx.try_recv() {               // the linked FM-1's memory: this emulator becomes it
            got_objs = true;
            if power.load(Ordering::Relaxed) && boot_wait.is_none() && ask.is_none() && emu_used {
                // (Marc, 5/12) the emulator runs: "Attention" first, in its own thread (the window keeps drawing)
                let (atx, arx) = mpsc::channel();
                std::thread::spawn(move || { let _ = atx.send(ask_replace()); });
                ask = Some((arx, objs));
            } else {
                let _ = btx.send(Bk::Objs(objs));
                remote.imported.store(true, Ordering::Relaxed);
            }
        }
        if let Some(r) = ask.as_ref().and_then(|a| a.0.try_recv().ok()) {
            let (_, objs) = ask.take().unwrap();
            let _ = btx.send(match r { Some(path) => Bk::SaveThen(path, objs), None => Bk::Objs(objs) });
            remote.imported.store(true, Ordering::Relaxed);
        }
        // (Marc, 5/12, later: « la synchronisation en arrière-plan dès la connexion ») the emulator becomes the linked
        // FM-1 as soon as it is found, Screen too: a quick restart of the FM-1 once, then every switch is the zoom alone
        remote.emu_booting.store(boot_wait.is_some() || boot_at.map(|t| t.elapsed() < Duration::from_millis(7200)).unwrap_or(false), Ordering::Relaxed);
        remote.allow.store(true, Ordering::Relaxed);
        // a mode chosen: the machine switched on, its start as on the FM-1 (linked: once the FM-1's memory is here,
        // so that it starts but once, on that memory; 25 s at most)
        if boot_wait.is_none() && boot_at.is_none() && !power.load(Ordering::Relaxed) && intro_on.as_ref().map(|i| i.chosen()).unwrap_or(false) {
            boot_wait = Some(Instant::now());
        }
        if let Some(w) = boot_wait {
            let fm1 = remote.syncing.load(Ordering::Relaxed) || (remote.present.load(Ordering::Relaxed) && remote.allow.load(Ordering::Relaxed));
            if !fm1 || got_objs || w.elapsed() > Duration::from_secs(25) {   // (its restart, then its memory read: some seconds)
                boot_wait = None;
                boot_at = Some(Instant::now());
                power.store(true, Ordering::Relaxed);
            }
        }
        {
            let linked = remote.linked.load(Ordering::Relaxed);
            EMU_MUTE.store(view_screen || intro_on.is_some() || (linked && sound_fm1), Ordering::Relaxed);   // (Screen: the FM-1's own sound)
            remote.mute_fm1.store(!sound_fm1 && !view_screen, Ordering::Relaxed);
        }
        let rlinked = remote.linked.load(Ordering::Relaxed);   // (before: what the FM-1 did waits, played once linked)
        // (1.8, Marc 9/12: over Wi-Fi the menu went out of step) the FM-1's place, once what it did before is played here:
        // this emulator's firmware goes there too (firmware screen_mirror.c lnk_apply)
        if rlinked && remote.keys.lock().unwrap().is_empty() && remote.enc.lock().unwrap().is_empty() {
            if let Some(v) = remote.place.lock().unwrap().take() {
                let mut f = vec![0xF0, 0x7D, 0x47, 0x36, 49, 6];
                f.extend_from_slice(&v);
                f.push(0xF7);
                let _ = btx.send(Bk::Sysex(f));
            }
        }
        for (e, c) in if rlinked { std::mem::take(&mut *remote.enc.lock().unwrap()) } else { Vec::new() } {   // the FM-1's detents, played here only
            if let Some(i) = ENCS.iter().position(|x| x.1 == e) {
                enc_clicks[i] += c;
                turning[i] = 10;
                let _ = tx.send(Action::Enc { enc: e, clicks: c });
            }
        }
        {
            let v = if rlinked { remote.pot.load(Ordering::Relaxed) } else { u32::MAX };   // the FM-1's MASTER pot
            if v != u32::MAX && v != remote_pot {
                remote_pot = v;
                pot = v.min(1023) as u16;
                turning[7] = 10;
                let _ = tx.send(Action::Adc { ch: 4, value: pot });
            }
        }

        // ---- mouse
        let pos = win.get_mouse_pos(MouseMode::Clamp);
        // (Marc, 5/12) a double-click on the screen, the emulator's or Screen's: the other mode
        {
            let down_now = win.get_mouse_down(MouseButton::Left);
            if down_now && !dclick_was && intro_on.is_none() && (cam_t == 0.0 || cam_t >= 1.0) {
                let k = W as f32 / win.get_size().0.max(1) as f32;
                let on = win.get_mouse_pos(MouseMode::Pass).map(|(mx, my)| {
                    let (x, y) = (mx * k, my * k);
                    let (rx, ry, rw, rh) = if cam_t >= 1.0 { let r = screen_layout().0; (r.0, r.1, r.2, r.3) } else { let g = panel::screen_glass(); (g.0, g.1, g.2, g.3) };
                    x >= rx && x < rx + rw && y >= ry && y < ry + rh
                }).unwrap_or(false);
                if on && dclick_at.map(|t| t.elapsed() < Duration::from_millis(450)).unwrap_or(false) {
                    mode_req = Some(!view_screen);
                    dclick_at = None;
                } else {
                    dclick_at = if on { Some(Instant::now()) } else { None };
                }
            }
            dclick_was = down_now;
        }
        if let Some(to) = mode_req.take() {
            if to != view_screen {
                view_screen = to;
                cam_at = Instant::now();                 // (the zoom from now: the menu's time not counted)
                if to && mirror.is_none() { mirror = Some(screen::Mirror::start()); }
                screen::dock_icon(to);
                if let Some(f) = screen::mode_file() { let _ = std::fs::write(f, if to { "screen" } else { "emulator" }); }
            }
        }
        if desk {                                        // (the machine dragged by its body, or by its screen alone)
            let down_now = win.get_mouse_down(MouseButton::Left);
            let mp = win.get_mouse_pos(MouseMode::Pass);
            let (gw, gh) = win.get_size();
            let gk = W as f32 / gw.max(1) as f32;            // (window points to panel pixels)
            // the tab comes out as the pointer comes near the corner (within 90 points), goes back under when it leaves;
            // under the machine's corner, or, the FM-1's screen alone shown, under that screen's
            let tab_rect: panel::Rect = if cam_t >= 1.0 { screen_layout().0 } else { panel::body_rect() };
            if let Some((mx, my)) = mp {
                let (cx, cy) = panel::tab_corner(tab_rect);
                let near = ((mx * gk - cx).powi(2) + (my * gk - cy).powi(2)).sqrt() < 90.0 * PANEL_SCALE as f32 || resizing.is_some();
                let step = 0.05 / 0.22;
                tab_out = if near { (tab_out + step).min(1.0) } else { (tab_out - step).max(0.0) };
            }
            let intro_shows = intro_on.is_some();
            let grip = |mx: f32, my: f32| (cam_t == 0.0 || cam_t >= 1.0) && !intro_shows && !fullscreen && panel::in_tab(mx * gk, my * gk, tab_out, tab_rect);
            if down_now && !drag_was {
                let (ww, wh) = (gw, gh);
                if let Some((mx, my)) = mp.filter(|&(mx, my)| grip(mx, my)) {
                    let (x, y) = win.get_position();
                    resizing = Some(((x as f32 + mx, y as f32 + my), (ww as f64, wh as f64)));
                }
            }
            if !down_now {
                resizing = None;
            }
            #[cfg(target_os = "macos")]
            if let (Some(((ax, ay), (w0, h0))), Some((mx, my))) = (resizing, mp) {
                let (x, y) = win.get_position();
                let (dx, dy) = ((x as f32 + mx - ax) as f64, (y as f32 + my - ay) as f64);
                let k = ((w0 + dx) / w0).max((h0 + dy) / h0);
                let k = (k * w0 / base_size.0).clamp(0.35, 2.0) * base_size.0 / w0;
                let (nw, nh) = ((w0 * k).round(), (h0 * k).round());
                if (nw - win.get_size().0 as f64).abs() >= 1.0 {
                    let (ax, ay) = (tab_rect.0 / W as f32, tab_rect.1 / H as f32);   // (its top left corner kept)
                    unsafe { mfb_resize_anchor(win.get_window_handle(), nw, nh, ax as f64, ay as f64) };
                }
            }
            if down_now && !drag_was && resizing.is_none() {
                let on_ctl = (intro_on.is_some() && mp.map(|(mx, my)| intro::Intro::on_button(mx * W as f32 / gw.max(1) as f32, my * W as f32 / gw.max(1) as f32)).unwrap_or(false))
                    || cam_t == 0.0 && intro_on.is_none() && pos.map(|(mx, my)| {
                    let (ww, wh) = win.get_size();
                    let k = (ww.max(1) as f32 / W as f32).min(wh.max(1) as f32 / H as f32);
                    let (ox, oy) = ((ww as f32 - W as f32 * k) / 2.0, (wh as f32 - H as f32 * k) / 2.0);
                    panel::hit(((mx - ox) / k).clamp(0.0, W as f32 - 1.0), ((my - oy) / k).clamp(0.0, H as f32 - 1.0)).is_some()
                }).unwrap_or(false);
                if !on_ctl && !fullscreen { drag = mp; }   // (full screen: the machine stays in the middle)
            }
            if !down_now { drag = None; }
            drag_was = down_now;
            if let (Some((gx, gy)), Some((mx, my))) = (drag, mp) {
                let (dx, dy) = (mx - gx, my - gy);
                if dx.abs() >= 1.0 || dy.abs() >= 1.0 {
                    let (x, y) = win.get_position();
                    win.set_position(x + dx as isize, y + dy as isize);
                }
            }
        }
        let pressed = win.get_mouse_down(MouseButton::Left) && cam_t == 0.0 && drag.is_none() && intro_on.is_none();   // (the panel only when it is all there)
        if pressed || (cam_t == 0.0 && intro_on.is_none() && !win.get_keys().is_empty()) { emu_used = true; }   // (played: something to keep)
        if let Some((mx, my)) = pos.filter(|_| cam_t == 0.0) {
            // (the window shows the panel at its own proportions, as large as it fits, centred: back to panel
            // coordinates; drags in window points, as the knobs turned before the window could be resized)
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
                    // glissando: the held note follows the pointer across keys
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
                    Some(Ctl::Pot) => {
                        let v = (pot as f32 + (last_y - my) / ps * 4.0).clamp(0.0, 1023.0) as u16;
                        if v != pot {
                            pot = v;
                            turning[7] = 10;
                            let _ = tx.send(Action::Adc { ch: 4, value: pot });
                        }
                    }
                    _ => {}
                }
                last_y = my;
            }
            if let Some((_, dy)) = win.get_scroll_wheel() {
                match panel::hit(mx, my) {
                    Some(Ctl::Enc(i)) => {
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
                    Some(Ctl::Pot) => {
                        pot = (pot as f32 + dy * 24.0).clamp(0.0, 1023.0) as u16;
                        turning[7] = 10;
                        let _ = tx.send(Action::Adc { ch: 4, value: pot });
                    }
                    _ => {}
                }
            }
        }
        if !pressed {
            grab = None;
        }
        was_pressed = pressed;

        // ---- held keys and buttons: computer keyboard + mouse
        let mut want = [false; 41];
        for k in win.get_keys() {
            if let Some(id) = piano(k).or_else(|| button(k)) {
                want[id as usize] = true;
            }
        }
        if let Some(Ctl::Key(id) | Ctl::Btn(id)) = grab {
            want[id as usize] = true;
        }
        {   // (Guru-600 1.6.0) ours to the linked FM-1, then its keys held, here as well
            let (mut b, mut n) = (0u32, 0u32);
            for id in 0..41 {
                if want[id] { if id < 14 { b |= 1 << id } else { n |= 1 << (id - 14) } }
            }
            if (b, n) != sent_keys {
                sent_keys = (b, n);
                let _ = ltx.send(link::ToFm1::Keys { btn: b, notes: n });
            }
            if remote.linked.load(Ordering::Relaxed) {
                if let Some(k) = remote.keys.lock().unwrap().pop_front() { remote_keys = k; }   // (one change a frame)
            }
            let (rb, rn) = remote_keys;
            for id in 0..41 {
                if (id < 14 && (rb >> id) & 1 != 0) || (id >= 14 && (rn >> (id - 14)) & 1 != 0) {
                    want[id] = true;
                }
            }
        }
        for id in 0..41 {
            if want[id] != down[id] {
                down[id] = want[id];
                let _ = tx.send(Action::Key { id: id as u8, down: want[id] });
            }
        }
        for k in win.get_keys_pressed(KeyRepeat::Yes) {
            match k {
                Key::LeftBracket => turn(0, -1, &mut enc_clicks, &mut turning),   // ([ ]: SELECT; - =: PRESETS)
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

        // ---- draw: LEDs fade out over a few frames instead of flickering
        {
            let l = leds.lock().unwrap();
            for i in 0..41 {
                shown_leds[i] = l[i];   // (averaged in the emulation thread: steady, no flicker)
            }
            if remote.linked.load(Ordering::Relaxed) && link::NET_PORT.lock().unwrap().is_empty() {   // (1.8: over Wi-Fi, its own)
                if let Some(m) = mirror.as_ref().and_then(|m| m.leds(started.elapsed().as_secs_f32())) { shown_leds = m; }
            }
        }
        // (Guru-600, 15/11: the FM-1's screen copied in an instant and the lock let go before the panel is drawn: the
        // emulation thread takes the same lock to hand over each frame, and while the whole panel was drawn holding it
        // the emulation waited; on Windows, where the drawing is slower, it ran at 0.37x real time on an i7-8700K)
        lcd_copy.copy_from_slice(&lcd.lock().unwrap());
        // the camera, toward its view (0.9 s, eased); the FM-1's own screen on the panel while it goes there
        {
            // (a frame's time, at most 1/20 s: while a menu is open the Mac holds the loop, and the zoom jumped to its end)
            let dt = cam_at.elapsed().as_secs_f32().min(0.05);
            cam_at = Instant::now();
            let goal = if view_screen { 1.0 } else { 0.0 };
            // (still once there: "else" took 1/20 off a camera at its goal 1, and it went back and forth each frame)
            cam_t = if goal > cam_t { (cam_t + dt / 0.9).min(1.0) } else if goal < cam_t { (cam_t - dt / 0.9).max(0.0) } else { cam_t };
            // (back on the panel: the FM-1 no longer sends its screen; linked, it does: the emulator shows it, below)
            // (1.8, Marc 9/12: « ça lag à mort » on a screen that moves all the time) linked over Wi-Fi, the emulator shows
            // its own screen and LEDs, drawn here: the FM-1's picture travels only while Screen shows (the air is slow)
            let linked = remote.linked.load(Ordering::Relaxed) && link::NET_PORT.lock().unwrap().is_empty();
            if cam_t == 0.0 && !view_screen && intro_on.is_none() && !linked { mirror = None; }
            if linked && mirror.is_none() { mirror = Some(screen::Mirror::start()); }
        }
        let (mlit, mframes) = match mirror.as_ref() { Some(m) => m.picture(&mut mfb), None => (true, 0) };
        // (Marc, 5/12: Screen shows the FM-1's own screen at once, without the emulator's start)
        let scr: &[u16] = &mfb;
        // (Marc, 5/12: « le menu ne correspond plus » ) linked, the emulator's screen and LEDs are the FM-1's own, as
        // received: the two always show the very same thing, whatever was lost on the way
        let rlinked_view = remote.linked.load(Ordering::Relaxed) && link::NET_PORT.lock().unwrap().is_empty();
        let shown: &[u16] = if (cam_t > 0.0 || rlinked_view) && mframes > 0 { scr } else { &lcd_copy };
        if let Some(it) = intro_on.as_mut() {           // the opening, until a mode is chosen
            let mpx = win.get_mouse_pos(MouseMode::Pass).map(|(mx, my)| { let k = W as f32 / win.get_size().0.max(1) as f32; (mx * k, my * k) });
            let down_now = win.get_mouse_down(MouseButton::Left);
            let click = down_now && !intro_was;
            intro_was = down_now;
            let enter = win.is_key_pressed(Key::Enter, KeyRepeat::No);
            let st = panel::State { lcd: shown, enc_clicks: &enc_clicks, pot, down: &down, leds: &shown_leds, turning: &turning };
            let panel_fn = |o: &mut [u32]| { panel::draw(o, &base, &st); if desk { panel::desk(o, &dcov, &dalpha); } };
            let screen_fn = |o: &mut [u32], _: f32| camera(o, &[], 1.0, scr, mlit, mframes, desk);
            match it.frame(&mut buf, mpx, click, enter, desk, &panel_fn, &screen_fn) {
                intro::Step::Running => {}
                intro::Step::Emulator => {
                    intro_on = None;
                    view_screen = false;
                    cam_t = 0.0;
                    screen::dock_icon(false);
                    if let Some(f) = screen::mode_file() { let _ = std::fs::write(f, "emulator"); }
                }
                intro::Step::Screen => {                 // (the machine laid down, now the camera dives onto its screen)
                    intro_on = None;
                    view_screen = true;
                    cam_t = 0.0;
                    cam_at = Instant::now();
                    screen::dock_icon(true);
                    if let Some(f) = screen::mode_file() { let _ = std::fs::write(f, "screen"); }
                }
            }
        } else {
            {
                let st = panel::State { lcd: shown, enc_clicks: &enc_clicks, pot, down: &down, leds: &shown_leds, turning: &turning };
                let target = if cam_t > 0.0 { &mut scene } else { &mut buf };
                panel::draw(target, &base, &st);
                if desk { panel::desk(target, &dcov, &dalpha); }
            }
            if cam_t > 0.0 {
                camera(&mut buf, &scene, cam_t, scr, mlit, mframes, desk);
            }
        }
        // (Marc, 5/12) while the emulator becomes the FM-1: said on its screen
        if cam_t == 0.0 && intro_on.is_none() && remote.syncing.load(Ordering::Relaxed) {
            let (lx, ly, n) = (panel::LCD_X, panel::LCD_Y, panel::LCD_N);
            for y in ly..ly + n {
                for p in &mut buf[y * W + lx..y * W + lx + n] {
                    let c = *p;
                    let d = |sh: u32| (((c >> sh) & 255) * 30 / 100) << sh;
                    *p = (c & 0xFF00_0000) | d(16) | d(8) | d(0);
                }
            }
            let (cx, cy) = ((lx + n / 2) as f32, (ly + n / 2) as f32);
            let s = panel::S as f32;
            panel::text(&mut buf, cx, cy - 22.0 * s, "SYNCING", 3 * panel::S, 0xD65440);
            panel::text(&mut buf, cx, cy + 10.0 * s, "WITH THE FM-1", 2 * panel::S, 0xEEE8D8);
        }
        if desk && (cam_t == 0.0 || cam_t >= 1.0) && intro_on.is_none() && !fullscreen {   // the grip: a tab under the bottom right corner
            let r: panel::Rect = if cam_t >= 1.0 { screen_layout().0 } else { panel::body_rect() };
            panel::tab_under(&mut buf, tab_out, r);
        }
        #[cfg(target_os = "macos")]
        if desk {                                        // over a see-through pixel: the clicks to what is under
            let (ww, _) = win.get_size();
            let k = W as f32 / ww.max(1) as f32;
            let over = win.get_mouse_pos(MouseMode::Pass).map(|(mx, my)| {
                let (x, y) = ((mx * k) as isize, (my * k) as isize);
                x >= 0 && y >= 0 && (x as usize) < W && (y as usize) < H && buf[y as usize * W + x as usize] >> 24 > 24
            }).unwrap_or(false);
            let want = !over && drag.is_none() && resizing.is_none() && !win.get_mouse_down(MouseButton::Left);
            if want != through {
                through = want;
                unsafe { mfb_set_ignore_mouse(win.get_window_handle(), want as i32) };
            }
        }
        if win.update_with_buffer(&buf, W, H).is_err() {
            break;
        }
        #[cfg(windows)]
        if fit_pending {
            fit_pending = false;
            win::fit_window(win.get_window_handle(), 0.8);
        }
        if last_title.elapsed() >= Duration::from_millis(500) {
            let st = if remote.syncing.load(Ordering::Relaxed) { screen::sync_word().to_string() }
                     else if remote.linked.load(Ordering::Relaxed) { format!("{} · {}", screen::linked_word(), status.lock().unwrap()) }
                     else { status.lock().unwrap().clone() };
            let head = if view_screen { "Guru-600 Screen".to_string() } else { title_head(&o.name) };
            win.set_title(&format!("{} — {}", head, st));
            last_title = Instant::now();
        }
    }
    drop(win);                                           // (gone from the screen while the memory is kept: keep_now)
    quit.store(true, Ordering::Relaxed);
    lquit.store(true, Ordering::Relaxed);
    let _ = lth.join();
    let _ = emu.join();
    drop(mirror);
}

/// (Marc, 5/12: « exactement la même forme que sur l'émulateur, mais en version screen ») the FM-1's screen alone: the
/// panel's screen glass, as large as the window's height allows (room left for its shadow), its LCD a whole multiple of
/// 240 pixels (sharp): the zoom (panel pixels to window pixels)
pub fn screen_zoom() -> f32 {
    let (_, _, _, gh, _) = panel::screen_glass();
    let z = (H as f32 - 2.0 * 30.0 * panel::S as f32) / gh;
    let n = ((panel::LCD_N as f32 * z) / 240.0).floor().max(1.0) * 240.0;
    n / panel::LCD_N as f32
}
/// the glass in the window (x, y, w, h, radius) and its LCD (x, y, side), centred
pub fn screen_layout() -> (panel::Rect, (f32, f32, f32)) {
    let z = screen_zoom();
    let (gx, gy, gw, gh, gr) = panel::screen_glass();
    let (w, h) = (gw * z, gh * z);
    let (x, y) = (((W as f32 - w) / 2.0).round(), ((H as f32 - h) / 2.0).round());
    ((x, y, w, h, gr * z), ((x + (panel::LCD_X as f32 - gx) * z).round(), (y + (panel::LCD_Y as f32 - gy) * z).round(), (panel::LCD_N as f32 * z).round()))
}

/// (Guru-600 1.6.0) the camera's window on the panel at e (0..1, eased): its top left corner and its scale (panel pixels
/// per window pixel); a point p of the panel shows at (p - corner) / scale. At 1: the LCD as large as the screen alone
/// (as screen::draw_screen draws it) in the middle of the window
pub fn cam_rect(e: f32) -> (f32, f32, f32, f32) {
    let z = screen_zoom();
    let (gx, gy, gw, gh, _) = panel::screen_glass();
    let (eh, ew) = (H as f32 / z, W as f32 / z);
    let (ecx, ecy) = (gx + gw / 2.0, gy + gh / 2.0);
    let h = H as f32 * (eh / H as f32).powf(e);           // (a zoom: the size by its logarithm, steady to the eye)
    let w = W as f32 * (ew / W as f32).powf(e);
    let k = if (H as f32 - eh).abs() > 1e-3 { (H as f32 - h) / (H as f32 - eh) } else { e };
    let cx = W as f32 / 2.0 + (ecx - W as f32 / 2.0) * k;
    let cy = H as f32 / 2.0 + (ecy - H as f32 / 2.0) * k;
    (cx - w / 2.0, cy - h / 2.0, w / W as f32, h / H as f32)
}

/// (Guru-600 1.6.0) the camera between the panel (t 0) and the FM-1's screen alone (t 1): the panel scene zoomed toward
/// its LCD (the window's whole height at the end, as large as the screen alone is drawn), what is around it fading
/// out; at the end, the FM-1's screen itself, sharp
fn camera(out: &mut [u32], scene: &[u32], t: f32, fb: &[u16], lit: bool, frames: u64, desk: bool) {
    let e = t * t * (3.0 - 2.0 * t);
    let (gx, gy, gw, gh, gr) = panel::screen_glass();
    let in_glass = |x: f32, y: f32, rr: f32| {
        let (qx, qy) = ((x - (gx + gw / 2.0)).abs() - (gw / 2.0 - rr), (y - (gy + gh / 2.0)).abs() - (gh / 2.0 - rr));
        (qx.max(0.0).powi(2) + qy.max(0.0).powi(2)).sqrt() + qx.max(qy).min(0.0) - rr
    };
    if t >= 1.0 {
        // the glass as the panel draws it (its rim, its face), its LCD the FM-1's own picture, its shadow on the desk
        let ((x, y, w, h, r), (lx, ly, n)) = screen_layout();
        let z = screen_zoom();
        let s = panel::S as f32;
        let (soff, soft) = (8.0 * s, 20.0 * s);
        let sdf = |px: f32, py: f32, ox: f32, oy: f32, ww: f32, hh: f32, rr: f32| {
            let (qx, qy) = ((px - (ox + ww / 2.0)).abs() - (ww / 2.0 - rr), (py - (oy + hh / 2.0)).abs() - (hh / 2.0 - rr));
            (qx.max(0.0).powi(2) + qy.max(0.0).powi(2)).sqrt() + qx.max(qy).min(0.0) - rr
        };
        let mix = |a: u32, b: u32, f: f32| {
            let c = |sh: u32| ((((a >> sh) & 255) as f32) * (1.0 - f) + (((b >> sh) & 255) as f32) * f) as u32;
            c(16) << 16 | c(8) << 8 | c(0)
        };
        let ins = 2.0 * s * z;
        for py in 0..H {
            for px in 0..W {
                let (fx, fy) = (px as f32 + 0.5, py as f32 + 0.5);
                let c = (0.5 - sdf(fx, fy, x, y, w, h, r)).clamp(0.0, 1.0);
                let rgb = if c > 0.0 {
                    let v = (fy - y) / h;
                    let face = (0.5 - sdf(fx, fy, x + ins, y + ins, w - 2.0 * ins, h - 2.0 * ins, (r - ins).max(0.0))).clamp(0.0, 1.0);
                    mix(mix(0x2a2a2c, 0x1a1a1b, v), mix(0x0f0f10, 0x0b0b0c, v), face)
                } else { 0 };
                let a = if desk {
                    let k = ((soft * 0.5 - sdf(fx, fy, x, y + soff, w, h, r)) / soft).clamp(0.0, 1.0);
                    c + (1.0 - c) * 0.55 * k * k * (3.0 - 2.0 * k)
                } else { 1.0 };
                let ch = |sh: u32| ((((rgb >> sh) & 255) as f32) * c) as u32;
                out[py * W + px] = ((a * 255.0) as u32) << 24 | ch(16) << 16 | ch(8) << 8 | ch(0);
            }
        }
        // the LCD: the FM-1's screen, whole pixels; nothing yet: what to do
        let (lx, ly, n) = (lx as usize, ly as usize, n as usize);
        if frames > 0 {
            for yy in 0..n {
                let sy = yy * 240 / n;
                for xx in 0..n {
                    let p = if lit { fb[sy * 240 + xx * 240 / n] as u32 } else { 0 };
                    let rgb = ((p >> 11) * 255 / 31) << 16 | (((p >> 5) & 63) * 255 / 63) << 8 | (p & 31) * 255 / 31;
                    if ly + yy < H && lx + xx < W { out[(ly + yy) * W + lx + xx] = 0xFF00_0000 | rgb; }
                }
            }
        } else {
            let (cx, cy) = ((lx + n / 2) as f32, (ly + n / 2) as f32);
            panel::text(out, cx, cy - 30.0 * s, "CONNECT THE FM-1", 3 * panel::S, 0xD65440);
            panel::text(out, cx, cy + 6.0 * s, "USB, GURU-600 1.6", 2 * panel::S, 0xEEE8D8);
            for p in out.iter_mut() { if *p & 0x00FF_FFFF != 0 && *p >> 24 == 0 { *p |= 0xFF00_0000; } }
        }
        let _ = gr;
        return;
    }
    let (x0, y0, sx, sy) = cam_rect(e);
    let keep = 1.0 - e;                                   // (around the glass: fading out)
    let kk = (keep * 256.0) as u32;
    for oy in 0..H {
        let fy = y0 + oy as f32 * sy;
        let row = &mut out[oy * W..(oy + 1) * W];
        if fy < 0.0 || fy >= H as f32 { row.fill(0); continue; }
        let iy = fy as usize;
        let in_y = fy >= gy && fy < gy + gh;
        for (ox, px) in row.iter_mut().enumerate() {
            let fx = x0 + ox as f32 * sx;
            if fx < 0.0 || fx >= W as f32 { *px = 0; continue; }
            let c = scene[iy * W + fx as usize];
            *px = if in_y && fx >= gx && fx < gx + gw && in_glass(fx, fy, gr) <= 0.0 { c | 0xFF00_0000 } else {
                (((c >> 24) * kk >> 8) << 24) | (((c >> 16 & 255) * kk >> 8) << 16) | (((c >> 8 & 255) * kk >> 8) << 8) | ((c & 255) * kk >> 8)
            };
        }
    }
}

/// The SMK-37's window: its panel (panel_smk.rs), the mouse on its keys (velocity: how far down
/// a key is hit), pads, faders, wheels and knobs; the computer keyboard as on the page.
fn window_smk(o: &Opts, tx: &mpsc::Sender<Action>, lcd: &Mutex<Vec<u16>>, leds: &Mutex<[f32; 41]>, pads: &Mutex<[u32; 16]>, status: &Mutex<String>) {
    use fm1_soc::smk::{ANALOG_MOD, ANALOG_PITCH, MOD_REST, PITCH_REST};
    use panel_smk::Ctl as S;
    let (w, h) = (panel_smk::W, panel_smk::H);
    let mut win = match Window::new(&format!("SMK-37 · {} (emulated)", o.name), w, h, WindowOptions { resize: true, ..WindowOptions::default() }) {
        Ok(w) => w,
        Err(e) => return eprintln!("window: {e}"),
    };
    win.set_target_fps(60);
    let base = panel_smk::base();
    let mut buf = vec![0u32; w * h];
    let btn0 = fm1_soc::smk::BTN0;
    let (mut down, mut enc_clicks, mut turning) = ([false; 64], [0i32; 8], [0u32; 8]);
    let mut analog = [0u16; 23];
    analog[ANALOG_PITCH as usize] = PITCH_REST;
    analog[ANALOG_MOD as usize] = MOD_REST;
    let mut set_analog = |analog: &mut [u16; 23], i: usize, v: u16| {
        if analog[i] != v {
            analog[i] = v;
            let _ = tx.send(Action::Adc { ch: i as u8, value: v });
        }
    };
    let turn = |i: usize, clicks: i32, enc_clicks: &mut [i32; 8], turning: &mut [u32; 8]| {
        enc_clicks[i] += clicks;
        turning[i] = 10;
        let _ = tx.send(Action::Enc { enc: i as u8, clicks });
    };
    // 0 (softest) .. 1 (hardest) -> 80 ms .. 2 ms between a key's two contacts
    let vel = |f: f32| Action::Vel { us: (80_000f32.ln() + (2_000f32.ln() - 80_000f32.ln()) * f.clamp(0.0, 1.0)).exp() as u32 };
    let (mut grab, mut was_pressed, mut last_y, mut drag_acc, mut scroll_acc) = (None, false, 0f32, 0f32, [0f32; 8]);
    let mut last_title = Instant::now();
    eprintln!("SMK-37: click the keys (lower = harder), pads, buttons; drag faders, wheels, knobs. A..' C4..F5, Z/X OCTAVE, Space SEQ PLAY, R SEQ REC, 1..8 pads, arrows K1/K2; Esc quits");
    while win.is_open() && !win.is_key_down(Key::Escape) {
        let pressed = win.get_mouse_down(MouseButton::Left);
        if let Some((mx, my)) = win.get_mouse_pos(MouseMode::Clamp) {
            // (the window may be resized: back to panel coordinates)
            let (ww, wh) = win.get_size();
            let (mx, my) = (mx * w as f32 / ww.max(1) as f32, my * h as f32 / wh.max(1) as f32);
            if pressed && !was_pressed {
                grab = panel_smk::hit(mx, my);
                last_y = my;
                drag_acc = 0.0;
                match grab {
                    Some(S::Key(_, f)) => { let _ = tx.send(vel(f)); }
                    Some(S::Pad(p)) => set_analog(&mut analog, p, 700),
                    _ => {}
                }
            }
            if pressed {
                match grab {
                    Some(S::Key(k, _)) => {
                        if let Some(S::Key(k2, f)) = panel_smk::hit(mx, my) {
                            if k2 != k {
                                let _ = tx.send(vel(f));
                                grab = Some(S::Key(k2, f));
                            }
                        }
                    }
                    Some(S::Enc(i)) => {
                        drag_acc += last_y - my;
                        while drag_acc >= DRAG_PER_CLICK { drag_acc -= DRAG_PER_CLICK; turn(i, 1, &mut enc_clicks, &mut turning); }
                        while drag_acc <= -DRAG_PER_CLICK { drag_acc += DRAG_PER_CLICK; turn(i, -1, &mut enc_clicks, &mut turning); }
                    }
                    Some(S::Fader(f)) => set_analog(&mut analog, 16 + f, panel_smk::fader_value(f, my)),
                    Some(S::Pitch) => set_analog(&mut analog, ANALOG_PITCH as usize, panel_smk::wheel_value(true, my)),
                    Some(S::Mod) => set_analog(&mut analog, ANALOG_MOD as usize, panel_smk::wheel_value(false, my)),
                    _ => {}
                }
                last_y = my;
            }
            if let Some((_, dy)) = win.get_scroll_wheel() {
                if let Some(S::Enc(i)) = panel_smk::hit(mx, my) {
                    scroll_acc[i] += dy;
                    while scroll_acc[i] >= 1.0 { scroll_acc[i] -= 1.0; turn(i, 1, &mut enc_clicks, &mut turning); }
                    while scroll_acc[i] <= -1.0 { scroll_acc[i] += 1.0; turn(i, -1, &mut enc_clicks, &mut turning); }
                }
            }
        }
        if !pressed {
            match grab {
                Some(S::Pad(p)) => set_analog(&mut analog, p, 0),
                Some(S::Pitch) => set_analog(&mut analog, ANALOG_PITCH as usize, PITCH_REST),
                _ => {}
            }
            grab = None;
        }
        was_pressed = pressed;

        // held keys and buttons: the computer keyboard (as on the page) and the mouse
        let mut want = [false; 64];
        let mut pad_keys = [false; 8];
        for k in win.get_keys() {
            if let Some(id) = piano(k) {
                want[(id - 21 + 12) as usize] = true; // (piano() gives the FM-1's ids, C4 = 21)
            }
            let b = match k { Key::Left => Some(4), Key::Right => Some(5), Key::Space => Some(16), Key::R => Some(17), _ => None };
            if let Some(b) = b {
                want[(btn0 + b) as usize] = true;
            }
            let pad = [Key::Key1, Key::Key2, Key::Key3, Key::Key4, Key::Key5, Key::Key6, Key::Key7, Key::Key8].iter().position(|&p| p == k);
            if let Some(p) = pad {
                pad_keys[p] = true;
            }
        }
        for (p, &on) in pad_keys.iter().enumerate() {
            if grab != Some(S::Pad(p)) {
                set_analog(&mut analog, p, if on { 700 } else { 0 });
            }
        }
        match grab {
            Some(S::Key(id, _)) | Some(S::Btn(id)) => want[id as usize] = true,
            _ => {}
        }
        for id in 0..55 {
            if want[id] != down[id] {
                if want[id] && id < 37 && !matches!(grab, Some(S::Key(k, _)) if k as usize == id) {
                    let _ = tx.send(vel(0.75));
                }
                down[id] = want[id];
                let _ = tx.send(Action::Key { id: id as u8, down: want[id] });
            }
        }
        for k in win.get_keys_pressed(KeyRepeat::Yes) {
            match k {
                Key::LeftBracket => turn(0, -1, &mut enc_clicks, &mut turning),   // ([ ]: SELECT; - =: PRESETS)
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
        {
            let fb = lcd.lock().unwrap();
            let l = *leds.lock().unwrap();
            let pc = *pads.lock().unwrap();
            let st = panel_smk::State {
                lcd: &fb,
                enc_clicks: &enc_clicks,
                turning: &turning,
                down: &down,
                leds: &std::array::from_fn(|k| l[k]),
                pads: &pc,
                pad_force: &std::array::from_fn(|p| analog[p]),
                faders: &std::array::from_fn(|f| analog[16 + f]),
                pitch: analog[ANALOG_PITCH as usize],
                modw: analog[ANALOG_MOD as usize],
            };
            panel_smk::draw(&mut buf, &base, &st);
        }
        if win.update_with_buffer(&buf, w, h).is_err() {
            break;
        }
        if last_title.elapsed() >= Duration::from_millis(500) {
            win.set_title(&format!("SMK-37 · {} — {}", o.name, status.lock().unwrap()));
            last_title = Instant::now();
        }
    }
}

#[cfg(test)]
mod shots {
    use super::*;
    /// (5/12, the guide's and the site's pictures) DESK_PANEL=panel.ppm (a bench's FM1_BENCH_PANEL, W x H): that panel
    /// as the application lays it on the desk (DESK_OUT, RGBA raw), and its LCD alone as Screen shows it (SCREEN_OUT)
    #[test]
    fn desk_shots() {
        let Ok(path) = std::env::var("DESK_PANEL") else { return };
        let d = std::fs::read(&path).unwrap();
        let start = d.len() - W * H * 3;
        let mut buf: Vec<u32> = (0..W * H).map(|i| 0xFF00_0000 | (d[start + i * 3] as u32) << 16 | (d[start + i * 3 + 1] as u32) << 8 | d[start + i * 3 + 2] as u32).collect();
        // the LCD (panel pixels, LCD_N square) back to its 240 x 240 RGB565
        let mut fb = vec![0u16; 240 * 240];
        for y in 0..240 {
            for x in 0..240 {
                let p = buf[(panel::LCD_Y + (y * panel::LCD_N + panel::LCD_N / 2) / 240) * W + panel::LCD_X + (x * panel::LCD_N + panel::LCD_N / 2) / 240];
                fb[y * 240 + x] = (((p >> 19) & 31) << 11 | ((p >> 10) & 63) << 5 | ((p >> 3) & 31)) as u16;
            }
        }
        let (dcov, dalpha) = panel::desk_masks();
        panel::desk(&mut buf, &dcov, &dalpha);
        let raw = |b: &[u32]| -> Vec<u8> { b.iter().flat_map(|&p| [(p >> 16) as u8, (p >> 8) as u8, p as u8, (p >> 24) as u8]).collect() };
        if let Ok(o) = std::env::var("DESK_OUT") { std::fs::write(o, raw(&buf)).unwrap(); }
        let mut out = vec![0u32; W * H];
        camera(&mut out, &[], 1.0, &fb, true, 1, true);
        if let Ok(o) = std::env::var("SCREEN_OUT") { std::fs::write(o, raw(&out)).unwrap(); }
        println!("size {W} {H}");
    }
}
