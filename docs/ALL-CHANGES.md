# Everything we changed: the full history, from the first custom build to build 107

This is the one page that lists every change in this fork, oldest to newest, with the settings keys, footswitch action
numbers and MIDI numbers that a Manager would need to mirror. It was written for the maintainer (JackMechem), who can use
all of it, part of it, or none of it.

- Fork: github.com/guitarplayer1969/open-stomp-firmware, branch `custom-build-100` (latest build: 107).
- Owner: Michael Hallerbach. The code was written with Claude (Anthropic) as the coding assistant, so the commits are
  authored "Claude". Michael chose every behaviour and runs the builds on his own pedal (a Dual Stomp Lite).
- Licence: GPL-3.0-only, like the rest of the project. All new sound code is written from scratch (nothing copied from SORAN,
  Strymon or Line 6).
- Build numbers: ours never match the project's. They are listed below because two lines of builds overlap.

## How well it is tested

- Desktop checks and the emulator suites (`tests/run_all.sh build`, including `tests/emu_flash.py`) pass for builds 101 to
  107, except `fxdsp_check` and `modfx_check`. Those two stop in `sandbox_init` under the QEMU 8.2.2 we had; stock 1.1.1
  built here fails `modfx_check` the same way, so it is the test setup, not our changes. (`fxdsp_check` was not run
  separately on stock.) `stompflash check` needs the pedal's own flash backup, so it was not run.
- On a real pedal: build 100 loads and runs and has had days of use. Michael also tried the drum machine from build 102 and
  reports it works. **Builds 101 to 107 are not confirmed on a real pedal for each new row and action**, in particular the
  copy actions (build 105) and the subdivision range (build 105 to 107). The Bluetooth page showed "Ready, not connected, 4
  errors" before any connection was tried; our changes do not touch the Bluetooth code and we have not compared it with stock.

## The builds, in order

| Line | Builds | Based on | What it is |
|---|---|---|---|
| 1 | 87 to 95 | Open Stomp 1.0.1 (build 72) | Branch `custom-drives-cloud-delays`: our drives, delays and reverbs built into the firmware, plus the footswitch, scene, tempo and Home changes |
| 2 | 83 | 1.1.0-beta.1 (build 82) | Branch `custom-qol-on-beta1`: the footswitch, scene, tempo and Home changes without our effects built in; our effects as separate modules (see "Effects") |
| 3 | 94 to 98 | 1.1.0 (build 92) | The same on the stable 1.1.0; build 95 adds the per-scene level, builds 96 to 98 are tempo fixes |
| 4 | 100 to 107 | 1.1.1 (build 95) | Branch `custom-build-100` (this one) |

The line 1 and line 2 numbers overlap (87 to 95 and 83 are not in date order). That is why our numbers start at 100 from
1.1.1 on: they never show the same number as a project build.

The older notes are kept in `CUSTOM-CHANGES.md` on each branch. This page is the combined version.

## 1. Footswitches

All of this is on the pedal in Settings > Footswitches, and on the Preset page for the per-preset versions.

**Long presses (build 83).** In Stomp mode each side can have an action on a long press, with a Long Press Time of 0.5,
0.75, 1 or 1.5 s. Keys: `fs_hold_left`, `fs_hold_right` (0 to FS_LAST + 1; 0 is Nothing), `fs_press_time` (0 to 3).

**Per-preset footswitch settings (build 83, moved to the Preset page in build 101).** A preset can use its own footswitch
settings instead of the global ones: Switches For (Global or This preset), Starts In (Presets, Scenes, Stomp, Looper or
Keep current mode), and its own left, right and long-press actions. Preset keys: `pfs_on` (0 or 1), `pfs_mode` (0 to 4),
`pfs_l`, `pfs_r` (0 to 40), `pfs_hl`, `pfs_hr` (0 to 41). On Settings > Footswitches the four action rows are dimmed
while the preset has its own, and on the Preset page they are dimmed while it uses the global ones.

**Preset range (build 83).** Next and previous preset stay between a first and a last preset. Keys `fs_pre_lo`,
`fs_pre_hi` (1 to the preset count). The project's own **Wrap around** row (`fs_wrap`, 0 or 1; it decides whether the
preset footswitches wrap from the last preset to the first) is now named **Presets: Wraparound** and sits before
**Presets: First** and **Presets: Last** (builds 106 and 107). Same key, new name and place.

**Scenes Used (build 83).** Next and previous scene cycle over 1 to 4 scenes and the unused scenes are dimmed on Home.
Preset key `scenes_used` (1 to 4).

**New footswitch actions.** The numbers below are the values stored in the action keys. The numbers up to 18 are the
project's own; ours start at 19.

| Number | Action | Build |
|---|---|---|
| 0, 1 | Previous preset, Next preset | project |
| 2 to 9 | Block on / off (8 blocks) | project |
| 10 | Tap tempo | project |
| 11, 12 | Previous scene, Next scene | project |
| 13 to 16 | Scene 1 to 4 | project |
| 17, 18 | Looper A (record / play / overdub), Looper B (stop / play) | project |
| 19 | Delay: next subdivision | 83 |
| 20 | Tuner | 101 |
| 21 | Drums: start / stop | 102 |
| 22 | Home page | 102 |
| 23 to 31 | On / off for the extra copies in a Free chain, in this order: OD/FX 2, OD/FX 3, EQ 2, EQ 3, Mod 2, Mod 3, Delay 2, Delay 3, Reverb 2 | 105 |

The action keys `fs_left` and `fs_right` now go up to 31 (before, up to 18); `fs_hold_left` and `fs_hold_right` up to 32;
`fs_both_tap` and `fs_both_hold` up to 34 (before, 0 to 2). **Tap both and Hold both take every action**, after their old
Next mode, Tuner and Nothing; a Looper action there acts as if the left footswitch was pressed. They are global only.

- **Copies (build 105).** The label is the name shown on Home, for example "Delay 2 on/off". A copy that is not in the
  preset's chain does nothing and shows "Delay 2: not in chain". The light follows the copy. The first copy of each kind is
  still the old action (OD/FX is 3 and so on). MIDI needs nothing new: the assignable MIDI CC map can learn a copy's On / Off.
- **Subdivision Cycle (builds 105 to 107).** The Delay: next subdivision action steps through 1/4, 1/8 dot, 1/8, 1/8 trip,
  1/16 in that order, from a first to a last note, then back to the first. Settings > Footswitches > **Subdivision Cycle:
  Start** and **Subdivision Cycle: End** (keys `fs_sub_lo`, `fs_sub_hi`, 0 to 4; default 1/4 to 1/16, as before). The range is
  global; whether a preset uses the action is still the action assignment (global or per preset). A note outside the range
  goes to the first on the next press.
- **Footswitch bar text (build 101).** Delay next subdivision shows "Delay" and the next note (for example "Delay 1/8
  trip") under the footswitch arrow, and Tuner shows "Tuner".
- A long hold of the knob can still open the list on a dimmed row (a press cannot). Not fixed.

## 2. MIDI

- Two new fixed CCs (build 102): **75** starts the drums at 64 and up and stops them below; **76** goes straight to Home
  at 64 and up. Both are free in this firmware and in the stock SORAN map.
- No other change. Every new key can be a target in the assignable MIDI CC map except `cab_len`, `pfs_*` and `ptempo_*`
  (line 1 builds).

## 3. Tempo and scenes

- **Per-preset tempo (build 83).** Preset page > Tempo: 39 is "Not set" (the tempo carries over), 40 to 240 is a BPM. Loading
  the preset sets the tempo first; the project's Delay Sync then sets the delays that are on Tempo (a delay on Own keeps
  its time). Preset keys `ptempo_on` (0 or 1) and `ptempo_bpm` (39 to 240). Taps and the MIDI clock move only the live tempo;
  the preset's own tempo changes only when it is edited (build 98; before that a tap overwrote it).
- **Exact preset tempo (build 97).** A tempo typed on the Preset page now takes effect exactly (before, it was ignored when
  the live tempo was within 1 BPM). Beat to BPM is rounded the same way everywhere.
- **A scene switch recomputes the delays on Tempo at once (build 96).** The splash shows the right times; no scene needs its
  own tap.
- **Per-scene level (build 95 on the 1.1.0 line, with the project's Mixer).** Settings > Mixer > This scene, -12 to +12 dB in 0.5 dB steps, saved
  with each scene and added to the project's This preset volume; it glides. Scene key `scn_lvl` (-12 to 12; 0 when missing).
- **One splash for tap tempo and scene change.** The BPM big, "BPM - SCENE n" under it, a line per delay (type, note, ms).
  Settings key `scene_splash` is the switch for the scene number splash.

## 4. Home screen and display

- The preset number is in the top left corner, small and grey (build 104); the name has the whole line.
- Every tile label is the same size and in capitals (build 104); the preset name does not change size when the preset
  becomes edited (build 103).
- Unused scenes are dimmed and the active scene is a larger yellow box.
- **Overload shed order:** Gate, EQ and Mod together first, then Reverb, then Delay, then OD/FX. The Amp and Cab are never shed.

## 5. Effects (separate modules, not part of the firmware image)

`firmware/sdk/mh/` holds the effects Michael wrote with the effect SDK. They are `.osfx` modules with ids that start with
`mh.` and the author "Michael H.". The project's own `open-stomp-effects` library already has a similar set; where an effect
there is lighter or better, it is the better choice and ours can be dropped.

- **Drives and preamps (13):** DS1, TS9, BD2, Klone, Ratt2, Muff, Boost, Timmy, Studio Pre, Bass DI, Acoustic Pre, JFET Boost,
  Ross Comp.
- **Delays (5):** Analog (with Modulation and Smear), Digital with Smear, Reverse with Smear, Vintage digital, Ice (the repeats
  are pitch-shifted and the shift stacks).
- **Reverbs (6):** Cloud, and Hall, Plate, Room, Shimmer and Spring with low-cut and high-cut.
- **HX One style favourites:** 13 drives (808 Push, Ampeg Scrambler, EP Boost, Industrial Fuzz, Klon, KoT Red, KoT Yellow,
  KWB, Nobels ODR-1, Obsidian 7000, Plumes, Rat, TS808 WT), 3 compressors (Dlx Comp Subtle, LA Studio Comp, Red Squeeze), 2
  delays (Dual Delay, Vintage Dig 18D), 2 modulation (Chorus L6 ST, Trem ST), 2 reverbs (Glitz Cloud, Plate Basic) and 5
  pitch effects (Dual Pitch POG, Pitch Up Subtle, Poly Pitch Up, Poly Whammy, Poly Whammy 5).
- **Pitch effects are on hold.** They use the current `os::Shifter`, whose splices waver at about 24 Hz an octave down and
  about 47 Hz an octave up. We are waiting for the engine work in the maintainer's own pitch issues before doing more.

The first versions of the drives, delays and reverbs (line 1, builds 87 to 95) were built into the firmware: the Drive block
became DRV/COMP with 23 types, Delay got types 5 and 6 and Reverb type 5. When the project added installable modules
(1.1.0-beta.1) they were rebuilt as modules and the built-in types were dropped; nothing built in remains in line 2 to 4.

## 6. Things in line 1 that did not come across

Not in builds 100 to 107: block output levels, Reverb Freeze (a momentary footswitch
action and MIDI target, builds 93 to 95), the Cab Length row (the project has its own in 1.1.0), our output meter with a CLIP
flash, the drive, delay and reverb types built into the firmware, and the browser-simulator notes. They are on the
`custom-drives-cloud-delays` branch if they are wanted.

## 7. What was taken out so it fits

The effect-module area needs 48 KB of the processor's fast code memory and our changes use most of the rest. To fit:

- The `crashtest` USB command (a developer command for testing the crash screens) is left out. The Tiny Stomp crash-screen fix is in.
- The per-block level meters (Home tiles, block pages, Mixer faders) and the status line's `lvb=` part are left out; the
  overall meter and `lv=` stay.
- The drum machine file is built for size (-Os instead of -O3) to make room, about 870 bytes. Its processor use was not
  measured separately; Michael saw no change in the DSP percentage with the drums on or off.

Space left in the module-code area, measured on our build machine with the symbols `__modcode_start` and `__modcode_end`:
704 bytes in builds 105 to 107 (960 before the copy actions, so they cost 256). Stock 1.1.1 measures 2,496 spare there.
On the maintainer's compiler the numbers may differ; our estimate is about 576, and it is only an estimate.

## 8. What the Manager would need

Taken from the code against stock 1.1.1 (`firmware/apps/v7-ui/main.c`). The Manager's `fwParams.ts` was not read, so
how it treats an unknown key is a guess to be checked.

**New settings keys** (Settings, global):

| Key | Row on the pedal | Range |
|---|---|---|
| `fs_hold_left`, `fs_hold_right` | Long-press actions | 0 to 32 |
| `fs_press_time` | Long Press Time | 0 to 3 |
| `fs_pre_lo`, `fs_pre_hi` | Presets: First, Presets: Last | 1 to the preset count |
| `fs_sub_lo`, `fs_sub_hi` | Subdivision Cycle: Start, End | 0 to 4 |
| `scene_splash` | Scene splash | 0 or 1 |

**Existing keys with a longer range or list:** `fs_left`, `fs_right` (0 to 31), `fs_both_tap`, `fs_both_hold` (0 to 34).
`fs_wrap` is unchanged but renamed on the pedal.

**New preset keys:** `pfs_on`, `pfs_mode`, `pfs_l`, `pfs_r`, `pfs_hl`, `pfs_hr`, `ptempo_on`, `ptempo_bpm`, `scenes_used`.
**New scene key:** `scn_lvl` (-12 to 12).

**New list entries** (the action lists): Delay: next subdivision (19), Tuner (20), Drums: start / stop (21), Home page (22),
and nine copy actions (23 to 31).

**No Manager change** for the Home screen changes, the splash, the overload order, the preset-number placement and MIDI CCs
75 and 76 (unless the Manager lists the fixed CCs).

## 9. Open items

- Whether the thin level meter should be thicker is undecided.
- The scene boxes on Home show when an action is at or above Previous scene, which now includes the new actions. Not changed.
- Later ideas, not started: tremolo tempo sync, converting MIDI drum files into the built-in patterns, polyphonic pitch effects.
