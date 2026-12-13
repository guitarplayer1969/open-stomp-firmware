# Custom build 95: Open Stomp 1.1.0 (build 92) plus our quality-of-life changes

Personal build, not an official release. Based on JackMechem's (Frank's) Open Stomp 1.1.0, GPL-3.0. Branch
`custom-qol-on-1.1.0` (local until pushed). The build number shows in Settings > Info > Firmware.

## What our changes add on top of 1.1.0
- **Per-preset tempo.** A preset can keep its own BPM (Preset page > Tempo, "Not set" at the bottom: the tempo carries over).
  Loading the preset sets that tempo first; Frank's Delay Sync then sets the times of the delays that are on Tempo (a delay on
  Own keeps its time). Tapping a tempo also updates the preset's BPM while its own tempo is on.
- **Per-scene level.** Settings > Mixer > This scene (-12 to +12 dB, 0.5 dB steps) is saved with each scene and added to Frank's
  This preset volume; changes glide, so a scene change does not click.
- **Per-preset footswitch jobs** and long-press jobs, Delay next subdivision, preset range, Scenes Used.
- **One splash for tap tempo and scene change:** the BPM big, "BPM - SCENE n" under it, a line per delay (type, note, ms).
- **Three-letter capitalised tile labels** in the biggest type that fits.
- **Overload shed order:** Gate, EQ and Mod together first, then Reverb, then Delay, then OD/FX; the Amp and Cab are never shed.

## Taken out of our build so it fits (the module-code area is exactly the 48 KB minimum)
- Our own output meter with the CLIP flash: Frank's overall meter under the preset name (Settings > Display > Level meters)
  does the job.
- Frank's per-block meters (Home tiles, block pages, Mixer faders) and the per-block part of the status line (lvb=). The overall
  meter and the status line's lv= stay.

## Not included
Block output levels, Freeze, pitch effects, and our drives and effects as built-in blocks (they are separate .osfx modules).

## Checked
The desktop checks and emulator suites pass (run_all). fxdsp_check and modfx_check need qemu-system-arm, not available on the
build machine, so they did not run. stompflash check needs the pedal's own flash backup, so it was not run. Not heard or seen on a
real pedal.

## Earlier builds
Build 94: the same without the per-scene level.
- Build 83: Frank's 1.1.0-beta.1 (build 82) plus our changes (branch `custom-qol-on-beta1`).
