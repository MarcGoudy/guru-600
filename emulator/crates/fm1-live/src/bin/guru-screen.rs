#![cfg_attr(windows, windows_subsystem = "windows")]
//! Guru-600 Screen on its own (tests: GURU_SCREEN_SHOT, GURU_SCREEN_TAP...): the Guru-600 application's FM-1 screen mode
//! (screen.rs; the application: main.rs --screen, or its Mode menu).
const PANEL_SCALE: usize = if cfg!(windows) { 1 } else { 2 };
#[path = "../panel.rs"]
#[allow(dead_code)]
mod panel;
#[path = "../screen.rs"]
#[allow(dead_code)]
mod screen;

fn main() {
    screen::run();
}
