# HEXENKESSEL

A 10-voice analog-style drum machine in the manner of the Erica Synths × Hexinverter **HexDrums**, as a **VST3** for
Windows, the Mac and Linux, an **AU** for the Mac, an **LV2** for Linux and a **standalone app**. By **swtdr34mz**.

Unofficial: not made, endorsed or supported by Erica Synths or Hexinverter. Its own sounds, cymbals and patterns.

![HEXENKESSEL](docs/panel.png)

## Download

[Releases](https://github.com/swtdr34mz-afk/HEXENKESSEL/releases/latest): `HEXENKESSEL-<version>-Windows.zip` (the
VST3), `HEXENKESSEL-<version>-macOS.zip` (VST3, AU, app), `HEXENKESSEL-<version>-Linux.tar.gz` (VST3, LV2, app).

**Windows:** the folder `HEXENKESSEL.vst3` into `C:\Program Files\Common Files\VST3\`.
**Mac:** `HEXENKESSEL.vst3` into `~/Library/Audio/Plug-Ins/VST3/`, the `.component` into `~/Library/Audio/Plug-Ins/Components/`, then once in Terminal: `xattr -cr ~/Library/Audio/Plug-Ins/VST3/HEXENKESSEL.vst3 ~/Library/Audio/Plug-Ins/Components/HEXENKESSEL.component`.
**Linux:** the `.vst3` into `~/.vst3/`, the `.lv2` into `~/.lv2/`.

Join the Discord for bugs and wishes. Support: [ko-fi.com/swtdr34mz](https://ko-fi.com/swtdr34mz)

## The voices

| Voice | Controls |
|---|---|
| Bass Drum 1 (VCO kick) | Pitch, Pitch Decay, Decay Amt, Decay, Click, Sub, Sine/Square, Level |
| BD 2 (twin-T kick) | Pitch, Decay, Tone, Level |
| Machine (membrane + noise) | Membrane Pitch, Detune, Membrane 1 / 2, Pitch Decay, Decay Amt, Membrane Decay (drones at the top), Click, Noise Pitch, Noise Decay, Noise Level, Level |
| Snare Drum | Shell Pitch, Decay, HP/BP, Resonance (low/mid/up), Cutoff, Tone, Shell/Snappy, Level |
| Clap (shift-register noise) | Pitch (low: grainy, 8-bit), Sustain, Reverb Decay, Reverb off/top/bottom, Cutoff, BP/HP, Level |
| Rimshot / Claves | Pitch, Hi/Low/Clv, Mod Decay, Cutoff, Resonance, LP/HP/BP, Filter Mod (±), Level |
| Hihats (closed + open) | Decay, Cutoff, Filter on/off, Mode fade/exclusive/independent, OH Level, CH Level |
| Cymbals (crash + ride) | Crash/Ride Pitch, Crash/Ride Decay, Select (10 sets), Ride Loop, CR Level, RD Level |

The cymbals are samples, as on the HexDrums - ten sets of crash and ride, made from scratch for HEXENKESSEL (no
recordings of anyone's cymbals). Their pitch is the playback rate, drop-sample: low settings get crunchy.

**Master:** the stereo compressor (Gain - make-up up to +40 dB, Blend - dry to fully compressed, Threshold, Ratio,
Response fast/med/slow, the GR LED), Master Drive with its own Blend, Volume.

## MIDI

Notes 36 ... 45 in the panel's order: BD1 36, BD2 37, Machine 38, Snare 39, Clap 40, Rimshot 41, Closed Hat 42,
Open Hat 43, Crash 44, Ride 45. Velocity 100 and up plays the accent. A right click on any knob or switch opens the

- **Tooltips:** hold the mouse over a control: its name and one line on what it does. The **?** opens the manual and switches the tooltips off and on (for all swtdr34mz plugins).
DAW's menu for it (MIDI learn, automation).

## The sequencer

256 patterns (16 banks of 16), up to 64 steps. Each track its own **length** (LAST), **scale** (1/8 ... 4 times the
speed), **direction** (FWD, BWD, PP, PP2, RND) and **shuffle**; the **master length** (SHIFT + LAST, M1 ... M64)
after which every track starts again. Each step its own **accent**, **ratchets** (1 ... 8), **odds** (1/8 ... 7/8 of
the passes, or 10 / 25 / 50 / 75 / 90 %) and **microtiming** (up to half a step early or late). The global accent
(SHIFT + ACCENT). **Roll** (1/8, 1/16, 1/32), mute, solo, tap and record, and **song mode** (up to 16 parts, each
played up to 9 times, looping or stopping at the end). It runs on the DAW's transport; with the DAW stopped, and in
the standalone app, on its own clock (START / STOP). Bank 1 has 16 factory patterns.

## Kits

The bar above the panel: **◀ ▶** step through the kits, a click on the kit's name lists them all, **SAVE** keeps the
sound as your own kit (in `Documents/HEXENKESSEL/Kits`, as `.hexkit` files), **A- / A+** make the window smaller or
larger (it keeps its size, also after closing). 13 factory kits - HEXENKESSEL, BLACK FOREST TECHNO, GABBERHEXE,
ACHT NULL ACHT, NEUN NULL NEUN, INDUSTRIE RUSS, MINIMAL NEBEL, ELECTRO RABE, KROETEN LOFI, DUB HOEHLE, DRONE SPUK,
BESEN BREAKS, ZAP ZAUBER. A kit is the sound only: the patterns stay. The DAW sees the kits as its programs.

## Section zoom

A click on a section's name (a magnifier shows under the mouse) brings it up as large as the window allows, sharp and
playable; the X, ESC or a click beside it goes back.

## The panel

Click into a section's free space to pick its voice (or SHIFT + key 1 ... 10); the keys then edit its steps on the BAR shown.
A function button lights up while it is active, the keys then do its job: LAST, SCALE, DIR, SHUFFLE pick with a key;
ACCENT / RATCHET / ODDS / MICRO: a click on a step steps its value (SHIFT first: back), DATA sets it; MUTE, SOLO and
ROLL use keys 1 ... 10 (ROLL's rate: 14 ... 16); PATTERN, BANK and SONG pick patterns; TAP plays the voices with the
keys. RELOAD brings back the pattern as last written, SHIFT + RELOAD writes it. DATA turns the tempo otherwise.

## Drag the pattern into your DAW

In the top bar are two keys, **WAV** and **MIDI**. Grab one and drop it on a track (or the desktop): WAV is the chosen
pattern as you hear it - your sounds, knobs, mutes and the tempo - exactly one pattern long and seamless when it
loops (the tails at its end ring on into its start); MIDI is its notes (the MIDI notes the voices play on, 36..45; accents at full velocity). Each drag is a new file in your
Music folder, under HEXENKESSEL/Drags.

## Phone remote

**PHONE** (top bar, beside SIZE): switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets
START / STOP, the pattern, ROLL 1/8 - 1/32 (held; it rolls the instruments picked for ROLL on the panel), Swing,
Accent, a mute for every instrument, the ten levels, the master section and the kits (< >). No pads to play on the
phone: the Wi-Fi is not tight enough for that. Nothing to install; *New link* makes old codes stop working.
**EDIT** on the phone makes it your own page: hide controls, add any other control of the plugin, move and rename them, pick knob / fader / list and make your own tabs (saved on this computer; **DEFAULT** brings the original back).

## Building

```
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
```

JUCE 8 comes from GitHub. The engine's tests and the demo, without JUCE:
`cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`.

License: MPL-2.0.
