//! Guru-600 1.6.0 (5/12/2026, Marc): the application's opening, as guru-600.com opens: the FM-1 drawn in wire (the
//! site's own segments: p600/intro/make_intro.py), the guru-600 logo above, the EMULATOR and SCREEN buttons under it
//! (neither brought forward: Marc, 5/12, the choice each time). EMULATOR: the wire turns to be seen from above, lies on where
//! the panel is, and the panel comes on it. SCREEN: the same, then the camera dives onto its screen, which becomes the
//! FM-1's screen (main.rs camera()). In the panel's pixels (panel::W x panel::H), premultiplied, alpha in the top byte.
use crate::panel::{self, H, W};
use std::time::Instant;

static FIL: &[u8] = include_bytes!("intro_fil.bin");
static LOGO: &[u8] = include_bytes!("intro_logo.bin");
static TRIB: &[u8] = include_bytes!("intro_trib.bin");   // (A PROPHET-600 TRIBUTE, as on the FM-1's splash)
static EMU: &[u8] = include_bytes!("intro_emu.bin");
static SCR: &[u8] = include_bytes!("intro_scr.bin");

const DRAW_S: f32 = 3.2;                 // the wire drawn, left to right (the site's)
const CREAM: (f32, f32, f32) = (238.0, 232.0, 216.0);
const RED: (f32, f32, f32) = (214.0, 84.0, 64.0);         // (the splash's tagline, p600/make_splash.py SUB; the site's .trib)

pub enum Step {
    Running,
    Emulator,
    Screen,
}

fn sm(x: f32) -> f32 {
    let x = x.clamp(0.0, 1.0);
    x * x * (3.0 - 2.0 * x)
}
fn u16le(b: &[u8], i: usize) -> usize { b[i] as usize | (b[i + 1] as usize) << 8 }

/// a pixel over what is there (premultiplied): colour rgb, opacity a
#[inline]
fn over(p: &mut u32, rgb: (f32, f32, f32), a: f32) {
    if a <= 0.0 { return; }
    let k = 1.0 - a;
    let q = *p;
    let ch = |sh: u32, v: f32| ((((q >> sh) & 255) as f32 * k) + v * a).min(255.0) as u32;
    *p = ch(24, 255.0) << 24 | ch(16, rgb.0) << 16 | ch(8, rgb.1) << 8 | ch(0, rgb.2);
}
/// an image (premultiplied RGBA, or coverage) drawn at (x, y) as dw x dh, at opacity a
fn blit(out: &mut [u32], src: &[u8], sw: usize, sh: usize, cov: Option<(f32, f32, f32)>, x: f32, y: f32, dw: f32, dh: f32, a: f32) {
    if a <= 0.0 { return; }
    let (x0, y0) = (x.max(0.0) as usize, y.max(0.0) as usize);
    let (x1, y1) = (((x + dw) as usize).min(W), ((y + dh) as usize).min(H));
    for oy in y0..y1 {
        let sy = (((oy as f32 + 0.5 - y) / dh * sh as f32) as usize).min(sh - 1);
        for ox in x0..x1 {
            let sx = (((ox as f32 + 0.5 - x) / dw * sw as f32) as usize).min(sw - 1);
            let p = &mut out[oy * W + ox];
            if let Some(col) = cov {
                over(p, col, src[sy * sw + sx] as f32 / 255.0 * a);
            } else {
                let i = (sy * sw + sx) * 4;
                let sa = src[i + 3] as f32 / 255.0 * a;         // (src premultiplied: src x a over what is there)
                if sa <= 0.0 { continue; }
                let k = 1.0 - sa;
                let q = *p;
                let ch = |sh: u32, v: f32| ((((q >> sh) & 255) as f32 * k) + v * a).min(255.0) as u32;
                *p = ch(24, src[i + 3] as f32) << 24 | ch(16, src[i] as f32) << 16 | ch(8, src[i + 1] as f32) << 8 | ch(0, src[i + 2] as f32);
            }
        }
    }
}
/// an antialiased line (Wu), cream, at opacity a
fn line(out: &mut [u32], x0: f32, y0: f32, x1: f32, y1: f32, a: f32) {
    let (dx, dy) = (x1 - x0, y1 - y0);
    let n = dx.abs().max(dy.abs()).ceil().max(1.0) as usize;
    let steep = dy.abs() > dx.abs();
    for i in 0..=n {
        let t = i as f32 / n as f32;
        let (x, y) = (x0 + dx * t, y0 + dy * t);
        if steep {
            let fx = x - 0.5;
            let ix = fx.floor();
            let f = fx - ix;
            let iy = y as isize;
            for (xx, w) in [(ix as isize, 1.0 - f), (ix as isize + 1, f)] {
                if xx >= 0 && (xx as usize) < W && iy >= 0 && (iy as usize) < H { over(&mut out[iy as usize * W + xx as usize], CREAM, a * w); }
            }
        } else {
            let fy = y - 0.5;
            let iy = fy.floor();
            let f = fy - iy;
            let ix = x as isize;
            for (yy, w) in [(iy as isize, 1.0 - f), (iy as isize + 1, f)] {
                if ix >= 0 && (ix as usize) < W && yy >= 0 && (yy as usize) < H { over(&mut out[yy as usize * W + ix as usize], CREAM, a * w); }
            }
        }
    }
}

/// the camera around the FM-1 (the site's: PerspectiveCamera 28°, the machine fitted to a zone of the window)
struct Cam { eye: [f32; 3], r: [f32; 3], u: [f32; 3], f: [f32; 3], k: f32, ox: f32, oy: f32 }
const BOX: [[f32; 3]; 2] = [[-37.2, 0.0, -16.2], [37.2, 12.2, 28.2]];
fn sub(a: [f32; 3], b: [f32; 3]) -> [f32; 3] { [a[0] - b[0], a[1] - b[1], a[2] - b[2]] }
fn dot(a: [f32; 3], b: [f32; 3]) -> f32 { a[0] * b[0] + a[1] * b[1] + a[2] * b[2] }
fn cross(a: [f32; 3], b: [f32; 3]) -> [f32; 3] { [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]] }
fn norm(a: [f32; 3]) -> [f32; 3] { let l = dot(a, a).sqrt(); [a[0] / l, a[1] / l, a[2] / l] }
impl Cam {
    fn at(az: f32, el: f32, dist: f32) -> Cam {
        let c = [(BOX[0][0] + BOX[1][0]) / 2.0, (BOX[0][1] + BOX[1][1]) / 2.0, (BOX[0][2] + BOX[1][2]) / 2.0];
        let eye = [c[0] + dist * el.cos() * az.sin(), c[1] + dist * el.sin(), c[2] + dist * el.cos() * az.cos()];
        let f = norm(sub(c, eye));
        let r = norm(cross(f, [0.0, 1.0, 0.0]));
        let u = cross(r, f);
        Cam { eye, r, u, f, k: 1.0 / (14.0f32.to_radians()).tan(), ox: 0.0, oy: 0.0 }
    }
    /// a point to the window's pixels
    fn p(&self, q: [f32; 3]) -> (f32, f32) {
        let d = sub(q, self.eye);
        let z = dot(d, self.f).max(1e-3);
        let (x, y) = (dot(d, self.r) / z * self.k, dot(d, self.u) / z * self.k);
        (W as f32 / 2.0 + x * H as f32 / 2.0 + self.ox, H as f32 / 2.0 - y * H as f32 / 2.0 + self.oy)
    }
    fn extent(&self) -> (f32, f32, f32, f32) {
        let (mut x0, mut x1, mut y0, mut y1) = (f32::MAX, f32::MIN, f32::MAX, f32::MIN);
        for k in 0..8 {
            let (x, y) = self.p([BOX[k & 1][0], BOX[(k >> 1) & 1][1], BOX[(k >> 2) & 1][2]]);
            x0 = x0.min(x); x1 = x1.max(x); y0 = y0.min(y); y1 = y1.max(y);
        }
        (x0, x1, y0, y1)
    }
    /// the closest camera at which the machine fits the zone (pixels), then centred in it
    fn fit(az: f32, el: f32, zx0: f32, zx1: f32, zy0: f32, zy1: f32) -> Cam {
        let (mut lo, mut hi) = (20.0f32, 2000.0f32);
        for _ in 0..22 {
            let m = (lo + hi) / 2.0;
            let (x0, x1, y0, y1) = Cam::at(az, el, m).extent();
            if x1 - x0 <= zx1 - zx0 && y1 - y0 <= zy1 - zy0 { hi = m } else { lo = m }
        }
        let mut c = Cam::at(az, el, hi);
        let (x0, x1, y0, y1) = c.extent();
        c.ox = (zx0 + zx1) / 2.0 - (x0 + x1) / 2.0;
        c.oy = (zy0 + zy1) / 2.0 - (y0 + y1) / 2.0;
        c
    }
}

pub struct Intro {
    segs: Vec<[f32; 6]>,
    alea: Vec<f32>,
    t0: Instant,
    hover: Option<bool>,
    choice: Option<(bool, Instant)>,
    drawn: f32,                          // (Enter or a click before the wire is drawn: it ends at once)
    plate: Vec<u8>,                      // (the plate's coverage, once)
}

impl Intro {
    pub fn new() -> Intro {
        let segs: Vec<[f32; 6]> = FIL.chunks_exact(24).map(|c| {
            let mut s = [0f32; 6];
            for (i, v) in s.iter_mut().enumerate() { *v = f32::from_le_bytes([c[i * 4], c[i * 4 + 1], c[i * 4 + 2], c[i * 4 + 3]]); }
            s
        }).collect();
        let mut x = 0x2545_F491u32;                // (the same "random" each time: a steady drawing)
        let alea = segs.iter().map(|_| { x ^= x << 13; x ^= x >> 17; x ^= x << 5; (x % 10000) as f32 / 10000.0 }).collect();
        let (bx, by, bw, bh, br) = panel::body_rect();
        // (Marc, 5/12: its corners as round as the Screen's glass)
        let (px, py, pw, ph, pr) = (bx - br * 0.1, by - br * 0.1, bw + br * 0.2, bh + br * 0.2, crate::screen_layout().0 .4);
        let mut plate = vec![0u8; W * H];
        for y in 0..H {
            for x in 0..W {
                let (fx, fy) = (x as f32 + 0.5, y as f32 + 0.5);
                let (qx, qy) = ((fx - (px + pw / 2.0)).abs() - (pw / 2.0 - pr), (fy - (py + ph / 2.0)).abs() - (ph / 2.0 - pr));
                let d = (qx.max(0.0).powi(2) + qy.max(0.0).powi(2)).sqrt() + qx.max(qy).min(0.0) - pr;
                plate[y * W + x] = ((0.5 - d).clamp(0.0, 1.0) * 255.0) as u8;
            }
        }
        Intro { segs, alea, t0: Instant::now(), hover: None, choice: None, drawn: 0.0, plate }
    }

    /// a mode chosen (the machine is switched on: main.rs)
    pub fn chosen(&self) -> bool { self.choice.is_some() }
    /// the mode chosen: Some(true) SCREEN, Some(false) EMULATOR
    pub fn choice(&self) -> Option<bool> { self.choice.map(|c| c.0) }

    /// a point (panel pixels) on one of the buttons
    pub fn on_button(x: f32, y: f32) -> bool {
        Intro::buttons().iter().any(|&(bx, by, s)| x >= bx && x < bx + s && y >= by && y < by + s)
    }

    /// the two buttons' squares (x, y, side), EMULATOR then SCREEN
    fn buttons() -> [(f32, f32, f32); 2] {
        let s = 0.13 * H as f32;
        let y = 0.865 * H as f32 - s / 2.0;
        [(W as f32 / 2.0 - 0.11 * W as f32 - s / 2.0, y, s), (W as f32 / 2.0 + 0.11 * W as f32 - s / 2.0, y, s)]
    }

    /// one frame: the mouse in the panel's pixels, a click begun now, Enter; panel: the panel as it shows (for the
    /// EMULATOR's end), screen: the FM-1's screen alone as main.rs camera() draws it (for SCREEN's)
    pub fn frame(&mut self, out: &mut [u32], mouse: Option<(f32, f32)>, click: bool, enter: bool, desk: bool,
                 panel: &dyn Fn(&mut [u32]), screen_at: &dyn Fn(&mut [u32], f32)) -> Step {
        let t = self.t0.elapsed().as_secs_f32();
        if std::env::var_os("GURU_INTRO_DEBUG").is_some() { eprintln!("intro t {t:.2}"); }
        let bt = Intro::buttons();
        let ui = sm((t - 1.4) / 0.8).max(self.drawn);   // (the buttons, once the wire is nearly drawn)
        self.hover = None;
        if let Some((mx, my)) = mouse {
            for (i, &(x, y, s)) in bt.iter().enumerate() {
                if mx >= x && mx < x + s && my >= y && my < y + s { self.hover = Some(i == 1); }
            }
        }
        if self.choice.is_none() {
            if click && ui > 0.3 { if let Some(h) = self.hover { self.choice = Some((h, Instant::now())); } }
            let _ = enter;
            if self.choice.is_some() && t < DRAW_S { self.drawn = 1.0; }
        }
        let ct = self.choice.map(|(_, at)| at.elapsed().as_secs_f32()).unwrap_or(0.0);
        let to_screen = self.choice.map(|c| c.0).unwrap_or(false);
        // the plate under the opening (the site's black), going as the machine comes
        // (Marc, 5/12: it stays, the panel drawn over it by the cut below)
        let plate_a = 0.98;
        let (bx, by, bw, bh, _) = panel::body_rect();
        out.fill(0);
        if !desk { out.fill(0xFF00_0000); }
        for (o, &c) in out.iter_mut().zip(self.plate.iter()) {
            if c > 0 { over(o, (14.0, 13.0, 12.0), c as f32 / 255.0 * plate_a); }
        }
        // the wire: drawn left to right (the site's formula), then, chosen, seen from above onto the panel's place
        let trace = if self.drawn > 0.0 { 1.0 } else { 1.0 - (1.0 - (t / DRAW_S).min(1.0)).powf(2.2) };
        let e_top = sm(ct / 0.75);                  // (to the view from above, lying where the panel is)
        // (Marc, 5/12: the wire as large as the plate allows, between the logo and the buttons)
        let (zx0, zx1, zy0, zy1) = (0.05 * W as f32, 0.95 * W as f32, 0.215 * H as f32, 0.785 * H as f32);
        let par = mouse.map(|(mx, _)| (mx / W as f32 - 0.5) * 0.10).unwrap_or(0.0) * (1.0 - e_top);
        let cam = Cam::fit(par, 60f32.to_radians(), zx0, zx1, zy0, zy1);
        let top = |q: [f32; 3]| (bx + (q[0] + 37.145) / 74.29 * bw, by + (q[2] + 16.195) / 44.39 * bh);
        // (Marc, 5/12: SCREEN as EMULATOR, the machine laid down, then main.rs's camera dives onto its screen)
        let zoom = 0.0;
        let wire_a = 0.85;                          // (it stays: the panel comes over it)
        let zoomed = |p: (f32, f32)| -> (f32, f32) {
            if zoom <= 0.0 { return p; }
            let (x0, y0, sx, sy) = crate::cam_rect(zoom);
            ((p.0 - x0) / sx, (p.1 - y0) / sy)
        };
        for (s, &al) in self.segs.iter().zip(self.alea.iter()) {
            let dt = ((trace * 1.5 - ((s[0] + 50.0) / 100.0) * 0.9 - al * 0.2) / 0.35).clamp(0.0, 1.0);
            if dt <= 0.0 { continue; }
            let (a, b) = ([s[0], s[1], s[2]], [s[0] + (s[3] - s[0]) * dt, s[1] + (s[4] - s[1]) * dt, s[2] + (s[5] - s[2]) * dt]);
            let (pa, pb) = (cam.p(a), cam.p(b));
            let (ta, tb) = (top(a), top(b));
            let la = zoomed((pa.0 + (ta.0 - pa.0) * e_top, pa.1 + (ta.1 - pa.1) * e_top));
            let lb = zoomed((pb.0 + (tb.0 - pb.0) * e_top, pb.1 + (tb.1 - pb.1) * e_top));
            line(out, la.0, la.1, lb.0, lb.1, wire_a);
        }
        // the logo above, the buttons under (going as soon as one is chosen)
        let gone = 1.0 - sm(ct / 0.3);
        let lw = 0.28 * W as f32;
        let (lws, lhs) = (u16le(LOGO, 0), u16le(LOGO, 2));
        let (lh, ly) = (lw * lhs as f32 / lws as f32, 0.045 * H as f32);
        blit(out, &LOGO[4..], lws, lhs, Some(CREAM), (W as f32 - lw) / 2.0, ly, lw, lh, sm(t / 0.9) * gone);
        // (Marc, 5/12: the tagline under it, in the FM-1's splash's proportions: 0.826 of the logo's width, 0.102 below)
        let (tws, ths) = (u16le(TRIB, 0), u16le(TRIB, 2));
        let tw = 0.826 * lw;
        let th = tw * ths as f32 / tws as f32;
        blit(out, &TRIB[4..], tws, ths, Some(RED), (W as f32 - tw) / 2.0, ly + lh + 0.102 * lw, tw, th, sm((t - 0.3) / 0.9) * gone);
        for (i, &(x, y, s)) in bt.iter().enumerate() {
            let me = i == 1;
            let lit = self.hover == Some(me) || self.choice.map(|c| c.0 == me).unwrap_or(false);
            let img = if me { SCR } else { EMU };
            let grow = if lit { 1.06 } else { 1.0 };
            let (gs, gx, gy) = (s * grow, x - s * (grow - 1.0) / 2.0, y - s * (grow - 1.0) / 2.0);
            blit(out, &img[4..], u16le(img, 0), u16le(img, 2), None, gx, gy, gs, gs, ui * gone * if lit { 1.0 } else { 0.62 });
        }
        // the end, both modes (Marc, 5/12: as guru-600.com's vitrine, fil.js coupe()): the wire laid down, the panel
        // drawn over it by a cut going diagonally from the bottom left to the top right (0.7 s); SCREEN's zoom then
        // (main.rs camera())
        if self.choice.is_some() {
            let r = ((ct - 0.8) / 0.7).clamp(0.0, 1.0);
            if r > 0.0 {
                let mut p = vec![0u32; W * H];
                panel(&mut p);
                let (ax, ay) = (0.55f32, -1.0f32);
                let n = (ax * ax + ay * ay).sqrt();
                let (nx, ny) = (-ax / n, -ay / n);
                let (lo, hi) = (nx.min(0.0) + ny.min(0.0), nx.max(0.0) + ny.max(0.0));
                let c = hi - r * (hi - lo);
                let soft = 3.0 / W as f32;                  // (an edge of a few pixels, not stepped)
                for y in 0..H {
                    let fy = ny * (y as f32 + 0.5) / H as f32;
                    for x in 0..W {
                        let f = nx * (x as f32 + 0.5) / W as f32 + fy - c;
                        if f < -soft { continue; }
                        let k = if f >= soft { 1.0 } else { (f + soft) / (2.0 * soft) };
                        mixin(&mut out[y * W + x], p[y * W + x], k);
                    }
                }
            }
            let _ = (screen_at, to_screen);
            if ct >= 1.55 { return if to_screen { Step::Screen } else { Step::Emulator }; }
        }
        Step::Running
    }
}

/// q over p at opacity k (both premultiplied)
#[inline]
fn mixin(p: &mut u32, q: u32, k: f32) {
    let a = p.to_owned();
    let ch = |sh: u32| (((a >> sh) & 255) as f32 * (1.0 - k) + ((q >> sh) & 255) as f32 * k) as u32;
    *p = ch(24) << 24 | ch(16) << 16 | ch(8) << 8 | ch(0);
}

#[cfg(test)]
mod tests {
    /// INTRO_SHOT=file.ppm cargo test --release --bin fm1-live intro_shot: the opening at 6 s, as a picture
    #[test]
    fn intro_shot() {
        let Ok(path) = std::env::var("INTRO_SHOT") else { return };
        let mut it = super::Intro::new();
        it.t0 = std::time::Instant::now() - std::time::Duration::from_secs(6);
        let mut out = vec![0u32; super::W * super::H];
        // INTRO_CT=seconds: that long after EMULATOR was chosen, the panel a plain grey
        if let Some(ct) = std::env::var("INTRO_CT").ok().and_then(|v| v.parse::<f32>().ok()) {
            it.choice = Some((false, std::time::Instant::now() - std::time::Duration::from_secs_f32(ct)));
        }
        it.frame(&mut out, None, false, false, false, &|o| o.fill(0xFF60_6060), &|_, _| {});
        let mut f = format!("P6 {} {} 255\n", super::W, super::H).into_bytes();
        for p in out { f.extend([(p >> 16) as u8, (p >> 8) as u8, p as u8]); }
        std::fs::write(path, f).unwrap();
    }
}
