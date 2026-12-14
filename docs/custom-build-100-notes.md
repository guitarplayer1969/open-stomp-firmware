# Custom build 100: notes for the maintainer

This page describes a personal fork of Open Stomp 1.1.1 (build 95), written so the maintainer can see what it changes,
what each change would need from the Manager, and what it costs. Nothing here is a request. Take any of it, part of
it, or none of it.

- Fork: github.com/guitarplayer1969/open-stomp-firmware, branch `custom-build-100` (on top of `main` at "Guide: simpler update-mode steps (#39)").
- Owner: Michael Hallerbach. The code was written with Claude (Anthropic) as the coding assistant, which is also why
  the commits are authored "Claude". Michael ran the builds on his own pedal (a Soran Dual Stomp Lite) and chose
  every behaviour. GPL-3.0, like the rest of the project.
- Build numbers start at 100 so they never collide with the project's. The build shows in Settings > Info > Firmware.

## How well it is tested

- `tests/run_all.sh build` passes, except `fxdsp_check` and `modfx_check`, which need `qemu-system-arm` (not available on
  the build machine, so they did not run). `stompflash check` was not run.
- The emulator tests in `tests/emu_flash.py` cover the scene level, the preset tempo (typed and tapped) and the
  scene-switch delay times.
- Michael has loaded build 100 on a real pedal and reports it loads and runs. It has had days of use, not a long
  soak. The Bluetooth page showed "Ready, not connected, 4 errors" before any connection was tried; our changes do
  not touch Bluetooth and we have not compared it with stock.

## What it adds, and what each would need from the Manager

The Manager's source is not in this repository, so the "Manager" column is from `docs/dev/architecture.md` ("add the
setting to the Manager's `app/src/fwParams.ts`"). We have not seen that file and do not know how the Manager's preset
editor treats keys it does not know, so please read that column as a guess to be checked.

| Feature | On the pedal | Keys (see `skeys[]` / `keys[]` in `main.c`) | Manager would need |
|---|---|---|---|
| Per-scene level | Settings > Mixer > This scene, -12 to +12 dB in 0.5 dB steps; saved with each scene and added to This preset; changes glide | scene key `scn_lvl` (-12 to 12) | a "This scene" row on the Mixer page (scene-scoped, 0 dB when missing) |
| Per-preset tempo | Preset page > Tempo (39 = "Not set", 40 to 240 BPM). Loading the preset sets the live tempo. Taps and the MIDI clock move only the live tempo; the preset's own tempo changes only when edited here | preset keys `ptempo_on`, `ptempo_bpm` (shared by all scenes) | a Tempo row on the preset settings page |
| Per-preset footswitch jobs | Preset page: Switches For (Global or This preset), Starts In, and the jobs for the left and right switches and their long presses | preset keys `pfs_on`, `pfs_mode`, `pfs_l`, `pfs_r`, `pfs_hl`, `pfs_hr` | rows on the preset settings page |
| Long presses in Stomp mode | a job per side on a long press, and a Long Press Time of 0.5, 0.75, 1 or 1.5 s | settings keys `fs_hold_left`, `fs_hold_right`, `fs_press_time` | three rows in the footswitch group |
| Delay: next subdivision | a footswitch job that steps the delay's Tap note | none (a new value of the job list) | the label in the job lists |
| Subdivision range (build 105) | Delay: next subdivision steps only from a first to a last note (1/4, 1/8 dot, 1/8, 1/8 trip, 1/16) | settings keys `fs_sub_lo`, `fs_sub_hi` (0 to 4) | two rows in the footswitch group |
| Jobs for the copies (build 105) | footswitch jobs 23 to 31: on / off for OD/FX 2 and 3, EQ 2 and 3, Mod 2 and 3, Delay 2 and 3, Reverb 2 (Free chain) | none (new values of the job lists: `fs_left`, `fs_right`, `fs_hold_*`, `fs_both_*`, `pfs_*`) | nine labels in the job lists |
| Preset range | Next / previous preset stays within a first and last preset | settings keys `fs_pre_lo`, `fs_pre_hi` | two rows |
| Scenes Used | Next / previous scene cycles over 1 to 4 scenes; the unused ones are dimmed on Home | preset key `scenes_used` | a row on the preset settings page |
| Scene splash | a switch in Settings for the big scene number on a scene change | settings key `scene_splash` | one row |
| Tap tempo display | the Tap footswitch's bar text shows a beat dot and the BPM; one splash for a tap and for a scene change shows the BPM, the scene and a line per delay | none | none |
| Home screen | the preset number in front of the name; the scene boxes show the scenes in use; three-letter tile labels in the biggest type that fits | none | none |
| Overload shed order | Gate, EQ and Mod together first, then Reverb, then Delay, then OD/FX; Amp and Cab never | none | none |

The tempo behaviour depends on the project's own Delay Sync (a delay set to Tempo follows it; a delay on Own keeps its
time; installed-module delays do not follow). We added nothing to that except recomputing the delay times at once on a
scene switch, so the splash shows the right times.

## What it costs, and what we took out

- **Code space.** The module-code pool (`firmware/apps/common/app.ld`, a 48 KB minimum) is almost used up in build 100: 64
  bytes spare. Stock 1.1.0 left about 51 KB there (1.1.1 not measured). To fit, build 100 leaves out the project's per-block level meters
  (the overall meter stays) and its `crashtest` USB command (the crash-screen fix is kept). Neither is a loss we would ask
  anyone else to accept; it is what it took in a personal build.
- **Size of the change.** About 480 lines changed across `main.c`, `ui.c`, `ui.h`, `os_dsp.cpp` and two test files. The
  changes are made in place rather than as separate patches, so taking a single feature would mean separating it
  from the rest. If a feature interests you, we can cut it into a small pull request of its own, with its test.

## Also in this branch (not firmware features)

`firmware/sdk/mh/` holds the effects Michael wrote for the effect SDK (drives, delays, reverbs and HX One style
effects). They are separate `.osfx` modules, written from scratch, with `author("Michael H.")` and ids starting `mh.`.
They are not part of the firmware image. The project's `open-stomp-effects` repository already has a similar library;
where an effect is lighter or better there, the project's is the better choice, and we may drop ours.

## Open questions we would like to talk about when there is time

- Cab IR length (`IR_MAX`, `firmware/dsp/ir_conv.h`): with a 4096-sample IR the DSP load sits near 78 to 82% on the pedal.
  Is that cap intentional (for example for longer acoustic IRs)? A lower cap would help CPU and some RAM, but not
  code space.
- Whether any of the preset or scene keys above are things the project would like to have.
