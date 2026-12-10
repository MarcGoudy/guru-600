// SPDX-License-Identifier: GPL-3.0-only
// Guru-600 editor: the complete backup: Felucca's web/fm1backup.js (Copyright (C) 2026 Leo Kuroshita (@kurogedelic),
// Hügelton Instruments), its archive format (the Mac application's too), as a classic script (BK): the editor is opened
// from file://. Its own connection class is left out: the editor's link asks.
"use strict";
const BK = (() => {
// Local, complete musical archives. Requests name whitelisted objects, never flash addresses.
// 8: the FM6 patch bank of 1.0..1.0.2 (listed empty since 1.0.3: a restore of an older archive's bank moves its patches
// into the user presets restored before it); 9: the user presets' FM6 patches (1.0.3)
// Guru-600: 10 the P600's places, 11 the FM6 voice bank, 12 SLICE's MAN slices, after the samples (restored in this
// order): the machine comes back exactly as it was
// Guru-600 1.8: USR3 (34) retired; the eight projects (40..47) and the pattern pool (13..30, last: restored before the
// music now, 0) as the FM-1 stores them: a sector each ("CRS2" and its packed records; 0 bytes: none). The first
// builds of 1.8 had projects A..D (2..5) and the pool in 16 chunks of 4 patterns (13..28): V5, still read
const BACKUP_IDS = [0, 1, 6, 7, 8, 9, 32, 33, 10, 11, 12, 40, 41, 42, 43, 44, 45, 46, 47,
                    13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30];
const BACKUP_IDS_V5 = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 32, 33, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28];
const BACKUP_IDS_V4 = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 32, 33, 34, 10, 11, 12];   // Guru-600 1.0 .. 1.7, and their archives
const BACKUP_IDS_V3 = BACKUP_IDS_V4.filter((id) => id < 10 || id >= 32);   // 1.0.3 on (before Guru-600), and their archives
const BACKUP_IDS_V2 = BACKUP_IDS_V3.filter((id) => id !== 9);           // 1.0..1.0.2, and their archives
const BACKUP_IDS_V1 = BACKUP_IDS_V2.filter((id) => id !== 8);           // firmware before FM6, and its archives
const idsOf = (n) => [BACKUP_IDS, BACKUP_IDS_V5, BACKUP_IDS_V4, BACKUP_IDS_V3, BACKUP_IDS_V2, BACKUP_IDS_V1].find((ids) => ids.length === n) || null;
const bkMax = (id) => (id >= 32 && id <= 34 ? 81920 : 4096);   // (a sample; else a store's sector, 4 + 4032, or less)
const BACKUP_CMD = { LIST: 65, GET: 66, PUT: 67 };
const BACKUP_CHUNK = 256;
const bkU32 = (n) => Array.from({ length: 5 }, (_, i) => (n >>> (i * 7)) & (i === 4 ? 15 : 127));
const bkR32 = (a, off = 0) => {
  if (a.length < off + 5 || a[off + 4] > 15) throw new Error("Invalid archive number");
  return (a[off] | a[off + 1] << 7 | a[off + 2] << 14 | a[off + 3] << 21 | a[off + 4] << 28) >>> 0;
};
function bkPack(bytes) {
  const a = [];
  for (let off = 0; off < bytes.length; off += 7) {
    const chunk = bytes.subarray(off, off + 7);
    a.push(chunk.reduce((m, b, i) => m | (b >>> 7) << i, 0), ...chunk.map((b) => b & 127));
  }
  return a;
}
function bkUnpack(a, size) {
  const out = new Uint8Array(size); let i = 0, j = 0;
  while (j < size) {
    const n = Math.min(7, size - j), mask = a[i++];
    if (mask == null || mask >>> n) throw new Error("Invalid archive bytes");
    for (let k = 0; k < n; k++) {
      if (a[i] == null || a[i] > 127) throw new Error("Short archive chunk");
      out[j++] = a[i++] | (mask >>> k & 1) << 7;
    }
  }
  if (i !== a.length) throw new Error("Trailing archive bytes");
  return out;
}
function bkCrc(bytes) {
  let c = 0xffffffff;
  for (const b of bytes) {
    c ^= b;
    for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0);
  }
  return (~c) >>> 0;
}
function bkCheck(rc) {
  if (rc) throw new Error(({ 1: "Invalid archive object", 2: "Archive data failed validation", 3: "Stop playback first", 4: "Flash write failed", 5: "Start a fresh backup" })[rc] || `Archive error ${rc}`);
}
function bkManifest(a) {
  if (a[0] !== 1) throw new Error("Unsupported archive protocol");
  bkCheck(a[1]);
  const ids = idsOf(a[2]);
  if (!ids || a.length !== 3 + a[2] * 11) throw new Error("Incomplete archive manifest");
  return ids.map((id, i) => {
    const p = 3 + i * 11;
    if (a[p] !== id) throw new Error("Unexpected archive object");
    const size = bkR32(a, p + 1), crc = bkR32(a, p + 6);
    if (size > bkMax(id) || (!size && crc)) throw new Error("Archive object too large");
    return { id, size, crc };
  });
}
const bkBase64 = (bytes) => { let s = ""; for (const b of bytes) s += String.fromCharCode(b); return btoa(s); };
function readBackup(file) {
  if (typeof file === "string") file = JSON.parse(file);
  const ids = file && Array.isArray(file.objects) ? idsOf(file.objects.length) : null;
  if (!file || file.format !== "felucca-backup" || file.version !== 1 || !ids)
    throw new Error("Not a complete Felucca backup");
  const objects = file.objects.map((o, i) => {
    if (!o || o.id !== ids[i] || !Number.isInteger(o.size) || o.size < 0 || o.size > bkMax(o.id) ||
        !Number.isInteger(o.crc) || o.crc < 0 || o.crc > 0xffffffff || typeof o.data !== "string" ||
        o.data.length !== 4 * Math.ceil(o.size / 3) || !/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(o.data))
      throw new Error("Invalid backup object");
    const bytes = Uint8Array.from(atob(o.data), (c) => c.charCodeAt(0));
    if (bytes.length !== o.size || bkCrc(bytes) !== o.crc) throw new Error("Backup checksum mismatch");
    if (o.id >= 32 && o.id <= 34 && o.size) {
      if (o.size < 512) throw new Error("Short sample backup");
      const view = new DataView(bytes.buffer), length = view.getUint32(16, true), count = bytes[6];
      if (view.getUint32(0, true) !== 0x504d5346 || view.getUint16(4, true) !== 1 || !count || count > 16 ||
          length !== o.size - 512 || bkCrc(bytes.subarray(512)) !== view.getUint32(20, true)) throw new Error("Invalid sample backup");
      for (let z = 0; z < count; z++) {
        const off = 32 + z * 28, start = view.getUint32(off,true), n = view.getUint32(off+4,true),
          ls = view.getUint32(off+8,true), le = view.getUint32(off+12,true), rate = view.getUint32(off+16,true);
        if (!n || start > length || Math.ceil(n/2) > length - start || n > 163840 || ls > le || le >= n ||
            !rate || rate > 262144 || bytes[off+24] > 88 || bytes[off+25] > bytes[off+26]) throw new Error("Invalid sample zone");
      }
    }
    return { ...o, bytes };
  });
  // (Guru-600: the Mac application's export has none before it saved any; the FM-1 then keeps its own)
  // (and a save of the emulator on guru-600.com, converted: none before its firmware autosaved, or saved its settings)
  if ((!objects[0].size || !objects[1].size) && file.source !== "guru-600-app" && file.source !== "guru-600-emulator")
    throw new Error("Backup is missing the current music or settings");
  return { ...file, objects };
}
async function captureBackup(request, firmware, onProgress = () => {}) {
  const manifest = bkManifest(await request([BACKUP_CMD.LIST, []], { timeout: 3000, retries: 0 }));
  const objects = [], total = manifest.reduce((n, o) => n + o.size, 0); let done = 0;
  for (const o of manifest) {
    const bytes = new Uint8Array(o.size);
    for (let off = 0; off < o.size; off += BACKUP_CHUNK) {
      const size = Math.min(BACKUP_CHUNK, o.size - off);
      const a = await request([BACKUP_CMD.GET, [o.id, ...bkU32(off), size & 127, size >>> 7]], { timeout: 1000, retries: 1 });
      bkCheck(a[1]);
      if (a[0] !== o.id || bkR32(a, 2) !== off || (a[7] | a[8] << 7) !== size) throw new Error("Unexpected backup reply");
      bytes.set(bkUnpack(a.slice(9), size), off);
      done += size; onProgress(done, total);
    }
    if (bkCrc(bytes) !== o.crc) throw new Error("The device changed during backup. Try again while stopped.");
    objects.push({ ...o, data: bkBase64(bytes) });
  }
  const file = { format: "felucca-backup", version: 1, firmware, created: new Date().toISOString(), objects };
  readBackup(file); return file;
}
async function restoreBackup(request, file, onProgress = () => {}) {
  const archive = readBackup(file); // Validate every byte before the first destructive request.
  const total = archive.objects.reduce((n, o) => n + o.size, 0); let done = 0;
  const ask = async (r, o = {}) => request(r, { timeout: 4000, retries: 0, ...o });
  const put = async (args) => { const a = await ask([BACKUP_CMD.PUT, args]); bkCheck(a[2]); return a; };
  // Restore live music last. Other objects commit individually; a disconnect can leave a partial restore.
  let nslots = 3;                          // (Guru-600 1.8: 2 sample slots; an archive's USR3 is left out there)
  try { const a = await ask([15, []], { timeout: 1500 }); if (a.length && a[0] >= 1 && a[0] <= 3) nslots = a[0]; } catch (e) {}
  for (const o of [...archive.objects.slice(2), archive.objects[1], archive.objects[0]]) {
    if (o.id <= 1 && !o.size) continue;    // (an export of the Mac application without them: the FM-1 keeps its own)
    if (o.id >= 32 && o.id - 32 >= nslots) { done += o.size; onProgress(done, total); continue; }
    if (o.id >= 32) {
      const slot = o.id - 32;
      const check = (a) => { if (a[0] !== slot) throw new Error("Unexpected sample reply"); bkCheck(a.at(-1)); };
      if (!o.size) check(await ask([14, [slot]]));
      else {
        if (o.size < 512) throw new Error("Short sample backup");
        check(await ask([11, [slot]]));
        for (let off = 512; off < o.size; off += BACKUP_CHUNK) {
          const chunk = o.bytes.subarray(off, off + BACKUP_CHUNK);
          check(await ask([12, [slot, off & 127, off >>> 7 & 127, off >>> 14 & 127, ...bkPack(chunk)]]));
          done += chunk.length; onProgress(done, total);
        }
        check(await ask([13, [slot, ...bkPack(o.bytes.subarray(0, 480))]]));
        done += 512; onProgress(done, total);
      }
    } else {
      // Guru-600 (1/12/2026, on a real FM-1): right after the USER sounds' commit, the firmware may reuse its staging RAM
      // for a moment (proj_wire_gen moves on) and answers the next object's commit with rc 5, nothing written: that object
      // is sent again from its beginning (the same object alone always passes)
      const done0 = done;
      for (let attempt = 0; ; attempt++) {
        try {
          if (o.id >= 9) {                 // firmware before 1.0.3 does not take id 9, Felucca's own 10..12 (nor before 1.8 13..28) (rc 1 at begin, nothing written): skip it
            const a = await ask([BACKUP_CMD.PUT, [0, o.id, ...bkU32(o.size), ...bkU32(o.crc)]]);
            if (a[2] === 1) { done += o.size; onProgress(done, total); break; }
            bkCheck(a[2]);
          } else await put([0, o.id, ...bkU32(o.size), ...bkU32(o.crc)]);
          try {
            for (let off = 0; off < o.size; off += BACKUP_CHUNK) {
              const chunk = o.bytes.subarray(off, off + BACKUP_CHUNK);
              await put([1, o.id, ...bkU32(off), ...bkPack(chunk)]);
              done += chunk.length; onProgress(done, total);
            }
            await put([2, o.id]);
          } catch (e) { await put([3, o.id]).catch(() => {}); throw e; }
          break;
        } catch (e) {
          if (attempt >= 3 || e.message !== "Start a fresh backup") throw e;
          done = done0; onProgress(done, total);
          await new Promise((r) => setTimeout(r, 400));
        }
      }
    }
  }
  return archive;
}

// Guru-600: a save of the emulator on guru-600.com (fm1-emu's Export: "fm1-emulator-save", the flash sectors the
// firmware wrote) -> the same archive as the Mac application's (its backup.rs export: the same objects, read from the
// same flash map, Felucca's storage.c): what was composed in the browser goes onto a FM-1. The flash starts erased:
// the firmware's package never holds Felucca's objects, so every one the firmware saved is among the sectors.
const EMU_FLASH = 1 << 20, EMU_SECTOR = 4096, ST_MAGIC = 0x554c4546, ST_PAYLOAD = 256, ST_MAX = EMU_SECTOR - ST_PAYLOAD,
  SMP_BASE = 0xa0000, SMP_SIZE = 0x14000, SMP_DATA = 512, SMP_MAGIC = 0x504d5346,
  SLC_OFF = SMP_SIZE - 0x1000, SLC_LEN = 152, SLC_MAGIC = 0x314d4c53,
  FVB_HOME = 0xe7000, FVB_INFO = 224, FVB_LEN = 3616, FVB_MAGIC = 0x56364d46;
const eR32 = (f, at) => (f[at] | f[at + 1] << 8 | f[at + 2] << 16 | f[at + 3] << 24) >>> 0;
const eR16 = (f, at) => f[at] | f[at + 1] << 8;
function emuSector(obj, copy) {           // storage.c st_sector: copy A (0) / B (1) of an object
  const c = copy * EMU_SECTOR;
  if (obj === 0) return 0xfc000 + c;                              // settings
  if (obj === 7 || obj === 8) return copy ? 0xfe000 : 0x9f000;    // the FM6 banks
  if (obj === 9) return 0xe5000 + c;                              // the autosave: the current music
  if (obj === 10) return 0xd9000 + c;                             // the P600's places
  if (obj >= 5) return 0xdc000 + (obj - 5) * 2 * EMU_SECTOR + c;  // the USER sounds
  return 0xea000 + (obj - 1) * 2 * EMU_SECTOR + c;                // the projects A..D (1.6.1 .. 1.8's first builds)
}
function emuCopy(f, obj, copy) {          // storage.c st_head + st_body: a copy's [seq, payload], valid, or null
  const b = emuSector(obj, copy), h = f.subarray(b, b + 32), len = eR32(h, 12);
  if (eR32(h, 0) !== ST_MAGIC || eR16(h, 4) !== obj || eR16(h, 6) !== copy || len > ST_MAX || eR32(h, 28) !== bkCrc(h.subarray(0, 28)))
    return null;
  const p = f.subarray(b + ST_PAYLOAD, b + ST_PAYLOAD + len);
  return bkCrc(p) === eR32(h, 16) ? [eR32(h, 8), p] : null;
}
function emuLoad(f, obj) {                // storage.c st_current: the newest valid copy (A on a tie)
  const a = emuCopy(f, obj, 0), b = emuCopy(f, obj, 1);
  if (a && b) return (b[0] !== a[0] && ((b[0] - a[0]) >>> 0) < 0x80000000 ? b : a)[1];
  return (a || b || [0, new Uint8Array(0)])[1];
}
function emuSample(f, k) {                // a user slot's sample, header and data, as the archive holds it, or null
  const s = f.subarray(SMP_BASE + k * SMP_SIZE, SMP_BASE + (k + 1) * SMP_SIZE), len = eR32(s, 16), count = s[6];
  if (eR32(s, 0) !== SMP_MAGIC || eR16(s, 4) !== 1 || !count || count > 16 || !len || SMP_DATA + len > SMP_SIZE ||
      SMP_DATA + len > 81920 || bkCrc(s.subarray(SMP_DATA, SMP_DATA + len)) !== eR32(s, 20)) return null;
  for (let z = 0; z < count; z++) {
    const o = 32 + z * 28, start = eR32(s, o), n = eR32(s, o + 4), ls = eR32(s, o + 8), le = eR32(s, o + 12), rate = eR32(s, o + 16);
    if (!n || start > len || Math.ceil(n / 2) > len - start || n > 163840 || ls > le || le >= n || !rate || rate > 262144 ||
        s[o + 24] > 88 || s[o + 25] > s[o + 26]) return null;
  }
  return s.subarray(0, SMP_DATA + len);
}
function emuVoiceBank(f) {                // fm6_vbank.c: the FM6 voice bank at 0xE7000, valid, or null
  const h = f.subarray(FVB_HOME, FVB_HOME + 32), p = f.subarray(FVB_HOME + FVB_INFO, FVB_HOME + FVB_INFO + FVB_LEN);
  return eR32(h, 0) === ST_MAGIC && eR16(h, 4) === 32 && eR16(h, 6) === 0 && eR32(h, 12) === FVB_LEN &&
    eR32(h, 28) === bkCrc(h.subarray(0, 28)) && bkCrc(p) === eR32(h, 16) && eR32(p, 0) === FVB_MAGIC && eR16(p, 4) === 1 &&
    eR16(p, 6) === 32 ? p : null;
}
// Guru-600 1.8: crs.c's sectors (the projects', the pool's): "CRS2" and the payload, as the FM-1's backup gives them
const CRS_MAGIC = 0x32535243, CRS_POFF = 64, CRS_PMAX = EMU_SECTOR - CRS_POFF, PJ_TAG = 0x314a5250, PL_TAG = 0x314c4f50;
const plSector = (k) => (k < 17 ? 0xc8000 + k * EMU_SECTOR : 0xdb000);
function emuImage(f, at, tag) {
  const h = f.subarray(at, at + 32), plen = eR32(h, 12), none = new Uint8Array(0);
  if (eR32(h, 0) !== CRS_MAGIC || eR32(h, 4) !== tag || plen > CRS_PMAX || eR32(h, 28) !== bkCrc(h.subarray(0, 28))) return none;
  const p = f.subarray(at + CRS_POFF, at + CRS_POFF + plen);
  if (bkCrc(p) !== eR32(h, 16)) return none;
  const out = new Uint8Array(4 + plen);
  out.set([67, 82, 83, 50]); out.set(p, 4);
  return out;
}
function fromEmulatorSave(file) {
  if (typeof file === "string") file = JSON.parse(file);
  if (!file || file.format !== "fm1-emulator-save" || file.version !== 1 || !Array.isArray(file.sectors) || file.sectors.length > 256)
    throw new Error("Not a save of the emulator");
  const f = new Uint8Array(EMU_FLASH).fill(0xff), seen = new Set();
  for (const s of file.sectors) {
    if (!s || !Number.isInteger(s.at) || s.at < 0 || s.at >= EMU_FLASH || s.at % EMU_SECTOR || seen.has(s.at) ||
        typeof s.data !== "string" || s.data.length !== 4 * Math.ceil(EMU_SECTOR / 3) || /[^A-Za-z0-9+/=]/.test(s.data))
      throw new Error("Invalid emulator sector");
    const bytes = Uint8Array.from(atob(s.data), (c) => c.charCodeAt(0));
    if (bytes.length !== EMU_SECTOR) throw new Error("Invalid emulator sector");
    f.set(bytes, s.at); seen.add(s.at);
  }
  // a save of 1.8 or later: the stores' sectors (the projects', the pool's); before, the four projects as objects
  let crs = false;
  for (let k = 0; k < 8; k++) if (emuImage(f, 0xea000 + k * EMU_SECTOR, PJ_TAG).length) crs = true;
  for (let k = 0; k < 18; k++) if (emuImage(f, plSector(k), PL_TAG).length) crs = true;
  const objects = (crs ? BACKUP_IDS : BACKUP_IDS_V4.filter((id) => id !== 34)).map((id) => {
    let bytes;
    if (id >= 40) bytes = emuImage(f, 0xea000 + (id - 40) * EMU_SECTOR, PJ_TAG);
    else if (id >= 13 && id <= 30) bytes = emuImage(f, plSector(id - 13), PL_TAG);
    else if (id === 0) bytes = emuLoad(f, 9);                    // the current music: what the firmware autosaved last
    else if (id === 1) bytes = emuLoad(f, 0);
    else if (id <= 5) bytes = emuLoad(f, id - 1);           // projects A..D
    else if (id <= 7) bytes = emuLoad(f, id - 1);           // USER sounds 1-16, 17-32
    else if (id === 8) bytes = new Uint8Array(0);           // (the retired FM6 bank: always empty)
    else if (id === 9) bytes = emuLoad(f, 8);
    else if (id === 10) bytes = emuLoad(f, 10);
    else if (id === 11) bytes = emuVoiceBank(f) || new Uint8Array(0);
    else if (id === 12) {
      bytes = new Uint8Array(3 * SLC_LEN);
      for (let k = 0; k < 3; k++) {
        const s = emuSample(f, k), at = SMP_BASE + k * SMP_SIZE + SLC_OFF;
        if (s && s.length <= SLC_OFF && eR32(f, at) === SLC_MAGIC) bytes.set(f.subarray(at, at + SLC_LEN), k * SLC_LEN);
      }
    } else bytes = emuSample(f, id - 32) || new Uint8Array(0);
    return { id, size: bytes.length, crc: bytes.length ? bkCrc(bytes) : 0, data: bkBase64(bytes) };
  });
  // nothing the Guru-600 saved (another firmware's save, or none yet): never an archive that would only empty the FM-1
  if (!objects.some((o) => o.size && o.id !== 12)) throw new Error("No Guru-600 data in this save");
  return { format: "felucca-backup", version: 1, firmware: String(file.name || "").slice(0, 80), source: "guru-600-emulator",
    created: new Date().toISOString(), objects };
}

return { BACKUP_IDS, BACKUP_CMD, readBackup, captureBackup, restoreBackup, bkManifest, fromEmulatorSave };
})();
