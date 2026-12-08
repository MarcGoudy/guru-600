#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 PolarPatch (Arctic Scream's tools/arctic_wifi.py, this file started from)
# Copyright (C) 2026 Marc Massé (Guru-600)
"""Guru-600 1.7: the FM-1's Wi-Fi from a computer, over USB (SysEx F0 7D 4E 57 ..: firmware/src/radio_guru.c nw_frame).
The password goes down the cable to the FM-1, which keeps only the WPA2 key made from it.

  guru_wifi.py join SSID PASSWORD   join a network (Wi-Fi turns to JOIN); kept, joined again at every start
  guru_wifi.py forget               forget every network kept
  guru_wifi.py hotspot PASSWORD     the hotspot's own password (8..63 characters); "" for a new random one
  guru_wifi.py mode off|join|hotspot
  guru_wifi.py status [verbose]     what the FM-1 says of its network (verbose: a failing join's steps)
  [--port NAME]                     the MIDI port (part of its name; default: the USB one, Felucca / FM-1)

Needs mido with python-rtmidi."""
import argparse
import sys
import time

try:
    import mido
except ImportError:
    sys.exit("needs mido and python-rtmidi (pip install mido python-rtmidi)")

HEAD = [0x7D, 0x4E, 0x57]


def port_name(names, want):
    for n in names:
        if want and want.lower() in n.lower():
            return n
        if not want and "bluetooth" not in n.lower() and any(k in n.lower() for k in ("felucca", "fm-1", "guru")):
            return n
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cmd", choices=["join", "forget", "hotspot", "mode", "status"])
    ap.add_argument("args", nargs="*")
    ap.add_argument("--port")
    a = ap.parse_args()
    if a.cmd == "join":
        if len(a.args) != 2:
            sys.exit("join SSID PASSWORD")
        ssid, pw = a.args
        if not ssid or len(ssid.encode()) > 32 or not (8 <= len(pw) <= 63) or not (ssid + pw).isascii():
            sys.exit("SSID 1..32 characters, the password 8..63 (ASCII)")
        data = [1, *ssid.encode(), 0, *pw.encode(), 0]
    elif a.cmd == "forget":
        data = [2]
    elif a.cmd == "hotspot":
        pw = a.args[0] if a.args else ""
        if pw and not (8 <= len(pw) <= 63 and pw.isascii()):
            sys.exit("the hotspot's password: 8..63 characters (ASCII)")
        data = [3, *pw.encode(), 0]
    elif a.cmd == "mode":
        modes = {"off": 0, "join": 1, "hotspot": 2}
        if len(a.args) != 1 or a.args[0] not in modes:
            sys.exit("mode off|join|hotspot")
        data = [5, modes[a.args[0]]]
    else:
        data = [4, 1] if a.args[:1] == ["verbose"] else [4]
    out_n = port_name(mido.get_output_names(), a.port)
    in_n = port_name(mido.get_input_names(), a.port)
    if not out_n or not in_n:
        sys.exit("no FM-1 found on USB-MIDI")
    with mido.open_input(in_n) as inp, mido.open_output(out_n) as out:
        while inp.poll():
            pass
        out.send(mido.Message("sysex", data=HEAD + data))
        t0 = time.time()
        while time.time() - t0 < 3:
            m = inp.poll()
            if m is None:
                time.sleep(0.01)
                continue
            if m.type == "sysex" and list(m.data[:3]) == HEAD and m.data[3] == data[0]:
                ok = m.data[4] == 0
                print("ok" if ok else "refused")
                for ln in bytes(m.data[5:]).split(b"\0")[:3]:
                    if ln:
                        print("  " + ln.decode("ascii", "replace"))
                return 0 if ok else 1
    sys.exit("no answer (a build without the radio?)")


if __name__ == "__main__":
    sys.exit(main())
