# Guru-600 editor: UI inventory (for the user guide)

Source folder: `/Users/marcmasse/Documents/FM-1/p600/editeur/`. File references are `file:line`. `app` = `guru-app.js`, `link` = `guru-link.js`, `html` = `index.html`. Everything below comes from the code as of 25 October 2026. Where the code does not settle a point, the entry says "unclear".

General facts:
- The whole page is one 1536 x 1024 "stage", scaled as one block to fit the window and centred. The extra space on the sides or top and bottom stays black (html:637-638, html:919-923).
- All on-screen text is upper case (CSS `text-transform: uppercase`, html:20). Values (`.v`) are not forced to upper case (html:120).
- The on-screen labels are always in English. Only the messages (toasts, confirm and prompt dialogs) follow the language setting (html:612-615, app:281-302).
- In French, decimal values use a comma, e.g. "-4,0 dB" (html:616).
- URL parameter `?tab=<page>` opens a page straight away. Page names: sound, seq, song, arp, fx, mod, tracks, projects, samples, backup, settings (html:668, html:969).

---

## 1. Opening and connecting

### Browser
- Needs Web MIDI with SysEx (`navigator.requestMIDIAccess({ sysex: true })`, app:349).
- If the browser has no Web MIDI, clicking CONNECT shows the toast `nomidi`: "This browser has no MIDI: use Chrome, Edge, Brave, Opera…" (app:348, app:283).
- If the user refuses MIDI access, the toast `denied` appears: "MIDI access was refused." (app:350).

### Automatic connection
- At opening: if MIDI permission was already granted (`navigator.permissions.query({name:"midi", sysex:true})` returns "granted"), the editor connects at once and silently ("quiet": no toast when no FM-1 is found) (app:386-387, app:346-348, app:353).
- Hot-plug: after MIDI access has been obtained once, plugging in a port whose name matches `felucca`, `fm-1`/`fm1` or `guru` (case-insensitive) triggers a quiet connect 300 ms later (app:380-383).
- Manual: click the LED or the label next to it (app:384-385).
- Ports used: the first input and the first output whose name matches `/felucca|fm-?1|guru/i` and that are not disconnected (app:351-352). If either is missing, the toast `nodevice` appears: "No FM-1 found: connect it by USB, with the Guru-600 firmware." (app:353).
- Firmware check: INFO must list a "P600" engine and report P_E0 = 103. Then the Guru-600 STATE request must get an answer. If any of these fails, the toast `oldfw` appears: "This FM-1 needs the Guru-600 firmware." Other errors give `noreply` (app:357-361, html:583).
- Once connected, the editor turns WATCH on, reads the 255 sound names (16 at a time), reads values and MORPH state, and reads the selected track. It then clears the "modified" state, lights the LED, shows the toast `connected` ("FM-1 connected"), and re-reads whichever page is shown (app:362-371, app:326-337).
- Keep-alive: WATCH is re-sent every 1 s. If it fails, the editor treats the FM-1 as disconnected (app:372-373).
- Disconnection (failed keep-alive, or the output port reports "disconnected"): the LED goes off, the label returns to CONNECT FM-1, the "other engine" dimming is removed, the beat flash and the PLAY/REC lights go off, and the toast `disconnected` appears: "FM-1 disconnected". The values on screen stay as they were (app:375-382).

### Connection LED and label
| State | LED | Label |
|---|---|---|
| Not connected | unlit dark-green glass (`#led.off`, html:163-164) | `CONNECT FM-1` (html:794, app:343) |
| Connected | lit green with a halo (html:29-31) | `FM-1 CONNECTED` (app:343) |

There is no intermediate "connecting" state (app:341-344).

### Offline behaviour (demo values)
- "Every control works on its own (the values here)" (app:2-3). Offline, each page shows the mockup's demo data:
  - SOUND: a demo set of values (html:605-610). Names "ORGAN I, CL. BRASS, STRINGS, P.GLIDE I, METALLIC I, TRI OCT REL, POWERSYNTH, MINI-LEAD", then "SOUND 9" to "SOUND 255" (html:669, app:152-153). Place 3 (STRINGS) is flagged "kept" (app:154). Place 1 is selected.
  - MORPH: B = place 12, position 40 %, MUTATE amount 40 (app:119). Note: html:834 writes "12 BRASS I" in the SOUND B field, but `showSounds()` → `showMorph()` immediately replaces it with "12 SOUND 12" (app:123, app:157, app:309).
  - SEQUENCER: a demo 16-step bass line with a chord, a tie, a rest, accents, chances, ratchets, nudges and conditions (seq:30-40), plus 6 automation records (seq:253-255).
  - SONG: 6 sections, shown as playing section 3 (song:8-10).
  - TRACKS: engines P600, P600, ANALOG, DRUM; demo mix (tracks:8-10).
  - PROJECTS: A, B, C saved; 5 USER sounds (projects:7-8).
  - SAMPLES: USR1 "VOX" 3 zones 41 KiB, USR2 empty, USR3 "BREAK" 1 zone 77 KiB, slot size 80 KiB (samples:7).
  - BACKUP: demo sizes (backup:10-11).
  - SETTINGS: a built-in list of the firmware's menu settings (settings:8-22).
- Edits made offline change only the screen. Actions that need the device show the toast `offline`: "Connect the FM-1 first." These are: transport ▶ ■ ● (app:417), MUTATE (app:147), SAVE / BACK TO ORIGINAL / EXPORT / IMPORT / RESET (app:426, 436, 442, 465, 467), SEQUENCER tools (seq:233), PLAY SONG / STOP (song:86), engine change (tracks:79), project SAVE/LOAD and USER STORE/LOAD/ERASE (projects:39, 45, 52, 63, 71), sample SEND/ERASE (samples:103, 125), backup SAVE/RESTORE (backup:62).

### Toasts
- One line, bottom centre of the stage, cream border, shown for 2.6 s. A new toast replaces the current one (html:571-573, html:950, app:303-307).

---

## 2. The header

### Logo
- "guru-600" (MonRong font) with "A PROPHET-600 TRIBUTE" in red below it (html:789-790).
- Double-click on the logo toggles full screen (app:266).

### Transport ▶ ■ ● (tooltips PLAY, STOP, REC: html:792-794)
- They act on pointer-down (app:420-422). Each sends the Guru-600 frame cmd 15 with op 1 (PLAY), 2 (STOP) or 3 (REC). The device's reply `[playing, armed-bits]` sets the lights (app:416-419).
- Offline, they show the toast `offline`. If the device does not reply, the toast `noreply` appears ("The FM-1 does not answer.") (app:417-418).
- PLAY is lit green while the FM-1 plays (app:413). REC is lit red while the selected track is armed, i.e. bit `track` of `armed` (app:414). STOP lights only while it is held down (html:73-75).
- The lights are also updated by the device's BEAT push (G6 cmd 14: playing, beat, armed, step) (link:44, app:401-403).
- What op 1 and op 3 do when pressed twice (toggle or not) depends on the firmware: unclear from the editor code.

### BPM box
- Range 40–240, integer (app:88). Default 120 (app:84).
- Drag up or down on the box like a knob: up raises the BPM. The full span of 200 BPM takes 180 stage pixels; with Shift held, drag is about 6.7 times finer (factor 0.15) (app:93, app:39-50).
- Mouse wheel on the box: ±3 BPM per notch (`max(1, round(200/64))`) (app:51).
- Double-click on the box: back to 120 (app:52, app:93).
- ▲ / ▼ arrows above and below the box: ±1 per click. Held down, the value repeats after 400 ms, then faster and faster (each delay × 0.8, down to 40 ms). Release or leaving the arrow stops it (app:94-105).
- Typing a value: not possible (no input field) (html:794).
- Connected: each change is sent as a SET of global 0 (G_BPM, scope 1) (app:91). Changes made on the FM-1 come back through the CHANGED push (app:394) and DUMP (app:318).
- Beat pulse: the box flashes on each beat pushed by the FM-1. The bar's first beat flashes orange, the others cream. The flash lasts `min(0.45 s, 0.8 × 60/BPM)` (app:107-116, html:83-90). It stops when playing stops. In FLAT mode, there is no animation, only a plain tint (html:60-62).

### TRACK 1–4
- Label "TRACK" and four buttons 1 2 3 4. The selected one is lit orange (html:795-796, html:94-96).
- Pointer-down on another track: all held notes are released, the track becomes selected, and, if connected, Felucca TRACK (27) is sent with the new track and everything is reloaded (values, place, MORPH) (app:255-260).
- The selected track also sets the MIDI channel of the keyboard and wheels (see §3), the REC light (app:414) and the "TRACK n" heading on FX (fx:88).
- Changing track does not ask for confirmation even when the sound has unsaved changes (app:255-260).

### Tabs
- SOUND, SEQUENCER, SONG, ARP, FX, MOD, TRACKS, PROJECTS, SAMPLES, BACKUP, SETTINGS (html:667). The active one is filled cream (html:102).
- Pointer-down on a tab shows that page (app:486, app:477-485). A tab whose page does not exist is dimmed ("later", 55 % opacity) and does nothing. All 11 pages exist, so none is dimmed after the first `showPage` (app:484, html:566).
- The header, tabs and keyboard never move. Only the area between the tabs and the keyboard changes (app:474).
- When a track plays an engine other than P600, every section except SOUNDS and MORPH is dimmed to 30 %, on every page because the rule is not limited to SOUND. On SOUND only, the notice `other` appears over the panel (html:567-569, html:949, app:320-322).

### The bulb (tooltip "LIGHT / FLAT")
- It sits at the right end of the tab bar (html:800-801). Click toggles between lit (glows, halos, lighter centres) and FLAT (no shadow, no glow, plain colours) (app:269-274, html:50-62).
- Stored in this browser: `localStorage["guru600-flat"]` = "1" for flat, "0" for lit. Read at opening (app:272, app:275).
- The same choice exists in SETTINGS > EDITOR > LIGHTING (LIT / FLAT) (settings:50-51, settings:71).

### Full screen (tooltip "FULL SCREEN")
- The full-screen button sits next to the bulb (html:802) and toggles full screen (app:267, app:278).
- Keyboard: F11, or Alt+Enter (app:263-265). The browser's own Escape leaves full screen. Note: the code comment says "F, Escape" (app:262), but there is no F-key binding.
- Double-click on the logo also toggles it (app:266).

### ? button (tooltip "HELP")
- Opens `../notice/index.html?lang=<en|fr>#s8` in a window named "guru600-guide" (app:277). `lang` is the editor's message language (html:612-615).
- The same anchor is used on every tab (not per tab). In `p600/notice/index.html`, `#s8` is chapter 8, "The P600 engine, page by page".

---

## 3. The keyboard area

### On-screen keys
- 22 white keys from C to C, three octaves, with their black keys (html:871-887). At OCT 0 the lowest key is C3 = MIDI 48, so the range is C3 to C6, 48–84 (app:186-187).
- Pointer-down on a key plays it. Dragging across keys glides: the old note stops and the new one starts (app:201-211). Releasing or cancelling the pointer stops the note (app:212-214). Each pointer holds its own note, so multi-touch works (app:188, app:204).
- A held key goes down 2 px, darker, with a white halo (html:560-565).

### Computer keys
- Physical key positions (`e.code`), so the same places work on AZERTY: A W S E D F T G Y H U J K O L P ; play C C# D D# E F F# G G# A A# B C C# D D# E, 17 notes (app:215-216).
- They play one octave above the on-screen base: A = C4 (MIDI 60) at OCT 0, ";" = E5 (76) (app:223).
- Z = octave down, X = octave up (app:220-221).
- Ignored when Cmd, Ctrl or Alt is held, and on key auto-repeat (app:218).
- Keys light the matching on-screen key (app:190, app:197-199).
- All notes are released when the window loses focus (app:226).
- There is no check for text fields. Typing in an input (for example the SAMPLES NAME or root-note fields) also plays notes, and Z/X change the octave (app:217-224).

### OCT − / OCT +
- Range −2 … +2 (app:227-228). With the computer keys, this gives C1 (24) to E7 (100).
- Changing octave releases all held notes (app:230).
- The buttons get the class `on` when the octave is below or above 0 (app:232-233). There is no CSS rule for `.oct.on` (only `.oct:active`, html:128-131), so the current octave is not visible on screen.

### PITCH and MOD wheels
- Two vertical strips with a blue indicator (html:849-850). Pointer-down or drag sets the position from the pointer's height (app:238-245).
- PITCH springs back to the middle on release (app:245, app:249). It sends pitch bend `0xE0|track`, 14-bit 0–16383, centre 8192 (app:249).
- MOD stays where it is left (app:237, app:250). It sends CC 1, 0–127 (app:250).
- Offline, the indicators move but nothing is sent.

### MIDI channel and velocity
- Notes and wheels use MIDI channel = selected track index, so TRACK 1 → channel 1 … TRACK 4 → channel 4 (`0x90|track`, `0x80|track`, app:191, app:195, app:249-250).
- Velocity is fixed at 100. Note-off velocity is 0 (app:191, app:195).
- Changing track releases held notes first (app:257).

---

## 4. Generic gestures

- Knob drag: vertical. Up raises the value. The full range takes 180 stage pixels, whatever the window size (the stage scale is compensated). Shift held: factor 0.15 (finer). Uses pointer capture, so the drag continues outside the knob (app:38-50).
- Knob wheel: one notch = `max(1, round(range/64))` steps. That is 2 for 0–127 ranges, 1 for small ranges, 3 for BPM (app:51).
- Knob double-click: back to the default (app:52). The default is the editor's own descriptor (`D[id].def`, html:590-603 and each page file). The Device class has a DESC request (link:73-81), but nothing calls it, so the defaults are not read from the FM-1.
- Value change: the knob's arc and value redraw. If connected, the value is sent with Felucca SET (scope 0 = track parameter, scope 1 for globals = id − 1000). Fast moves are coalesced so only the latest value is sent. If the device answers with a different value, the editor shows the device's value (app:10-31).
- "Modified" flag: any change to a parameter that belongs to the sound sets `dirty`. Sequencer, ARP, FX-insert, slicer and global parameters are excluded (`notSound`; app:15, app:32-33, seq:14, arp:25, fx:35). Moving the MORPH slider or pressing MUTATE also sets it (app:141, app:148). A CHANGED push from the FM-1 on a sound parameter also sets it (app:395). Nothing on screen shows this flag. It only triggers confirmation dialogs (see SOUND).
- Switches (vertical `.sw` with an LED dot; horizontal `.hsw` for UNISON and automation PLAY): pointer-down toggles. Lit = on (app:59-64, html:149-159).
- Radio (FILTER KEYBOARD): pointer-down on an option selects it. The lit option has a red dot (app:65-66, html:124-165).
- Choice buttons (ARP MODE, SCALE, FX TYPE …): pointer-down selects that value. The chosen one lights in the page's colour (orange by default, blue on FX, the section colour on MOD and SETTINGS, pink on SAMPLES) (app:71-72, html:265-268).
- Fields with ◀ ▶ arrows (MOD SOURCE/DESTINATION, LFO SYNC): pointer-down on an arrow = ±1. They wrap round, so past the last value comes the first. Mouse wheel on the field: up = +1 (app:73-78).
- SETTINGS fields: wrap round for lists; TUNE (a number) is clamped, not wrapped. Wheel works on the field (settings:79-88).
- One-shot buttons light while held (html:127-133). Dimmed buttons (`.dis`, 35 % opacity) look disabled (html:224). Several handlers do not check that state (see per-page notes).
- Tooltips: only the header icons have them: PLAY, STOP, REC, LIGHT / FLAT, FULL SCREEN, HELP (html:792-803). No other hover effects beyond the cursor shapes (ns-resize on knobs, BPM, faders and drag lanes; crosshair on the piano roll; pointer on clickable items).
- Confirm and prompt dialogs are the browser's native `confirm()` / `prompt()`.

---

## 5. The pages

### 5.1 SOUND

Layout and section titles as shown: POLY-MOD, LFO, OSCILLATOR A, OSCILLATOR B, MIXER (with MIXER / GLIDE / UNISON parts), FILTER, FILTER ENVELOPE, AMPLIFIER, VOICE, FX SENDS (title on two lines "FX / SENDS"), EXTRAS, SOUNDS, MORPH (html:641-666, html:806-844). Section colours come from the FM-1 screen (html:15-17).

Value display formats (html:617-634):
- %: `PCT`, 0–100 %. Bipolar %: `BIPCT`, −100 … +100 %.
- Time: `TIME`, 1.0 ms … 10.0 s, exponential. Shown as "x.x ms" below 10 ms, "nnn ms" below 1 s, "x.x s" above.
- LFO Hz: `LFOHZ`, 0.1 Hz … 40 Hz. One decimal below 10 Hz.
- Cutoff: `CUTOFF`, 30 Hz … 16.0 kHz.
- dB: `DB`, value 0 = "OFF", else (v−112)/2 dB, so −55.5 … +7.5 dB.
- Pan: `PAN`, "L n" / "C" / "R n" (0–100).
- INT: a plain number, with a unit if any ("st").

| Section | Label (as shown) | Kind | Param id | Range / values | Display | Default (dbl-click) | Source |
|---|---|---|---|---|---|---|---|
| POLY-MOD › SOURCE AMOUNT | FIL ENV (below) | knob | 71 PMENV | 0–127 | % | 0 | html:643, 597 |
| | OSC B (below) | knob | 72 PMB | 0–127 | % | 0 | html:643, 597 |
| POLY-MOD › DESTINATION | FREQ A | switch | 73 PMDST bit 1 | ENUM 0–3 | lit when bit set | 0 | html:644, 597 |
| | FILTER | switch | 73 PMDST bit 2 | | | | html:644 |
| LFO › FREQUENCY | (none) | knob | 9 LRATE | 0–127 | Hz | 60 | html:646, 592 |
| LFO › SHAPE | triangle / square icons + pill | pill | 10 LWAVE | click: TRI (1) ↔ SQR (3); pill left = TRI, right = SQR, unlit = any other value (0, 2, 4) | — | 0 | html:646, 728-733, app:67-68, html:905-906 |
| LFO › INITIAL / AMOUNT | (none) | knob (inverted) | 60 WHEEL | see note* | "n %" computed as 100 × (1 − position) | see note* | html:647, html:897-900, app:57 |
| LFO › DESTINATION | FREQ A-B | switch | 13 LD_PIT | on = 63, off = 0; lit when non-zero | | 0 | html:648, app:63, html:902 |
| | PW A-B | switch | 15 LD_SHP | same | | | html:648 |
| | FILTER | switch | 14 LD_FLT | same | | | html:648 |
| OSCILLATOR A › FREQUENCY | (none) | knob | 103 AFRQ | 0–63 | "n st" | 24 | html:650, 598 |
| OSCILLATOR A › SYNC | (none) | switch | 69 SYNC | 0/1 | | 0 | html:650, 596 |
| OSCILLATOR A › (no title) | SAW / TRI / PULSE (above) | 3 switches | 103+0 = AWAV bits 1/2/4 | ENUM 0–7 | | 1 | html:651, 598 |
| OSCILLATOR A › PULSE WIDTH | (none) | knob | 66 APW | 0–127 | % | 64 | html:652, 596 |
| OSCILLATOR B | FREQUENCY | knob | 105 BFRQ | 0–63 | "n st" | 24 | html:654, 599 |
| | FINE | knob | 68 BFIN | 0–127 | number | 0 | html:654, 596 |
| | SAW / TRI / PULSE | 3 switches | 104 BWAV bits 1/2/4 | 0–7 | | 1 | html:655, 598 |
| OSCILLATOR B › PULSE WIDTH | (none) | knob | 67 BPW | 0–127 | % | 64 | html:656, 596 |
| MIXER › MIXER | knob, value between "A" and "B" | knob | 109 MIX | 0–127 | % | 64 | html:775-777, 599 |
| MIXER › GLIDE | knob | knob | 38 GLIDE | 0–127 | time | 0 | html:778, 593 |
| MIXER › UNISON | horizontal switch | switch | 37 VOICE | lit when 3 (UNISON); click: 3 ↔ 0 (POLY). From MONO/LEGATO a click gives UNISON | | 0 | html:779-780, app:69-70, html:907-908 |
| FILTER | CUTOFF | knob | 107 CUT | 0–127 | Hz / kHz | 90 | html:659, 599 |
| | RESONANCE | knob | 108 RES | 0–127 | % | 0 | html:659, 599 |
| | ENVELOPE / AMOUNT | knob | 110 FENV | 0–127 | % | 40 | html:659, 600 |
| FILTER › KEYBOARD | OFF / HALF / FULL | radio | 74 KBD | 0 / 1 / 2 | red dot | 2 | html:660, 597 |
| FILTER ENVELOPE | ATTACK DECAY SUSTAIN RELEASE | knobs | 61 62 63 64 | 0–127 | time, time, %, time | 0, 70, 64, 60 | html:661, 760, 595 |
| AMPLIFIER | ATTACK DECAY SUSTAIN RELEASE | knobs | 1 2 3 4 | 0–127 | time, time, %, time | 10, 70, 90, 60 | html:662, 591 |
| VOICE | LEVEL | small knob, value at right | 0 LEVEL | 0–127 | dB / OFF | 104 (−4.0 dB) | html:663, 601 |
| | PAN | small knob | 39 PAN | −64…63 | L/C/R | 0 | html:663, 601 |
| | SPREAD | small knob | 95 SPRD | 0–127 | % | 0 | html:663, 601 |
| FX SENDS | DIST CHORUS DELAY REVERB | small knobs | 33 34 35 36 | 0–127 | % | 0 | html:664, 602 |
| EXTRAS | VINTAGE | knob | 76 VINT | 0–127 | % | 24 | html:665, 598 |
| | WHEEL | knob | 60 WHEEL | see note* | | | html:665 |
| | VEL > FLT | knob | 57 VEL | −64…63 | bipolar % | 0 | html:665, 594 |
| | DETUNE | knob | 44 DETUNE | 0–127 | number | 40 | html:665, 593 |

\*WHEEL (param 60): index.html declares it as `PCT 0–63, default 0` (html:594). guru-mod.js later replaces the descriptor with `BIPCT −64…63` because id 60 is also the MOD matrix slot 4 amount (mod:16-21). Display uses the new range: EXTRAS WHEEL shows a bipolar %, LFO INITIAL AMOUNT shows an inverted %. The SOUND knobs' drag and double-click handlers were bound before that and keep the old range (span 63, default 0 / inverted default 63) (app:55-58, app:80). The resulting behaviour is inconsistent. What the firmware really uses for 60 is unclear from the editor.

All of these set the "modified" flag and are sent with SET scope 0 (app:15, app:26).

Parameter ids: the ids written "103+…" are P_E0 + n with P_E0 = 103 (html:583-586).

#### Engine notice
If the selected track does not play P600, the panel shows `other`: "Track %s plays %s.<br>Choose a sound to switch it to P600." Everything but SOUNDS and MORPH is dimmed (app:320-322, app:290).

#### SOUNDS (right column)
- Title "SOUNDS" (html:808).
- Family filter chips (4 per row): ALL, BASS, LEAD, PAD, PLUCK, KEYS, DRUM, FX (html:810, families:2). Pointer-down on a chip shows only the places of that family; ALL shows all. The lit chip is the active filter (app:171-175). The family of each place is fixed in the editor (`FAMILY_OF`, 255 digits, families:3), not read from the device.
- The list has 255 rows: number box + name (html:812-816). The number is the place (1–255). Names come from the FM-1 (Guru-600 NAMES) once connected (app:326-332), with any leading number stripped (app:156).
- Row colours:
  - Selected place (current sound of the track): lit yellow, black text (html:142-144, html:217-219, app:161).
  - "Kept" place: name in orange with an orange glow (html:146, html:216, app:162). The flag comes from the device's NAMES reply (link:131). Going by the messages, it marks a place holding a sound the user saved or imported rather than the original ("Every sound you saved or imported is erased", app:287). BACK TO ORIGINAL is only enabled on kept places (app:167). The exact firmware meaning is unclear.
  - "Modified" (unsaved changes): no colour or mark. It only triggers dialogs.
- Pointer-down on a row loads that place: Guru-600 LOAD, then all values are reloaded (app:176-181). If the sound has unsaved changes (and the FM-1 is connected), it first asks `lose`: "The changes to this sound are not saved. Load another sound anyway?" (app:178). Offline it only moves the selection.
- Buttons (html:818-820):
  - SAVE TO THIS PLACE: needs the device. Confirms with `save`: "Save the current sound in place %s? The sound there now is replaced." Then sends Guru-600 SAVE (place). rc 1 gives `full`: "The memory of the places is full (55 sounds)."; rc 2 gives `notp6`: "This track does not play a P600 sound."; otherwise "modified" is cleared, the name is re-read and `saved` appears: "Saved in place %s" (app:425-434).
  - BACK TO ORIGINAL: dimmed when the place is not kept (app:167). Needs the device. If not kept it does nothing; else it confirms with `orig`: "Bring back the original sound of place %s?". It then sends FORGET + LOAD, reloads, and shows `origdone`: "Original sound back" (app:435-440).
  - EXPORT .SYX: needs the device. If modified, it confirms with `unsavedexp`: "The changes to this sound are not saved: the file will hold the sound as saved in place %s. Export anyway?". It sends Guru-600 EXPORT and downloads a file named `NNN NAME.syx` (3-digit place, the characters `\/:*?"<>|` replaced by "-", "P600" if there is no name). The file holds one 35-byte Sequential Prophet-600 SysEx message (`F0 01 02 … F7`) (app:441-451, link:139-143).
  - IMPORT .SYX: needs the device (toast `offline`). Opens a file picker (`.syx, .mid, application/octet-stream`). It finds Prophet-600 sounds in the file (Sequential 35-byte or GliGli `F0 00 61 16 01 …`, link:149-162). If there are none, the toast `impnone` appears: "No Prophet-600 sound in this file.". Otherwise it confirms with `imp`: "Put this sound in place %s? The sound there now is replaced." Only the first sound of the file is used. It sends Guru-600 IMPORT to the current place; rc 1 gives `full`. Else LOAD, reload, and `impdone`: "Imported in place %s" (app:452-465).
  - RESET ALL SOUNDS (red): needs the device. Confirms with `reset`: "Bring back the 255 original sounds? Every sound you saved or imported is erased." Then Guru-600 RESET, all names re-read, the current place reloaded, and `resetdone`: "The 255 original sounds are back" (app:466-471).
- Any of these with no reply gives `noreply`.

#### MORPH (band under the panel)
- Title "MORPH" (html:826). Four groups (html:828-842):
  - SOUND A: ◀ field ▶. The field shows the current place "n NAME" (app:166). ◀ / ▶ load the previous or next place (wrapping 1↔255), with the same `lose` check as the list (app:182-183).
  - MORPH n %: the value shows after the title (html:831, html:868). A slider runs between "A" and "B". Click or drag sets the position 0–100 % (integer), shows it, sets "modified", and, if connected, sends Guru-600 MORPH (place B, position), coalesced (app:127-142). No wheel, no double-click. The rail glows green on the side the thumb is nearer (html:857-869).
  - SOUND B: ◀ field ▶. It shows "n NAME" of place B. The arrows move B by one place (wrapping) and reset the position to 0 % on screen only. Nothing is sent until the slider is moved again (app:144-145).
  - MUTATE: a MUTATE button, the amount value, and an AMOUNT knob (html:836-841). AMOUNT ranges 1–127, shown as `round(amt × 100/127) %`, default 40 (≈31 %). Drag / wheel (±2) / double-click work; changes are local only (app:143, app:124-125). The MUTATE button needs the device. It sends Guru-600 MUTATE (amount), resets the position to 0, sets "modified" and reloads values; no reply gives `noreply` (app:146-149).
- When connected, B, the position and the amount are read from the device (MSTATE) (app:335).

#### EXTRAS
See the table above: VINTAGE, WHEEL, VEL > FLT, DETUNE (html:665).

---

### 5.2 SEQUENCER
The sequencer edits the selected track's 64 steps (seq:2-3).

#### SEQUENCE (top band)
| Label | Kind | Param | Range / values | Display | Default | Source |
|---|---|---|---|---|---|---|
| LEN | knob | 29 SLEN | 1–64 | number | 16 | seq:9, 57 |
| DIV | knob | 30 SDIV | 1/4, 1/8, 1/16, 1/32, 8T, 16T, 1/2, 1/1, 2BAR, 4BAR | name | 1/16 | seq:9, 12, 57 |
| SWING | knob | 31 SSWING | 0–100 | % | 0 | seq:9 |
| GATE | knob | 32 SGATE | 1–127 | % | 64 | seq:9 |
| QUANTIZE | switch | 94 SQNT | 0/1 | | 1 | seq:10, 58 |
| TRANSPOSE | knob | 28 TRANS | −24…+24 | "n st" | 0 | seq:10, 58 |

These are track parameters (SET scope 0). They do not mark the sound modified (seq:14). Changing LEN redraws the steps: steps beyond LEN are dimmed and cannot be edited (seq:303, seq:104, seq:153, seq:182, seq:196, seq:202).

- STEPS (group): 1-16, 17-32, 33-48, 49-64. Pointer-down chooses which 16 steps are shown (view only, nothing sent) (seq:62-63, seq:227-229).
- TOOLS (group): CLEAR, REVERSE, SHIFT ◀, SHIFT ▶, RANDOM, COOK, EUCLID, DOUBLE, HALF. They send Guru-600 TOOL (cmd 16) with codes 0, 1, 2, 3, 4, 5, 7, 12, 13 (seq:65-66, link:124). All need the device.
  - CLEAR confirms `seqclear`: "Clear the steps of this track?" (seq:235).
  - EUCLID prompts `euclid`: "EUCLID: hits, steps, rotation (e.g. 5 16 0)", pre-filled with the last values (initially "5 16 0"). Separators can be space, comma or "/". Invalid input gives `euclidbad`: "EUCLID: hits from 0 to the steps, steps from 1 to 64."; rotation is clamped to 0 … steps−1 (seq:236-242).
  - Reply rc 2 gives `notools`: "The tools need the Guru-600 firmware of the FM-1."; rc 1 gives `toolnone`: "Nothing to do."; success re-reads the track and toasts the button's own label (e.g. "REVERSE") (seq:244-249).

#### STEPS (piano roll)
- Keyboard strip on the left with "C3 –"-style labels at each C (seq:96-101). 15 rows (seq:91). The lowest row shown starts at MIDI 48 = C3; the code comment says "A#2", but 48 is C3 by its own `noteName` (seq:42, seq:93).
- Column header 1–16 (step numbers of the page). A stronger line every 4 (seq:103-106).
- Mouse wheel over the grid scrolls the visible notes by one semitone (lowest row between MIDI 12 and 96) (seq:192). After reading from the FM-1, the view fits the track's notes (seq:289-292).
- Pointer-down in the grid: toggles that note in that step (seq:178-189).
  - A chord holds up to 4 notes. A fifth gives `chord4`: "A step holds 4 notes at most."
  - Clicking in a TIE or REST step turns it into a NOTE step.
  - When a note is added and the FM-1 is connected, the note is auditioned (velocity of the step or 96, 180 ms) (seq:190).
- Pointer-down on a step number cycles NOTE → TIE → REST (seq:193-198).
- Drawing (seq:112-137):
  - Note bars are orange, brighter with higher velocity.
  - A TIE extends the previous bar, with a "TIE" label above it.
  - "REST" is written only where it cuts a sounding note (an empty step is also a rest on the FM-1).
- Playhead: the step pushed by the FM-1's BEAT, shown when it is on the visible page (seq:140-147, app:403).
- Edits work offline (screen only). Connected, each changed step is sent with Felucca STEP_SET (cmd 7), in order per step; failures give `noreply` (seq:171-176, link:110-115).

#### DETAIL (lanes under the roll)
Lanes as labelled: VELOCITY, ACCENT, SLIDE, CHANCE, RATCH, NUDGE, COND (seq:75-76).

| Lane | Gesture | Range / values | Display | Source |
|---|---|---|---|---|
| VELOCITY | click sets the value from the click height (only if the step has notes), then drag up/down | 1–127 | bar (0 when the step has no notes) | seq:156, 212-215 |
| ACCENT | click toggles (flag bit 1) | on/off | orange LED | seq:157, 204 |
| SLIDE | click toggles (flag bit 2) | on/off | orange LED | seq:158, 205 |
| CHANCE | drag up/down | 0–100 | number; blank when COND is set; dragging clears COND | seq:159, 208, 220 |
| RATCH | click cycles | ×1 ×2 ×3 ×4 | "×n" | seq:160, 206 |
| NUDGE | drag up/down | −8…+7 | "+n", "−n", "0" | seq:161, 208 |
| COND | click cycles | (blank), 1:2, 2:2, 1:3, 2:3, 3:3, 1:4, 2:4, 3:4, 4:4, FILL, !FILL | text; setting a condition resets CHANCE to 100 | seq:26, 162, 207 |

- Drag sensitivity: the lane's full range per 120 stage pixels (seq:217).
- Defaults of a fresh step: velocity 96, chance 100, ratchet ×1, nudge 0 (seq:28).

#### AUTOMATION (right column)
- "PLAY" horizontal switch: motion playback on/off. Sends Felucca MOTION op 1 (seq:80, seq:269-272).
- List: one row per record. It shows a lock icon (for a parameter lock), the step number (1-based), the parameter name and its value in its own format (seq:257-268). Names (seq:18-23): CUTOFF, RESONANCE, ENV AMOUNT, MIXER, GLIDE, FREQ A, FREQ B, PW A, PW B, FINE B, PM FIL ENV, PM OSC B, AMP ATTACK/DECAY/SUSTAIN/RELEASE, FLT ATTACK/DECAY/SUSTAIN/RELEASE, LFO FREQ, VINTAGE, WHEEL, VEL > FLT, DETUNE, LEVEL, PAN, SPREAD, DIST, CHORUS, DELAY, REVERB, WAVE A, WAVE B; other ids show as "PARAM n". Click selects a row (yellow).
- DELETE: removes the selected record. No confirmation. Connected: MOTION op 4 (step, id) (seq:273-277).
- CLEAR ALL: confirms `autoclr`: "Clear all the automation of this track?" Connected: MOTION op 2 (seq:278-282).
- There is no way to add records from the editor; records come from the FM-1 (read with MOTION op 8, link:116-122).

Reading: opening the page (connected) reloads values, the 64 steps (STEP_GET ×64) and the automation (seq:285-295, seq:300). STEP_CHANGED pushes from the FM-1 refresh one step while this page is shown (seq:296-299).

---

### 5.3 SONG
- SECTIONS (main box): a table with header `#  TRACK 1  TRACK 2  TRACK 3  TRACK 4  REPEAT` and 16 rows (song:29-37).
  - Used rows show a number, one slot per track (A, B, C, D or "–" = silent) and "×n" with ▲ ▼.
  - Empty rows show "·".
  - Slot colours: A orange, B cyan, C pink, D violet, "–" grey (song:7).
  - Click a slot: cycles A → B → C → D → – (song:49).
  - ▲ / ▼: repeats 1–16 (song:50).
  - Clicking a row selects it (yellow number) (song:48, html:348).
  - The section playing is highlighted with a cream band (song:31, html:346-347).
- SONG (right column) (song:17-22):
  - ▶ PLAY SONG: Felucca SONG op 6. Lit green while the song runs (song:39, song:64).
  - ■ STOP: SONG op 7 (song:65).
  - Both need the device.
  - Status text: while running, "SECTION r / n" and "REPEAT x / y"; otherwise "SECTIONS n" (song:40-41). The HTML placeholders "SECTION – / –" / "REPEAT – / –" are replaced at the first draw.
  - ADD: appends a copy of the last section (or A A A A ×1 if the list is empty), selected (song:55).
  - INSERT: inserts A A A A ×1 at the selected row (song:56).
  - DELETE: removes the selected row (song:57).
  - MOVE UP / MOVE DOWN: move the selected row (song:58-59).
  - CLEAR SONG: confirms `songclr`: "Clear the whole song?" (song:60).
  - At most 16 sections (song:55-56). These edits work offline (screen only). Connected, the whole list is written with SONG op 5 after each edit (song:76-84).
  - SLOTS: LEDs A B C D, lit when that project slot holds a saved project (PROJECT op 2) (song:21, song:93). Hint: "SAVE THEM IN PROJECTS" (song:22).
- Device refusals (song:74, 81, 87):
  - rc 1 gives `songbad`: "The FM-1 refused these sections."
  - rc 2 gives `songbusy`: "The FM-1 is busy: try again."
  - rc 3–6 give `songslot`: "Slot %s is empty: save a pattern in it (PROJECTS) first." with %s = A–D.
- While the page is shown and connected, the song state is polled every 500 ms (SONG op 4) (song:96-101). If the device stops answering, each poll can toast `noreply` (song:87-88).

---

### 5.4 ARP
These are track parameters: they do not mark the sound modified (arp:25).

- ARPEGGIATOR (top):
  - MODE: 15 buttons (5 columns): OFF, UP, DN, UPDN, RND, ORD, REPEAT, DNUP, UP+8, CONV, DIVG, PINKY, THUMB, WALK, CHORD (17 AMODE) (arp:8, arp:41).
  - Knobs (arp:44):
    - RATE: 18, names as DIV (1/4 … 4BAR), default 1/16.
    - OCT: 19, 1–4, default 1.
    - GATE: 20, 1–127 %, default 64.
    - SWING: 21, 0–100 %.
    - PROB: 22, 0–127 %, default 127.
  - HOLD: switch (23) (arp:46-47).
  - ORDER: NOTE / PLAY (24) (arp:48).
- SCALE (bottom left):
  - ROOT: 12 buttons C … B (25) (arp:9, arp:53).
  - SCALE: 16 buttons: CHR, MAJ, MIN, DOR, MIX, PEN, MPEN, HARM, PHRY, LYD, LOC, MEL, BLUES, WHOLE, DIMHW, DIMWH (26) (arp:10, arp:54).
  - QUANTIZE: OFF, SNAP, WHITE, SEQ, SEQ+T (27) (arp:11, arp:55).
  - TRANSPOSE: knob. The same parameter as SEQUENCER TRANSPOSE (28, −24…+24 st) (arp:56).
- CHORD (bottom middle):
  - CHORD: OFF, DIA3, DIA7, MAJ, MIN, DOM7, MAJ7, MIN7, SUS4, POW, MEM (81) (arp:12, arp:61).
  - VOICING: CLOSE, OPEN, INV1, INV2, +OCT (82) (arp:13, arp:62).
- KEY (right column): one octave drawn vertically, B at the top and C at the bottom. The scale's notes are lit orange and the root has a black dot. The caption below reads e.g. "C MIN · 7 NOTES" (arp:71-83). The display only.
- Defaults (dbl-click on knobs): arp:16-21.
- Opening the page (connected) reloads the values (arp:86).

---

### 5.5 FX
Headings: "TRACK n" above the top row (it follows the selected track) and "ALL TRACKS" above the bottom row (fx:56, fx:88). Choices light blue (fx:51).

- INSERT (track): TYPE: OFF, SOFT, HARD, FOLD, FUZZ, CRUSH, PHASR, FLANG, CHOR (96) (fx:9, fx:58). Four knobs. The first three change their label with TYPE (fx:22-33):
  - OFF … FUZZ: DRIVE (%), TONE (Hz/kHz), LEVEL (dB).
  - CRUSH: BITS (1–16, one name per 1/16 of the knob), RATE (689, 919, 1.1k, 1.4k, 1.8k, 2.2k, 2.8k, 3.7k, 4.4k, 5.5k, 7.4k, 8.8k, 11k, 15k, 22k, 44k, followed by " Hz"), LPF (Hz/kHz).
  - PHASR / FLANG / CHOR: RATE (Hz), DEPTH (%), FDBK (%).
  - The three knobs are 97, 98, 99, 0–127, default 64. The fourth is MIX (100, 0–127 %, default 127) (fx:14, fx:58).
- SLICER (track) (fx:59-62):
  - MODE: OFF, GATE, STUT (45).
  - PATTERN: knob 1–16 (46).
  - DEPTH: knob % (48, default 127).
  - RATE: 1/8, 1/16, 1/32, 8T, 16T, 32T (47, default 1/16).
- SENDS (track): DIST, CHORUS, DELAY, REVERB (33–36). The same parameters as SOUND › FX SENDS and the TRACKS send knobs, so changing them here marks the sound modified (fx:63-65; these ids are not in `notSound`, fx:35).
- DELAY (all tracks, globals) (fx:10, fx:16, fx:20, fx:66-68):
  - TIME: 1/4, 1/8, 1/16, 1/32, 8T, 16T, 1/2, 1/1, 2BAR, 4BAR, 1/8D, 1/16D, 1/4D (G4, default 1/8).
  - FEEDBACK: 0–120, shown "n %" (G5, default 60).
  - COLOR: % (G6, default 70).
  - MIX: % (G7, default 90).
- CHORUS (globals): RATE (G10, Hz, default 40) and DEPTH (G11, %, default 60) (fx:69-71).
- REVERB (globals): TYPE ROOM / SPRING / HALL (G24, default HALL), SIZE (G8, %, default 90), DAMP (G9, %, default 60) (fx:72-74).
- MASTER (right column): TUNE (G3, −50…+50 "ct") and GROOVE (G1, 0–100 %). Hint: "TUNE: ALL TRACKS · GROOVE: THE SONG'S SWING" (fx:75-78).
- Globals are sent with SET scope 1 (app:17, app:26).
- The MASTER TUNE value is not pushed into SETTINGS › AUDIO › TUNE. The opposite direction works: changing TUNE in SETTINGS updates FX (settings:61).
- Opening the page (connected) reloads the values (fx:90).

---

### 5.6 MOD
- MOD MATRIX: column headers SOURCE, DESTINATION, AMOUNT. Four rows numbered 1–4 (mod:46-59). Each row has:
  - SOURCE field ◀ ▶: OFF, LFO, ENV, VEL, KEY, RAND, MODW, AT, EXPR, S&H, SLEW. Params 49 / 52 / 55 / 58.
  - "→".
  - DESTINATION field ◀ ▶: OFF, PITCH, CUT, SHP, AMP, PAN, DIST, CHO, DLY, REV, RATE, VIB, WAVE A, FREQ A, WAVE B, FREQ B, CUTOFF, RESONANCE, MIXER, ENV AMOUNT, DEPTH, VEL, TIME. These are E1–E8 renamed with the P600's parameters. Params 50 / 53 / 56 / 59.
  - AMOUNT: a bipolar knob, −100…+100 %. Params 51 / 54 / 57 / 60.
  - Tags: row 3 "EXTRAS · VEL > FLT", row 4 "EXTRAS · WHEEL" (mod:9-21, mod:57). Slot 3's amount is the same parameter as SOUND › EXTRAS › VEL > FLT (57), and slot 4's is the same as EXTRAS › WHEEL / LFO INITIAL AMOUNT (60).
  - The fields wrap round and respond to the wheel (app:73-78).
- LFO (mod:60-67):
  - SYNC: field: OFF, 4BAR, 2BAR, 1/1, 1/2, 1/4, 1/8, 8T, 1/16, 16T, 1/32 (91).
  - TRIG: NOTE / FREE (92).
  - POLARITY: BI / UNI (93).
  - Knobs: PHASE (11, 0–127, number), FADE (12, time), TO AMP (16, %).
- VOICE (mod:68-71):
  - MODE: POLY / MONO / LEGATO / UNISON (37). The same parameter as SOUND › UNISON.
  - GLIDE: RATE / TIME (41).
  - PRIORITY: LAST / LOW / HIGH (42).
  - VOICES: ROTATE / REUSE (43).
- ENVELOPE (mod:72-76):
  - SYNC: switch (102).
  - TO FILTER (5), TO PITCH (6), TO SHAPE (7): bipolar knobs, %.
- ACTIVE (right column): a read-only list of "SOURCE → DESTINATION value" for (mod:86-97):
  - matrix slots with source, destination and amount all non-zero;
  - LFO → FREQ A-B / PW A-B / FILTER / AMP when non-zero;
  - POLY-MOD → FREQ A / FILTER / FREQ A + FILTER (value shown = FIL ENV amount);
  - ENV → FILTER / PITCH / SHAPE.
  - "—" when there is nothing to list.
- These MOD parameters are not in `notSound`, so they mark the sound modified. Whether they are stored with the P600 sound is unclear.
- Opening the page (connected) reloads the values (mod:100).

---

### 5.7 TRACKS
Four strips, TRACK 1 … TRACK 4. The selected strip has an orange title and glow; a muted strip (or one silenced by another's SOLO) is dimmed except its MUTE/SOLO row (tracks:14-27, tracks:34-35, html:433-434).

Each strip, top to bottom:
- Engine field ◀ name ▶ (tracks:18, tracks:36-37, tracks:78-90).
  - Colours: P600 orange, DRUM pink, FM6 violet, others cyan (tracks:12).
  - Arrows need the device and confirm `engchg`: "Change the engine of track %s? Its sound is replaced by the new engine's first."
  - Order: P600, ANALOG, FM6, PHASE, LOFI, SAMPLE, VOICE, TRIO, WHEEL, GRAIN, PHYS, NOISE, SLICE, DRUM (wrapping) (tracks:11). The names come from the device's INFO once connected (tracks:104).
  - Implementation: it selects the track if needed, sets global 20 (G_ENGSEL), then reselects the previous track (tracks:83-86).
- Sound name: the P600 place label ("n NAME") for a P600 track; otherwise the engine's preset name (read with Felucca cmd 10) (tracks:38-39, tracks:94-101).
- Sends DIST, CHORUS, DELAY, REVERB: small knobs, 0–127 shown as round(v × 100/127) % (tracks:20, tracks:43). The same ids as SOUND › FX SENDS (33–36) (tracks:7).
- PAN: small bipolar knob, −64…63, shown "L n" / "C" / "R n" (n = round(|v| × 100/64)) (tracks:21, tracks:43).
- Knob drag, wheel (±2) and double-click (→ 0, for PAN as well as for the sends) work (tracks:65-68). Values are sent with Felucca TRACK_PARAM (cmd 31) to that track (tracks:56-59).
- Fader (LEVEL): drag, 0–127, value shown in dB as on SOUND (OFF / −55.5 … +7.5 dB). Double-click resets to 104 (−4.0 dB). No wheel. It is sent with TRACK_MIX (cmd 28) while dragging and on release (tracks:21, tracks:30, tracks:45-47, tracks:69-74, tracks:60-63).
- MUTE: lit red when on; toggles (TRACK_MIX) (tracks:22, tracks:75, html:456).
- SOLO: lit yellow; one track at a time. It is the editor's own: it sends "mute" for every other track through TRACK_MIX (tracks:76, tracks:61). The solo state is not read back from the device.
- Red LED: lit when the track is armed for recording. Display only (tracks:23, tracks:50).
- SELECT: lit orange on the selected track. It does the same as the header TRACK button (tracks:23, tracks:77).

Opening the page (connected) reads TRACK (engine, preset, level, mute, armed), then pan and the 4 sends of each track, then the preset names (tracks:102-119).

---

### 5.8 PROJECTS
- PROJECTS (left): four rows, A B C D, in the SONG slot colours (projects:12-14).
  - Each row has the big letter, the status SAVED or EMPTY, and the buttons SAVE and LOAD. LOAD is dimmed when the slot is empty (projects:25-29).
  - Hint: "A PROJECT HOLDS THE FOUR TRACKS: THEIR SOUNDS, STEPS AND AUTOMATION, THE MIX AND THE SONG. / THE SONG PLAYS ITS SECTIONS FROM THESE SLOTS." (projects:15).
  - SAVE: needs the device. If the slot is used, it confirms `projover`: "Project %s holds a saved project: replace it with the music as it is now?". It sends Felucca PROJECT op 1 (slot), timeout 4 s, and shows `projsaved`: "Saved as project %s". Any error gives `projfail`: "The FM-1 could not save (stop the music first)." (projects:38-43).
  - LOAD: needs the device. Does nothing on an empty slot. Confirms `projload`: "Load project %s? The music as it is now is replaced." Then PROJECT op 0, clears "modified", reloads everything, and shows `projloaded`: "Project %s loaded" (projects:44-49).
- USER SOUNDS (right): 32 rows in two columns of 16. Each row shows the number, the engine name (grey), and the name or "—" when empty (projects:30-31, html:474-482).
  - Click selects a row (yellow). Double-click on a used row loads it (projects:35-36).
  - STORE THE TRACK'S SOUND: needs the device. If the row is used, it confirms `userover`: "USER %s holds %s: replace it?". It then prompts `username`: "The sound's name (12 letters at most):", pre-filled with the current name. The name is cleaned to printable ASCII, trimmed, upper case, max 12. It sends UP_STORE (cmd 19): non-zero rc gives `projfail`; success re-reads the list and shows `userstored`: "Stored as USER %s" (projects:51-61).
  - LOAD: dimmed on an empty row. Needs the device. If the sound is modified, it confirms `lose`. It sends UP_LOAD (cmd 20) to the selected track, reloads values and toasts the sound's name (projects:62-69).
  - ERASE (red): dimmed on an empty row. Needs the device. Confirms `usererase`: "Erase USER %s (%s)?". Sends UP_ERASE (cmd 21) and re-reads (projects:70-74).
- Opening the page (connected) reads the 4 project slots (PROJECT op 2) and the USER list (UP_LIST cmd 16, 2 × 16) (projects:77-95).

---

### 5.9 SAMPLES
Three columns, USR1, USR2, USR3, in pink (samples:12-23). The SAMPLE and SLICE engines play these slots (samples:2).

Each column, top to bottom:
- Status line: "NAME · n ZONE(S)" or "EMPTY", a fill bar, and "x / y KiB" (y = slot size from the device, 80 offline) (samples:15, samples:29-31).
- NAME: text input. Max 8 characters, forced to upper-case printable ASCII, placeholder "NAME" (samples:16, samples:75-77). It is filled automatically from the first file's name, without a trailing note name such as "_C4" (samples:53).
- Drop zone "DROP WAV FILES HERE / OR / CHOOSE FILES" (samples:17).
  - Drag-and-drop or the file picker (`.wav, audio/*`, multiple) (samples:70-74).
  - The zone is dimmed and inactive while busy (samples:43).
  - Files are decoded as WAV (PCM 8/16/24/32-bit or float, any channels, mixed to mono), or by the browser for other formats. They are resampled to 22050 Hz and normalised (sampleio:84-146, sampleio:277-293).
  - The root note comes from the file name (e.g. "piano_C4", "F#3"), else C4 (sampleio:188-194).
  - A file that cannot be read gives `smpdec`: "This file could not be read: %s".
  - At most 16 files; extra files are ignored without a message (samples:51).
- File list, one row per file (samples:34-37):
  - name;
  - root note input (editable, e.g. "C4", "F#3"; red if invalid or if two files share a root);
  - key range of the zone (e.g. "C-1–D4"; split automatically between neighbouring roots, sampleio:266-274);
  - length "n.nn s";
  - ▶ preview (plays the file as it will be stored, 22050 Hz) (samples:58-67);
  - ✕ remove (samples:78-82).
  - Root note entry accepts a MIDI number or a note name (sampleio:10-17). The field is upper-cased before parsing (samples:85), so a flat such as "Bb2" becomes "BB2" and is rejected; sharps work.
  - Empty list hint: "ONE ZONE PER FILE, PLAYED FROM ITS ROOT NOTE · 16 FILES AT MOST".
- Size line: "x / 79.5 KiB". Max data is 0x14000 − 512 = 81 408 bytes, at 4-bit IMA ADPCM, i.e. about 3.7 s at 22050 Hz (sampleio:26-27). It adds " · TOO LONG FOR THE SLOT" and/or " · TWO FILES ON ONE ROOT NOTE" in red when relevant (samples:38-40).
- Progress bar (samples:19).
- SEND TO USRn (samples:41, samples:101-123):
  - Dimmed while busy, with no files, too long, a duplicate root, or no name. The click handler does not check that state; it only needs the device.
  - It builds the slot (an error gives `smpfail`: "Sample not sent: %s"), then confirms `smpup`: "Send these files to USR%s? What it holds now is replaced."
  - Upload: SMP_BEGIN 11, SMP_WRITE 12 in 256-byte chunks with progress, SMP_END 13 with the header.
  - Success: `smpdone`: "Sent to USR%s"; the draft is cleared. Failure: `smpfail` with an English technical reason (e.g. "end rc 3 (data CRC)").
  - A duplicate root or an empty name does not block the send (only "too long" and 0 or more than 16 files make buildSlot fail: sampleio:209-210).
- ERASE (red) (samples:42, samples:124-131): dimmed while busy or when the slot is empty (not enforced on click). Needs the device. Confirms `smperase`: "Erase USR%s?". Sends SMP_ERASE 14, then shows `smperased`: "USR%s erased" (or `smpfail`).
- There is no trimming UI: `autoTrim` / `takeSample` trimming exists in guru-sampleio.js (sampleio:148-186) but files are taken whole (sampleio:291).
- Opening the page (connected) reads SMP_INFO 15 (samples:94-100, samples:132).

---

### 5.10 BACKUP
Two columns (backup:14-23).

- ON THE FM-1 (left):
  - Header: "CONNECT THE FM-1 TO SAVE IT" (offline), "SAVED AS IT IS NOW, IN ONE FILE" (connected, firmware can back up), or "THIS FIRMWARE CANNOT BE BACKED UP FROM HERE" (backup:31-33). The capability comes from INFO's trailer (link:70).
  - List of objects, each with an LED (lit if not empty), a name and a size in KiB or "EMPTY" (backup:25-29). Names (backup:7-9): CURRENT MUSIC, SETTINGS, PROJECT A, PROJECT B, PROJECT C, PROJECT D, USER SOUNDS 1–16, USER SOUNDS 17–32, FM6 PATCH BANK (OLD) (hidden when empty), USER SOUNDS' FM6 PATCHES, SAMPLE USR1, SAMPLE USR2, SAMPLE USR3, P600 PLACES, FM6 VOICE BANK, SLICE SLICES (in device order, backupio:12).
  - "TOTAL x KiB" and a progress bar.
  - SAVE A BACKUP TO THIS COMPUTER (backup:69-72): dimmed while busy, offline, or without the capability. It reads the whole device (BACKUP_LIST 65, GET 66 in 256-byte chunks) and downloads `Guru-600-backup-YYYY-MM-DD.json`, then shows `bkdone`: "Backup saved".
- FROM A FILE (right):
  - Header: "A FILE SAVED HERE, BY THE MAC APPLICATION OR THE INSTALLER" until a file is loaded. Then it shows "file name · YYYY-MM-DD · firmware string" (or "THE MAC APPLICATION" for a Mac-application export) (backup:37-38).
  - Drop zone "DROP A BACKUP FILE HERE / OR / CHOOSE A FILE" (`.json`) (backup:20, backup:80-92). The file is fully checked (format "felucca-backup" v1, every object's size, base64 and CRC, the sample headers) before it is accepted. A bad file gives `bkbad`: "Not a complete backup: %s" with an English reason (backupio:70-99).
  - List as on the left, or the hint "WHAT THE FILE HOLDS SHOWS HERE BEFORE IT IS RESTORED"; TOTAL; progress.
  - RESTORE IT ON THE FM-1 (red) (backup:42, backup:73-79): dimmed while busy, with no file, offline, or without the restore capability. It confirms `bkconfirm`: "Restore this backup on the FM-1? Its music, projects, USER sounds, samples and settings are replaced. Keep it connected." The confirmation is asked before the offline check, so offline the dialog appears and then the toast `offline`.
  - Restore order: every other object first, then SETTINGS, then CURRENT MUSIC last; samples go through SMP 11–14 (backupio:119-158). Then "modified" is cleared, everything is reloaded and `bkrestored` appears: "Backup restored".
- Both actions are refused while PLAY is lit, with `bkstop`: "Stop the music first." (backup:63). Errors give `bkfail`: "Backup stopped: %s" with an English device message. Possible messages: "Invalid archive object", "Archive data failed validation", "Stop playback first", "Flash write failed", "Start a fresh backup", "The device changed during backup. Try again while stopped." (backupio:53-55, backupio:113).
- Opening the page (connected, with the capability) reads the manifest (backup:93).

---

### 5.11 SETTINGS
Six boxes: DISPLAY, CONTROL, AUDIO, MIDI, SYSTEM, EDITOR (settings:23-25).

Display rule: a setting with up to 4 values whose names total at most 22 characters shows as buttons, right-aligned; anything else (and TUNE) shows as a ◀ field ▶ (settings:37-44). Button and field text is not upper-cased (html:529, html:531).

Connected, the list is replaced by the device's own (Felucca MENU_DESC 72, up to 64 items, each with its tab) (settings:91-107). Each change is sent with MENU_SET 73 (settings:57-68). Device replies:
- rc 1 gives `setno`: "This FM-1 does not have that setting."
- rc 3 gives `setram`: "Set, but the FM-1 could not keep it: it is lost at power-off."
- rc 4 gives `setlater`: "Set: the FM-1 keeps it once the music stops."

Offline list (settings:9-22), as name: values [default]:
- DISPLAY:
  - COLOR (field): GREY, GREEN, AMBER, ICE, VIOLET, ROSE, PAPER, HI-CON, NIGHT, MONO, P600 [P600]
  - STYLE: FLAT, LINE [FLAT]
  - LARGE: OFF, ON [OFF]
  - ANIM: ON, OFF, IDLE [ON]
  - LEDS (field): OFF, DIM LO, DIM HI, INV, INV LO, INV HI [DIM HI]
  - SCREEN OFF (field): NEVER, 5 MIN, 15 MIN, 30 MIN, 60 MIN [NEVER]
  - SCOPE: OUT, MIX [OUT]
- CONTROL:
  - HOLD: 0.3 s, 0.4 s, 0.5 s, 0.6 s [0.4 s]
  - KNOB ACCEL: OFF, ON
  - FX LATCH: OFF, ON
  - BPM LOCK: OFF, ON
  - SCALE LEDS: OFF, ON
  - STEP PREVIEW: OFF, ON
  - CHORD ENTRY: HOLD, ADD
  - SELECT: BPM, PAGE, MODW, VEL [BPM]
- AUDIO:
  - SPEAKER EQ: FLAT, LOWCUT, BASS+
  - USB LEVEL: MASTER, FIXED
  - CLICK: OFF, REC, ON
  - CLICK LEVEL: LOW, MID, HIGH [MID]
  - COUNT-IN: OFF, 1 BAR, 2 BARS
  - TUNE (field, −50 … +50, shown "+n ct", clamped) [0]. Changing it here also updates FX › MASTER › TUNE (settings:61).
- MIDI:
  - MIDI IN (field): CH1-4, SEL, CH5-8, CH9-12, CH13-16, TRACK [CH1-4]
  - T1 CHANNEL … T4 CHANNEL (fields): 1–16, OMNI, OFF [1, 2, 3, 4]
  - AUTO SELECT: OFF, ON
  - SCREEN WAKE: +MIDI, PANEL
- SYSTEM:
  - RESTORE LAST: ON, OFF
  - HELP: OFF, ON
  - 2ND CORE: OFF, ON (BETA)

Fields: arrows ±1, wrapping for lists; mouse wheel on the field (settings:79-88).

EDITOR box (settings:45-55):
- LIGHTING: LIT / FLAT. The same as the header bulb (localStorage `guru600-flat`).
- MESSAGES: AUTO / ENGLISH / FRANÇAIS. Stored in localStorage `guru600-lang`. Choosing one reloads the page on the SETTINGS tab (`?tab=settings`) (settings:72-76). AUTO means French if the browser language starts with "fr", else English (html:612-615).
- Hint: "THE EDITOR'S OWN, KEPT IN THIS BROWSER. THE OTHERS ARE THE FM-1'S MENU: SAVED IN IT AT ONCE."
- The header tooltip says "LIGHT / FLAT", while this row says "LIT / FLAT".

---

## 6. Messages (TX keys)

`%s` is replaced in order. Unknown language falls back to English (app:302).

### Connection (app:281-301)
| Key | English | French |
|---|---|---|
| offline | Connect the FM-1 first. | Branchez d'abord le FM-1. |
| noreply | The FM-1 does not answer. | Le FM-1 ne répond pas. |
| nomidi | This browser has no MIDI: use Chrome, Edge, Brave, Opera… | Ce navigateur n'a pas le MIDI : utilisez un navigateur compatible MIDI, Chrome, Edge, Brave, Opera… |
| denied | MIDI access was refused. | L'accès au MIDI a été refusé. |
| nodevice | No FM-1 found: connect it by USB, with the Guru-600 firmware. | Aucun FM-1 trouvé : branchez-le en USB, avec le firmware Guru-600. |
| oldfw | This FM-1 needs the Guru-600 firmware. | Ce FM-1 doit avoir le firmware Guru-600. |
| connected | FM-1 connected | FM-1 branché |
| disconnected | FM-1 disconnected | FM-1 débranché |

### SOUND (app:281-301)
| Key | English | French |
|---|---|---|
| lose | The changes to this sound are not saved. Load another sound anyway? | Les modifications de ce son ne sont pas enregistrées. Charger quand même un autre son ? |
| save | Save the current sound in place %s? The sound there now is replaced. | Enregistrer le son actuel à la place %s ? Le son qui s'y trouve est remplacé. |
| saved | Saved in place %s | Enregistré à la place %s |
| full | The memory of the places is full (55 sounds). | La mémoire des places est pleine (55 sons). |
| notp6 | This track does not play a P600 sound. | Cette piste ne joue pas un son P600. |
| orig | Bring back the original sound of place %s? | Rétablir le son d'origine de la place %s ? |
| origdone | Original sound back | Son d'origine rétabli |
| reset | Bring back the 255 original sounds? Every sound you saved or imported is erased. | Rétablir les 255 sons d'origine ? Tous les sons enregistrés ou importés sont effacés. |
| resetdone | The 255 original sounds are back | Les 255 sons d'origine sont rétablis |
| imp | Put this sound in place %s? The sound there now is replaced. | Mettre ce son à la place %s ? Le son qui s'y trouve est remplacé. |
| impnone | No Prophet-600 sound in this file. | Aucun son de Prophet-600 dans ce fichier. |
| impdone | Imported in place %s | Importé à la place %s |
| unsavedexp | The changes to this sound are not saved: the file will hold the sound as saved in place %s. Export anyway? | Les modifications de ce son ne sont pas enregistrées : le fichier contiendra le son tel qu'il est enregistré à la place %s. Exporter quand même ? |
| other (panel notice) | Track %s plays %s.<br>Choose a sound to switch it to P600. | La piste %s joue %s.<br>Choisissez un son pour la passer en P600. |

`lose` is also used by USER SOUNDS › LOAD (projects:65).

### SEQUENCER (seq:305-310)
| Key | English | French |
|---|---|---|
| chord4 | A step holds 4 notes at most. | Un pas tient 4 notes au plus. |
| seqclear | Clear the steps of this track? | Effacer les pas de cette piste ? |
| euclid (prompt) | EUCLID: hits, steps, rotation (e.g. 5 16 0) | EUCLID : coups, pas, décalage (par exemple 5 16 0) |
| euclidbad | EUCLID: hits from 0 to the steps, steps from 1 to 64. | EUCLID : des coups de 0 au nombre de pas, des pas de 1 à 64. |
| notools | The tools need the Guru-600 firmware of the FM-1. | Les outils demandent le firmware Guru-600 du FM-1. |
| toolnone | Nothing to do. | Rien à faire. |
| autoclr | Clear all the automation of this track? | Effacer toute l'automation de cette piste ? |

The tools' success toast is the button's own label (not translated) (seq:248).

### SONG (song:103-106)
| Key | English | French |
|---|---|---|
| songclr | Clear the whole song? | Effacer tout le morceau ? |
| songbad | The FM-1 refused these sections. | Le FM-1 a refusé ces sections. |
| songbusy | The FM-1 is busy: try again. | Le FM-1 est occupé : réessayez. |
| songslot | Slot %s is empty: save a pattern in it (PROJECTS) first. | L'emplacement %s est vide : enregistrez-y d'abord un motif (PROJECTS). |

### TRACKS (tracks:120-121)
| Key | English | French |
|---|---|---|
| engchg | Change the engine of track %s? Its sound is replaced by the new engine's first. | Changer le moteur de la piste %s ? Son son est remplacé par le premier du nouveau moteur. |

### PROJECTS (projects:96-101)
| Key | English | French |
|---|---|---|
| projover | Project %s holds a saved project: replace it with the music as it is now? | Le projet %s contient déjà un projet : le remplacer par la musique telle qu'elle est ? |
| projsaved | Saved as project %s | Enregistré comme projet %s |
| projfail | The FM-1 could not save (stop the music first). | Le FM-1 n'a pas pu enregistrer (arrêtez d'abord la musique). |
| projload | Load project %s? The music as it is now is replaced. | Charger le projet %s ? La musique en cours est remplacée. |
| projloaded | Project %s loaded | Projet %s chargé |
| userover | USER %s holds %s: replace it? | USER %s contient %s : le remplacer ? |
| username (prompt) | The sound's name (12 letters at most): | Le nom du son (12 lettres au plus) : |
| userstored | Stored as USER %s | Enregistré comme USER %s |
| usererase | Erase USER %s (%s)? | Effacer USER %s (%s) ? |

USER LOAD's success toast is the sound's name (projects:66).

### SAMPLES (samples:133-136)
| Key | English | French |
|---|---|---|
| smpdec | This file could not be read: %s | Ce fichier n'a pas pu être lu : %s |
| smpfail | Sample not sent: %s | Échantillon non envoyé : %s |
| smpup | Send these files to USR%s? What it holds now is replaced. | Envoyer ces fichiers dans USR%s ? Ce qu'il contient est remplacé. |
| smpdone | Sent to USR%s | Envoyé dans USR%s |
| smperase | Erase USR%s? | Effacer USR%s ? |
| smperased | USR%s erased | USR%s effacé |

`smpfail` is also used for erase failures (samples:129). The %s reason is always English.

### BACKUP (backup:94-100)
| Key | English | French |
|---|---|---|
| bkstop | Stop the music first. | Arrêtez d'abord la musique. |
| bkfail | Backup stopped: %s | Sauvegarde interrompue : %s |
| bkdone | Backup saved | Sauvegarde enregistrée |
| bkbad | Not a complete backup: %s | Ce n'est pas une sauvegarde complète : %s |
| bkconfirm | Restore this backup on the FM-1? Its music, projects, USER sounds, samples and settings are replaced. Keep it connected. | Restaurer cette sauvegarde sur le FM-1 ? Sa musique, ses projets, ses sons USER, ses échantillons et ses réglages sont remplacés. Gardez-le branché. |
| bkrestored | Backup restored | Sauvegarde restaurée |

`bkfail` is also used for restore failures. The %s reasons come from guru-backupio.js in English only (backupio:21, 36, 38, 42, 54, 57, 60, 63, 65, 74, 79, 81, 83, 86, 91, 97, 109, 113, 129, 132).

### SETTINGS (settings:109-112)
| Key | English | French |
|---|---|---|
| setno | This FM-1 does not have that setting. | Ce FM-1 n'a pas ce réglage. |
| setram | Set, but the FM-1 could not keep it: it is lost at power-off. | Réglé, mais le FM-1 n'a pas pu le garder : il sera perdu à l'extinction. |
| setlater | Set: the FM-1 keeps it once the music stops. | Réglé : le FM-1 le garde dès que la musique s'arrête. |
