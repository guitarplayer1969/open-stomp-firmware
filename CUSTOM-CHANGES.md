# Custom build 100: Open Stomp 1.1.1 (build 95) plus our quality-of-life changes

Personal build, not an official release. Based on JackMechem's Open Stomp 1.1.1, GPL-3.0. Branch
`custom-build-100` on the fork guitarplayer1969/open-stomp-firmware. The build number shows in Settings > Info > Firmware.

## What our changes add on top of 1.1.0
- **Per-preset tempo.** A preset can keep its own BPM (Preset page > Tempo, "Not set" at the bottom: the tempo carries over).
  Loading the preset sets that tempo first; JackMechem's Delay Sync then sets the times of the delays that are on Tempo (a delay on
  Own keeps its time). Taps and the MIDI clock move the live tempo only: the preset's own tempo changes only when it is edited on the Preset page
  (build 98; before that, a tap overwrote it). Loading the preset again goes back to its own tempo.
- **Per-scene level.** Settings > Mixer > This scene (-12 to +12 dB, 0.5 dB steps) is saved with each scene and added to JackMechem's
  This preset volume; changes glide, so a scene change does not click.
- **Scene switch follows the preset's tempo at once.** The delays on Sync: Tempo take the tempo the moment a scene is
  switched in, so the splash shows the right times and no scene needs its own tap. (Build 95 showed the scene's old saved
  time for a moment first.)
- **Exact preset tempo.** A tempo typed on the Preset page now takes effect exactly (100 stays 100; before, it was ignored when
  the live tempo was within 1 BPM, e.g. a tap that left 101). Beat-to-BPM is rounded the same way everywhere (splash, bar,
  Preset page), so a tapped tempo no longer shows one BPM low.
- **Per-preset footswitch jobs** and long-press jobs, Delay next subdivision, preset range, Scenes Used.
- **One splash for tap tempo and scene change:** the BPM big, "BPM - SCENE n" under it, a line per delay (type, note, ms).
- **Three-letter capitalised tile labels** in the biggest type that fits.
- **Overload shed order:** Gate, EQ and Mod together first, then Reverb, then Delay, then OD/FX; the Amp and Cab are never shed.

## Taken out of our build so it fits
- JackMechem's `crashtest` developer command (USB command line; it only exists to test the crash screens). His Tiny Stomp crash-screen fix
  is in. (the module-code area is exactly the 48 KB minimum)
- Our own output meter with the CLIP flash: JackMechem's overall meter under the preset name (Settings > Display > Level meters)
  does the job.
- JackMechem's per-block meters (Home tiles, block pages, Mixer faders) and the per-block part of the status line (lvb=). The overall
  meter and the status line's lv= stay.

## Not included
Block output levels, Freeze, pitch effects, and our drives and effects as built-in blocks (they are separate .osfx modules).

## Checked
The desktop checks and emulator suites pass (run_all). fxdsp_check and modfx_check need qemu-system-arm, not available on the
build machine, so they did not run. stompflash check needs the pedal's own flash backup, so it was not run. Not heard or seen on a
real pedal.

## Earlier builds
Build 100 is the first on JackMechem's 1.1.1 (his build 95). Our numbers start at 100 so they never match his. Builds 95 to 98 were on 1.1.0 (build 92);
build 98 = this without his 1.1.1 changes.
Build 98: taps and the MIDI clock no longer overwrite the preset's own tempo.
Build 97: a typed preset tempo applies exactly (no 1 BPM dead zone), and beat-to-BPM is rounded the same everywhere.
Build 96: a scene switch recomputes the delays on Tempo at once (the splash showed the scene's old time first in build 95).
Build 95: the same, but a scene switch briefly showed the scene's saved delay time before the tempo took over.
Build 94: the same without the per-scene level.
- Build 83: JackMechem's 1.1.0-beta.1 (build 82) plus our changes (branch `custom-qol-on-beta1`).

## Open notes for later (not changes)
- **IR length and CPU:** with a 4096-sample cab IR (`IR_MAX`, `firmware/dsp/ir_conv.h`) the DSP load sits at about 78 to 82% on
  the pedal (Michael, build 95, 2026-12-12). Shorter IRs cost much less. Left as it is. A lower cap would save CPU time and some
  data-buffer RAM, but no ITCM code space (the effect-module pool is exactly at its 48 KB minimum). To raise with JackMechem when we
  talk about CPU cost decisions. Not measured here.
- **Bluetooth:** "Ready, not connected" with 4 errors was seen before any connection was tried. Our changes do not touch the
  Bluetooth code. Not yet compared with stock 1.1.0; check when connecting.

