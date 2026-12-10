// Guru-600 Screen for iPad (5/12/2026, Marc: « tablette Android, iPad et tablettes Windows »): the FM-1's screen, large,
// on an iPad connected to it by USB-C. The same frames as the Mac / Windows app (fm1-emu-src/.../bin/guru-screen.rs), the
// web page (p600/screen-web) and the firmware (Felucca/firmware/src/screen_mirror.c):
//   the iPad asks with F0 7D 47 36 48 01 F7 (again every 900 ms; 48 00 to stop), the FM-1 answers F0 7D 47 36 48 sub ...:
//   0 a rectangle of one colour, 1 / 7 the pixels of rows (RLE; 7: with "as the row above"), 2 the panel dark or lit,
//   8 the palette's THEME colour.
import CoreMIDI
import Foundation

final class MirrorLink: ObservableObject {
    /// The picture, RGB565 as the FM-1 holds it (240 x 240)
    private(set) var fb = [UInt16](repeating: 0, count: 240 * 240)
    @Published var version = 0          // bumped when the picture changed (the view redraws)
    @Published var connected = false    // an FM-1 port is there
    @Published var frames = 0           // pictures received since connected
    @Published var lit = true
    @Published var theme: UInt16? = nil

    private var client = MIDIClientRef()
    private var inPort = MIDIPortRef()
    private var outPort = MIDIPortRef()
    private var source: MIDIEndpointRef = 0
    private var dest: MIDIEndpointRef = 0
    private var sysex = [UInt8]()
    private var timer: Timer?
    private let lock = NSLock()

    init() {
        MIDIClientCreateWithBlock("Guru-600 Screen" as CFString, &client) { [weak self] _ in
            DispatchQueue.main.async { self?.rescan() }          // (a device came or went)
        }
        MIDIInputPortCreateWithBlock(client, "in" as CFString, &inPort) { [weak self] list, _ in
            self?.receive(list)
        }
        MIDIOutputPortCreate(client, "out" as CFString, &outPort)
        rescan()
        #if DEBUG
        // (tests, the simulator has no USB MIDI) GURU_DEMO=file.ppm: a picture received before, shown as if from the FM-1
        if let path = ProcessInfo.processInfo.environment["GURU_DEMO"], let d = FileManager.default.contents(atPath: path), d.count >= 240 * 240 * 3 {
            let px = [UInt8](d.suffix(240 * 240 * 3))
            for i in 0..<(240 * 240) {
                fb[i] = UInt16(px[i * 3] >> 3) << 11 | UInt16(px[i * 3 + 1] >> 2) << 5 | UInt16(px[i * 3 + 2] >> 3)
            }
            frames = 1; version = 1
        }
        #endif
        timer = Timer.scheduledTimer(withTimeInterval: 0.9, repeats: true) { [weak self] _ in self?.ask(true) }
    }

    /// The FM-1's ports: a name with Felucca, FM-1 or Guru (as the editor), not this program's own
    private func isFM1(_ e: MIDIEndpointRef) -> Bool {
        var name: Unmanaged<CFString>?
        guard MIDIObjectGetStringProperty(e, kMIDIPropertyDisplayName, &name) == noErr, let n = name?.takeRetainedValue() as String? else { return false }
        let l = n.lowercased()
        return (l.contains("felucca") || l.contains("fm-1") || l.contains("fm1") || l.contains("guru")) && !l.contains("screen")
    }

    func rescan() {
        var src: MIDIEndpointRef = 0, dst: MIDIEndpointRef = 0
        for i in 0..<MIDIGetNumberOfSources() where isFM1(MIDIGetSource(i)) { src = MIDIGetSource(i); break }
        for i in 0..<MIDIGetNumberOfDestinations() where isFM1(MIDIGetDestination(i)) { dst = MIDIGetDestination(i); break }
        if src != source {
            if source != 0 { MIDIPortDisconnectSource(inPort, source) }
            source = src
            if src != 0 { MIDIPortConnectSource(inPort, src, nil) }
        }
        dest = dst
        let on = src != 0 && dst != 0
        if on != connected {
            connected = on
            if !on { frames = 0 }
            if on { ask(false) }    // (off, then on: the whole screen again, even if kept on within the last 3 s)
        }
        if on { ask(true) }
    }

    /// F0 7D 47 36 48 on F7
    func ask(_ on: Bool) {
        guard dest != 0 else { return }
        let bytes: [UInt8] = [0xF0, 0x7D, 0x47, 0x36, 48, on ? 1 : 0, 0xF7]
        var list = MIDIPacketList()
        let p = MIDIPacketListInit(&list)
        _ = MIDIPacketListAdd(&list, MemoryLayout<MIDIPacketList>.size, p, 0, bytes.count, bytes)
        MIDISend(outPort, dest, &list)
    }

    private func receive(_ list: UnsafePointer<MIDIPacketList>) {
        var done = [[UInt8]]()
        for packet in list.unsafeSequence() {
            // (the bytes at their own length: a SysEx packet is often longer than MIDIPacket's 256-byte data field)
            let n = Int(packet.pointee.length)
            let base = UnsafeRawPointer(packet) + MemoryLayout<MIDIPacket>.offset(of: \MIDIPacket.data)!
            let raw = UnsafeBufferPointer(start: base.assumingMemoryBound(to: UInt8.self), count: n)
            for b in raw {
                if b == 0xF0 { sysex = [b]; continue }
                if sysex.isEmpty || b >= 0xF8 { continue }
                sysex.append(b)
                if b == 0xF7 { done.append(sysex); sysex = [] } else if sysex.count > 4096 { sysex = [] }
            }
        }
        guard !done.isEmpty else { return }
        lock.lock()
        var changed = false
        for f in done { changed = apply(f) || changed }
        lock.unlock()
        if changed {
            DispatchQueue.main.async { self.version &+= 1 }
        }
    }

    /// One frame into the picture; true if it changed something shown
    private func apply(_ f: [UInt8]) -> Bool {
        guard f.count >= 7, f[1] == 0x7D, f[2] == 0x47, f[3] == 0x36, f[4] == 48 else { return false }
        let sub = f[5]
        if sub == 2 {
            let on = f[6] != 0
            DispatchQueue.main.async { self.lit = on }
            return true
        }
        if sub == 8, f.count >= 10 {
            let c = UInt16(UInt32(f[6]) | UInt32(f[7]) << 7 | UInt32(f[8]) << 14)
            DispatchQueue.main.async { self.theme = c }
            return false
        }
        guard sub == 0 || sub == 1 || sub == 7, f.count >= 15 else { return false }
        let u14 = { (i: Int) in Int(f[i]) | Int(f[i + 1]) << 7 }
        let x = u14(6), y = u14(8), w = u14(10), h = u14(12)
        guard w > 0, h > 0, x + w <= 240, y + h <= 240 else { return false }
        DispatchQueue.main.async { if self.frames == 0 { self.lit = true }; self.frames += 1 }
        if sub == 0 {
            let c = UInt16(UInt32(f[14]) | UInt32(f[15]) << 7 | UInt32(f[16]) << 14)
            for j in 0..<h { for i in 0..<w { fb[(y + j) * 240 + x + i] = c } }
            return true
        }
        // pack7: a byte of high bits, then up to 7 bytes of their low 7 bits
        var raw = [UInt8](); raw.reserveCapacity(f.count)
        var i = 14
        let end = f.count - 1
        while i < end {
            let hb = f[i]; i += 1
            let g = min(7, end - i)
            for j in 0..<g { raw.append(f[i + j] | ((hb >> UInt8(j)) & 1) << 7) }
            i += g
        }
        let n = w * h
        var k = 0, r = 0
        func at(_ k: Int) -> Int { (y + k / w) * 240 + x + k % w }
        func px() -> UInt16? {
            guard r + 1 < raw.count else { return nil }
            let c = UInt16(raw[r]) << 8 | UInt16(raw[r + 1]); r += 2; return c   // (the panel's order: high byte first)
        }
        while r < raw.count && k < n {
            let t = raw[r]; r += 1
            if sub == 7 && t >= 0xC0 {                       // as the row above
                for _ in 0...Int(t & 0x3F) { let a = at(k); if k < n && a >= 240 { fb[a] = fb[a - 240] }; k += 1 }
            } else if t >= 0x80 {                            // one pixel, repeated
                guard let c = px() else { break }
                for _ in 0...Int(t & (sub == 7 ? 0x3F : 0x7F)) { if k < n { fb[at(k)] = c }; k += 1 }
            } else {                                         // pixels as they are
                for _ in 0...Int(t) { guard let c = px() else { break }; if k < n { fb[at(k)] = c }; k += 1 }
            }
        }
        return true
    }

    /// The picture as RGBA bytes (for a CGImage)
    func rgba() -> [UInt8] {
        lock.lock(); defer { lock.unlock() }
        var out = [UInt8](repeating: 255, count: 240 * 240 * 4)
        for i in 0..<fb.count {
            let p = lit ? fb[i] : 0
            out[i * 4] = UInt8((UInt32(p >> 11) * 255 + 15) / 31)
            out[i * 4 + 1] = UInt8((UInt32((p >> 5) & 63) * 255 + 31) / 63)
            out[i * 4 + 2] = UInt8((UInt32(p & 31) * 255 + 15) / 31)
        }
        return out
    }
}
