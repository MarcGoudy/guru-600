//! Guru-600 on Windows: what the Mac's launcher (Contents/MacOS/Guru-600) and its dialogs (osascript) do there.
//!
//! Started with no arguments (a double-click on Guru-600.exe), the options the Mac's launcher gives are made here:
//! the firmware guru-600.fwsc next to the program, the flash memory kept in %APPDATA%\Guru-600\flash.bin, the
//! menus in the user's language (Help opens Notice\index.html next to the program). The file dialogs and the
//! messages are Windows' own (PowerShell's System.Windows.Forms, MessageBoxW).

use std::os::windows::process::CommandExt;
use std::path::PathBuf;
use std::process::Command;

/// the version shown in Help > About
pub const VERSION: &str = "1.6.0";

const CREATE_NO_WINDOW: u32 = 0x0800_0000;

#[link(name = "kernel32")]
extern "system" {
    fn GetUserDefaultLocaleName(name: *mut u16, len: i32) -> i32;
}
#[link(name = "winmm")]
extern "system" {
    fn timeBeginPeriod(period_ms: u32) -> u32;
}
#[link(name = "kernel32")]
extern "system" {
    fn GetCurrentThread() -> *mut core::ffi::c_void;
    fn SetThreadPriority(thread: *mut core::ffi::c_void, priority: i32) -> i32;
}
#[link(name = "user32")]
extern "system" {
    fn MessageBoxW(hwnd: *mut core::ffi::c_void, text: *const u16, caption: *const u16, kind: u32) -> i32;
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct Rect { l: i32, t: i32, r: i32, b: i32 }
#[repr(C)]
#[derive(Default)]
struct MonitorInfo { size: u32, monitor: Rect, work: Rect, flags: u32 }
#[link(name = "user32")]
extern "system" {
    fn GetWindowLongPtrW(h: *mut core::ffi::c_void, idx: i32) -> isize;
    fn SetWindowLongPtrW(h: *mut core::ffi::c_void, idx: i32, v: isize) -> isize;
    fn SetWindowPos(h: *mut core::ffi::c_void, after: *mut core::ffi::c_void, x: i32, y: i32, cx: i32, cy: i32, flags: u32) -> i32;
    fn GetWindowRect(h: *mut core::ffi::c_void, r: *mut Rect) -> i32;
    fn GetClientRect(h: *mut core::ffi::c_void, r: *mut Rect) -> i32;
    fn MonitorFromWindow(h: *mut core::ffi::c_void, flags: u32) -> *mut core::ffi::c_void;
    fn GetMonitorInfoW(m: *mut core::ffi::c_void, mi: *mut MonitorInfo) -> i32;
    fn GetMenu(h: *mut core::ffi::c_void) -> *mut core::ffi::c_void;
    fn SetMenu(h: *mut core::ffi::c_void, m: *mut core::ffi::c_void) -> i32;
}
const GWL_STYLE: i32 = -16;
const WS_OVERLAPPEDWINDOW: isize = 0x00CF_0000;
const WS_POPUP: isize = 0x8000_0000u32 as i32 as isize;
const SWP_NOZORDER: u32 = 0x4;
const SWP_FRAMECHANGED: u32 = 0x20;
const SWP_NOOWNERZORDER: u32 = 0x200;

fn monitor_of(h: *mut core::ffi::c_void) -> MonitorInfo {
    let mut mi = MonitorInfo { size: core::mem::size_of::<MonitorInfo>() as u32, ..Default::default() };
    unsafe { GetMonitorInfoW(MonitorFromWindow(h, 2 /* MONITOR_DEFAULTTONEAREST */), &mut mi) };
    mi
}

/// (Guru-600 1.6.0, Marc, 5/12: each start large, in the middle) the window, its proportions kept, at `part` of the
/// largest the screen's work area (without the taskbar) allows, centred there
pub fn fit_window(h: *mut core::ffi::c_void, part: f64) {
    let (mut wr, mut cr) = (Rect::default(), Rect::default());
    unsafe { GetWindowRect(h, &mut wr); GetClientRect(h, &mut cr); }
    let (cw, ch) = ((cr.r - cr.l).max(1) as f64, (cr.b - cr.t).max(1) as f64);
    let (dw, dh) = ((wr.r - wr.l) as f64 - cw, (wr.b - wr.t) as f64 - ch);   // (the frame, the title bar, the menu)
    let w = monitor_of(h).work;
    let (aw, ah) = ((w.r - w.l) as f64 - dw, (w.b - w.t) as f64 - dh);
    let k = (aw / cw).min(ah / ch) * part;
    let (nw, nh) = ((cw * k).round() + dw, (ch * k).round() + dh);
    let (x, y) = (w.l as f64 + ((w.r - w.l) as f64 - nw) / 2.0, w.t as f64 + ((w.b - w.t) as f64 - nh) / 2.0);
    unsafe { SetWindowPos(h, core::ptr::null_mut(), x as i32, y as i32, nw as i32, nh as i32, SWP_NOZORDER | SWP_NOOWNERZORDER) };
}

static FULL: std::sync::Mutex<Option<(isize, Rect, usize)>> = std::sync::Mutex::new(None);
/// (Guru-600 1.6.0, Marc: « une option plein écran… le fond devient noir ») on: the window without its frame, title
/// bar and menu, over the whole screen; off: as it was. Returns the state
pub fn fullscreen(h: *mut core::ffi::c_void, on: bool) -> bool {
    let mut full = FULL.lock().unwrap();
    unsafe {
        if on && full.is_none() {
            let style = GetWindowLongPtrW(h, GWL_STYLE);
            let mut r = Rect::default();
            GetWindowRect(h, &mut r);
            let menu = GetMenu(h);
            *full = Some((style, r, menu as usize));
            SetMenu(h, core::ptr::null_mut());
            SetWindowLongPtrW(h, GWL_STYLE, (style & !WS_OVERLAPPEDWINDOW) | WS_POPUP);
            let m = monitor_of(h).monitor;
            SetWindowPos(h, core::ptr::null_mut(), m.l, m.t, m.r - m.l, m.b - m.t, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
        } else if !on {
            if let Some((style, r, menu)) = full.take() {
                SetWindowLongPtrW(h, GWL_STYLE, style);
                SetMenu(h, menu as *mut core::ffi::c_void);
                SetWindowPos(h, core::ptr::null_mut(), r.l, r.t, r.r - r.l, r.b - r.t, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOOWNERZORDER);
            }
        }
    }
    full.is_some()
}

/// Windows' timer at 1 ms for this program (15.6 ms by default): the emulation thread waits 1 ms at a time
/// between two runs (main.rs), a wait Windows otherwise rounds up to ~16 ms, which starved the sound by fits
/// (Ax, 15/11/2026: a stutter on an i7-8700K, at every latency). As every audio program does on Windows.
pub fn fine_timer() {
    unsafe {
        timeBeginPeriod(1);
    }
}

/// the calling thread (the emulation's) above normal work, as the Mac's QoS user-interactive does (main.rs
/// high_priority); not TIME_CRITICAL: the window and the sound keep their turn
pub fn high_priority() {
    const THREAD_PRIORITY_HIGHEST: i32 = 2;
    unsafe {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    }
}

fn wide(s: &str) -> Vec<u16> {
    s.encode_utf16().chain(std::iter::once(0)).collect()
}

/// the user's language: "fr", "de", "es", "it", or "en"
fn lang() -> String {
    let mut b = [0u16; 85];
    let n = unsafe { GetUserDefaultLocaleName(b.as_mut_ptr(), b.len() as i32) };
    let s = if n > 1 { String::from_utf16_lossy(&b[..n as usize - 1]) } else { String::new() };
    s.split('-').next().unwrap_or("").to_lowercase()
}

/// the menus' words, as the Mac's launcher has them: (Help, its item, Backup, Export, Import, About)
fn words() -> [&'static str; 6] {
    match lang().as_str() {
        "fr" => ["Aide", "Notice d'utilisation du Guru-600", "Sauvegarde", "Exporter une sauvegarde…", "Importer une sauvegarde…", "À propos du Guru-600"],
        "de" => ["Hilfe", "Guru-600 Bedienungsanleitung", "Backup", "Backup exportieren…", "Backup importieren…", "Über Guru-600"],
        "es" => ["Ayuda", "Manual de usuario del Guru-600", "Copia de seguridad", "Exportar copia de seguridad…", "Importar copia de seguridad…", "Acerca de Guru-600"],
        "it" => ["Aiuto", "Manuale d'uso del Guru-600", "Backup", "Esporta backup…", "Importa backup…", "Informazioni su Guru-600"],
        _ => ["Help", "Guru-600 User Guide", "Backup", "Export Backup…", "Import Backup…", "About Guru-600"],
    }
}

/// the About item's title (the Help menu's second item)
pub fn about_title() -> String {
    words()[5].to_string()
}

/// a double-click on Guru-600.exe: the Mac launcher's options, with the files next to the program
pub fn default_args() -> Option<Vec<String>> {
    let here: PathBuf = std::env::current_exe().ok()?.parent()?.to_path_buf();
    let fwsc = here.join("guru-600.fwsc");
    if !fwsc.exists() {
        return None;
    }
    let data = PathBuf::from(std::env::var_os("APPDATA")?).join("Guru-600");
    let _ = std::fs::create_dir_all(&data);
    let w = words();
    let s = |p: PathBuf| p.to_string_lossy().into_owned();
    Some(vec![
        "Guru-600".into(),
        "--fwsc".into(), s(fwsc),
        "--flash".into(), s(data.join("flash.bin")),
        "--help-menu".into(), w[0].into(), w[1].into(), s(here.join("Notice").join("index.html")),
        "--backup-menu".into(), w[2].into(), w[3].into(), w[4].into(),
    ])
}

/// the user guide (or any file) in its usual program
pub fn open(file: &str) {
    let _ = Command::new("explorer").arg(file).spawn();
}

/// Windows' own file dialog: where to save the backup (`save`), or which one to open
pub fn choose_file(save: bool) -> Option<String> {
    let dialog = if save {
        "$d=New-Object System.Windows.Forms.SaveFileDialog;$d.FileName='Guru-600 backup.json';$d.DefaultExt='json';"
    } else {
        "$d=New-Object System.Windows.Forms.OpenFileDialog;"
    };
    let script = format!(
        "[Console]::OutputEncoding=[Text.Encoding]::UTF8;Add-Type -AssemblyName System.Windows.Forms;{dialog}\
         $d.Filter='JSON (*.json)|*.json';$f=New-Object System.Windows.Forms.Form -Property @{{TopMost=$true}};\
         if($d.ShowDialog($f) -eq 'OK'){{[Console]::Out.Write($d.FileName)}}"
    );
    let out = Command::new("powershell")
        .args(["-NoProfile", "-STA", "-Command", &script])
        .creation_flags(CREATE_NO_WINDOW)
        .output()
        .ok()?;
    let p = String::from_utf8_lossy(&out.stdout).trim().to_string();
    (!p.is_empty()).then(|| if save && !p.to_lowercase().ends_with(".json") { format!("{p}.json") } else { p })
}

/// a message box (a backup that could not be read or written, or About)
pub fn message(title: &str, text: &str) {
    let (t, c) = (wide(text), wide(title));
    unsafe {
        MessageBoxW(core::ptr::null_mut(), t.as_ptr(), c.as_ptr(), 0x40 /* MB_ICONINFORMATION */);
    }
}

/// (Marc, 5/12) a warning with two answers: true for "Yes" (the first, the default)
pub fn ask(title: &str, text: &str) -> bool {
    let (t, c) = (wide(text), wide(title));
    // MB_YESNO | MB_ICONWARNING | MB_TOPMOST; IDYES = 6
    unsafe { MessageBoxW(core::ptr::null_mut(), t.as_ptr(), c.as_ptr(), 0x04 | 0x30 | 0x0004_0000) == 6 }
}

/// Help > About
pub fn about() {
    message(
        &about_title(),
        &format!("Guru-600\nA PROPHET-600 TRIBUTE\n\nby Marc Massé, v{VERSION}\nbased on Felucca by Leo Kuroshita\n\nhttps://marcgoudy.github.io/guru-600/"),
    );
}
