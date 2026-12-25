# HEXENKESSEL – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.1
- In D4WN: patterns BEAT can't show (triplets, a speed of their own, random steps) are safe now. BEAT could take one for an empty pattern and write over it <!-- no-announce -->
- In D4WN: every clip in BEAT can get a pattern of its own. The factory patterns counted as used, so there was hardly one left. Those you changed, play or have in the song stay as they are <!-- no-announce -->

## 2.0
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner one picture is stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.9
- UNDO and REDO in the top bar, for steps, song and kit (Ctrl/Cmd + Z, with Shift to go forward). <!-- no-announce -->
- In D4WN, BEAT shows the pattern and plays your song: the machine adds its accents, ratchets, odds, locks, shift and shuffle. <!-- no-announce -->
- Fix: a note that came just while you edited the pattern is played, not lost. <!-- no-announce -->

## 1.8
- The toggle switches are rebuilt as real 3D models: up, down and middle now read at a glance. <!-- no-announce -->

## 1.7
- Fix: TAP and the tempo work while your DAW is stopped (or HOST is off); while it plays, the DAW's tempo counts. <!-- no-announce -->
- Fix: tempo and swing in SEQ and the DATA wheel answer the right click with the DAW's menu (MIDI learn, automation), and write one clean automation move. <!-- no-announce -->

## 1.6
- Fix: with a DAW's clock every step now plays exactly once - at some buffer sizes and tempos steps came twice or not at all, also when the DAW loops. <!-- no-announce -->
- Fix: SONG goes on while the DAW loops a bar - it got stuck on one pattern. <!-- no-announce -->
- Fix: editing a pattern while it plays no longer swallows a step or restarts the song. <!-- no-announce -->

## 1.5
- SEQ: the step you set shows in the STEP panel at the bottom right (drag a field up/down); right click still holds it for locks. <!-- no-announce -->
- A step switched off keeps its locks; switch it on again and they are back (CLEAR still wipes).
- SEQ: the tempo next to SWING (drag it, double click for 120); bigger type.

## 1.4
- SEQ: click a step and swipe sideways to paint the row - on, or off when the first step was set. A whole row is cleared in one move. <!-- no-announce -->

## 1.3
- The save window closes after SAVE: it no longer stays on screen

## 1.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.8
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.7.8
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.7.7
- Fix: the DATA encoder takes clicks only on the wheel itself, no more on the buttons next to it. <!-- no-announce -->

## 0.7.6
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.7.5
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->

## 0.7.4
- The STUDIO button is now SEQ (the step sequencer view); the plugin opens again in the view it was left in
- SWTD Link: in the D4WN DAW the step rack names its lanes after the ten instruments, locks their own knobs per lane and switches the machine to DAW mode <!-- no-announce -->

## 0.7.3
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.7.2
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.7.1
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.7.0
- New STUDIO view (the STUDIO key in the top bar), the same as in HERZRASEN: all ten tracks as rows of steps with accents, ratchets, odds and micro timing, mute, solo and a meter per track, a track's length dragged at its end, the bank's patterns as tiles, a pads view, the swing
- Parameter locks: right-click a step to hold it, then every knob and switch of its voice (the strip, the rest under MORE) sets that step's own value - played by that hit only
- A lock lane under the grid draws one knob over the steps like automation; paint it with the mouse, right button to erase
- The held step's accent, ratchets, odds and micro timing as fields; COPY / PASTE / CLEAR for the pattern
- Locks are saved with the project and go along when the pattern is dragged out as WAV

## 0.6.6
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.6.5
- Fix: OUTS SPLIT now really sends each drum to its own output - the separate outputs were silent in every DAW (only the main 1-2 played)

## 0.6.4
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.6.3
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.6.2
- PAN is easier to reach: hold the computer's Shift key while turning a LEVEL knob to pan that voice (the round SHIFT key on the panel still works too).

## 0.6.1
New: PAN for every voice. Press SHIFT and the LEVEL knobs turn into PAN knobs (their legends read PAN) until you press SHIFT again; in the DAW as "<voice> Pan", automatable. The defaults are the stereo picture the machine always had, so your projects sound as before

## 0.6.0
 New: individual outputs - every drum has its own stereo output (switch it on in your DAW). OUTS in the top bar: MIX keeps every drum in the main mix too, SPLIT plays a drum with its own output only there. (Thanks Manu Mistral for the idea!)
- New: MIDI notes follow the General MIDI drum map (Kick 36, Snare 38, Clap 39, Closed Hat 42, Open Hat 46, Crash 49, Ride 51 ...), so pad controllers and drum racks play the right drums right away. MIDI in the top bar switches back to the old map 36-45; older projects keep it.
- New: MODE DAWLESS / DAW in the top bar. DAWLESS: the sequencer plays (as before). DAW: the sequencer stays quiet and your DAW plays the drums by MIDI notes. (Thanks Mywpmusic for the idea!)

## 0.5.11
- New: Cmd/Ctrl-click a knob and type its value (Enter sets it, Esc or a click elsewhere cancels).

## 0.5.10
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.5.9
- No more crackle when turning a LEVEL knob (by mouse, MIDI controller or the phone remote): the levels and the master's drive and compressor amounts now glide smoothly to their new value

## 0.5.8
- The CRASH / RIDE and CLOSED / OPEN buttons in the name bar now pick their voice when you click the name itself (before, only the yellow below reacted)

## 0.5.7
- HATS and CYMBALS: a button for each of their two voices in the name bar (CLOSED / OPEN, CRASH / RIDE) - click one to pick that voice for the steps; the magnifier between them zooms the section

## 0.5.6
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 0.5.5
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)

## 0.5.4
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 0.5.3
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 0.5.2
- Own names on the panel: KICK A, KICK B, KESSEL, SNARE, CLAP, RIM, HATS, CYMBALS, MASTER; the knobs say TUNE, SWEEP TIME / DEPTH, OSC 1 / 2, BODY DECAY, NOISE TONE, BODY / WIRES, ENV DECAY / AMOUNT, WAVE (they do what they did; projects and automation are unchanged)
- The tooltips follow the new names and know the hats' PITCH and the DJ FILTER

## 0.5.1
- START / STOP, REC and TAP TEMPO sit centred in their frame

## 0.5.0
- A new panel layout, its own: a big main knob for each voice, the knobs of each section staggered with more room between them, and all the LEVEL knobs in a mixer strip below the sections (VOLUME with them); the window is a little taller
- The 16 steps are backlit keys now: frosted acrylic in a dark metal bezel, glowing amber
- The function keys: round, dark, with a red LED - in two staggered rows at the left, and each of the others straight above a step, four over four
- New: PITCH for the hihats - the metal an octave down or up
- New: DJ FILTER in the master strip - turn left for a low pass, right for a high pass, the middle leaves the sound alone

## 0.4.2
- Larger print on the panel, the small print most of all: easier to read, also on a 1080p screen.
- Fix: the hint "click a section's name to zoom in" no longer sits under the ? key.

## 0.4.1
<!-- no-announce -->
- Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 0.4.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 0.3.1
- The sound, a good step more analog: every voice has its own component tolerances (tune, decay, level), no two hits are quite alike (a few cents, a hair of length and loudness), and the oscillators drift slowly as the circuit "warms up"
- Free-running oscillators: the MACHINE's second oscillator and the hats' six squares meet each hit at another phase; the hats' squares are each a little off-tune and never a perfect 50 % square
- The clap's four hands never hit with the same spacing twice
- The filters round off their resonance as analog (OTA) filters do; every voice ends in a warm, slightly asymmetric VCA stage with the faint hiss that leaks through it while it plays
- An analog summing bus: a touch of saturation and a soft top-end roll-off

## 0.3.0
New: drag the pattern into your DAW. In the top bar are two keys, WAV and MIDI: grab one and drop it on a track. WAV is the pattern as you hear it (your sounds, knobs, mutes and tempo), exactly one pattern long and seamless when looped; MIDI is its notes (the MIDI notes the voices play on, 36..45; accents at full velocity)
The dragged files are kept in your Music folder under HEXENKESSEL/Drags

## 0.2.1
- Resizing the window and the section zoom are smooth now: while the window moves, the panel's pictures are only stretched, and they are made sharp again the moment it rests - using all of the computer's cores (before, every frame of a resize or zoom redrew the whole panel pixel by pixel and the window stuttered)
- Closing FL Studio (or any host) with HEXENKESSEL loaded no longer hangs: the fonts and pictures are let go when the last window closes, not when the host unloads the plugin

## 0.2.0
New: PHONE REMOTE. Click PHONE in the top bar, switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets START / STOP, the pattern, ROLL (held), Swing, Accent, a mute for every instrument, the ten levels, the master section and the kits - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 0.1.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 0.1.1
- New toggle switches, photo-real: hex nut with turning marks, threaded bushing, polished chrome lever with a rounded head, a soft shadow - and a fifth larger
- Hihats and cymbals: with the closed or open hat (crash or ride) selected, the section shows both voices' names, the selected one lit (the mark covered half the name)

## 0.1.0
The first release. A 10-voice analog-style drum machine after the Erica Synths × Hexinverter HexDrums:
- Bass Drum 1 (VCO kick: sine/square, sub, pitch envelope, click - from disco tom to gabber), BD 2 (twin-T kick), Machine (two membranes, noise, drones), Snare Drum, Clap (shift-register noise, its own reverb), Rimshot/Claves (filter with modulation), Hihats (fade / exclusive / independent), Crash and Ride (10 sample sets, made from scratch)
- The master section: stereo compressor (gain, blend, threshold, ratio, response, GR LED), master drive with blend, volume
- The sequencer: 256 patterns, per track length, scale, direction and shuffle, master length; per step accent, ratchets 1-8, odds, microtiming; global accent, roll, mute/solo, tap and record, song mode with repeats; in sync with your DAW or on its own clock
- 13 factory kits and your own (SAVE), the kit bar with back / next and the list, size A- / A+; the window keeps its size after closing
- The section zoom: click a section's name, it comes up big and sharp; X or ESC goes back
- The panel in ochre yellow and night blue: the sound field yellow with black print, around it night blue with yellow print; black-stained wooden cheeks, worn knobs, toggle switches, mechanical keys with LEDs, a 7-segment display
- MIDI notes 36-45, right-click any knob or switch for MIDI learn
- VST3 for Windows, VST3/AU/Standalone for the Mac, VST3/LV2/Standalone for Linux
