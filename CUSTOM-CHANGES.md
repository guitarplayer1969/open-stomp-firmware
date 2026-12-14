# Custom build 107: Open Stomp 1.1.1 (build 95) plus our quality-of-life changes

Personal build, not an official release. Based on JackMechem's Open Stomp 1.1.1, GPL-3.0. Branch
`custom-build-100` (build 107 on it) on the fork guitarplayer1969/open-stomp-firmware. The build number shows in Settings > Info > Firmware.

The complete history of every change, from the first custom build, with the settings keys and action numbers a Manager
would need, is in [docs/ALL-CHANGES.md](docs/ALL-CHANGES.md).

## New in build 107
- On the Footswitches page **Presets: Wraparound** now comes before **Presets: First** and **Presets: Last** (as Wrap around always did); in build 106 it was after them. Nothing else changed.

## New in build 106
- **Clearer Footswitches page.** The two subdivision rows are now **Subdivision Cycle: Start** and **Subdivision Cycle: End** (before:
  Subdivision: First and Last), and sit right after Long Press Time. The old **Wrap around** row (it only decides whether the preset
  footswitches wrap from the last preset to the first) is now **Presets: Wraparound** and sits with **Presets: First** and **Presets: Last** (build 107: before them).
  Same settings, same keys (`fs_sub_lo`, `fs_sub_hi`, `fs_wrap`); only names and order changed.
- The maintainer's name in three code comments is now the handle JackMechem.

## New in build 105
- **Footswitch jobs for the extra copies in a Free chain.** After Home, nine new jobs: OD/FX 2 and 3, EQ 2 and 3, Mod 2 and 3,
  Delay 2 and 3, Reverb 2 (on / off). Job numbers 23 to 31 (Stomp, Long press, Tap both, Hold both; global or per preset). The
  names are the ones on Home ("Delay 2 on/off"). A copy that is not in the preset's chain does nothing and says
  "Delay 2: not in chain". The light follows the copy (lit when it is in the chain and on). The first copy of each kind is still
  the old job (OD/FX is job 3 and so on). MIDI needs nothing new: Settings > MIDI CCs can already learn a copy's On / Off card.
- **Delay: next subdivision keeps to a range.** Settings > Footswitches > Subdivision Cycle: Start and End (named First and Last in build 105; settings keys `fs_sub_lo`,
  `fs_sub_hi`, 0 to 4: 1/4, 1/8 dot, 1/8, 1/8 trip, 1/16; default 1/4 to 1/16, as before). The job goes up through the notes in
  that order and from the last back to the first (1/4 to 1/8: 1/4, 1/8 dot, 1/8, round; 1/8 dot to 1/8: those two alternate).
  A note outside the range goes to the first on the next press; a Last below the First stays on the First. The range is global;
  whether a preset uses the job is still the job assignment (global or per preset).
- Cost: 256 bytes of the module-code area on our build machine (the build before had 960 spare there, this has 704).

## New in build 104
- **The preset number is back in the top left corner on Home** (small, grey, as before JackMechem's build 86 put it in front of the
  name), so the name has the whole line and stays in the big type.
- **Every tile label is the same size.** Before, the label used the biggest type that fitted, so short ones (AMP, CAB, EQ, MOD) were
  large and longer ones (GATE, OD/FX, DELAY) small. All now use the smaller size.

## New in build 103
- **The preset name no longer changes size when the preset becomes edited.** Home kept no room for the "*" until a footswitch (or
  anything) edited the preset, so a name that just fitted the big type dropped to a smaller size the moment the "*" appeared. The room
  for it is now always kept. A name that only just fitted the biggest type with no "*" now uses the next size down all the time.

## New in build 102
- **Drums start / stop and Home page as footswitch jobs** (Stomp, Long press; global or per preset). The bar shows "Drums start" /
  "Drums stop" and "Home".
- **Tap both and Hold both take every footswitch job** (after their old Next mode / Tuner / Nothing). Global only, not per preset.
  A looper job there acts as if the left footswitch was pressed.
- **Two new fixed MIDI CCs:** 75 starts the drums at 64 and up and stops them below; 76 goes straight to Home at 64 and up.
  (Free in both this firmware and the stock Soran map.)

## New in build 101
- **Tuner as a footswitch job.** "Tuner" can be set for Stomp left / right and for the Long press jobs, globally or per preset. A press of
  either footswitch leaves the tuner, as before.
- **Footswitch settings by scope.** Per-preset rows moved to the Preset page: Tempo For, Switches For (Global / This preset), Starts In,
  and the preset's own Stomp left / right and Long press left / right. On Settings > Footswitches the four job rows are dimmed while the
  preset has its own, and on the Preset page they are dimmed while it uses the global ones. Both pages edit the same stored values.
  (A long hold of the knob can still open the list on a dimmed row; a press cannot.)
- **Footswitch bar text.** Delay next subdivision now shows "Delay" and the next note (e.g. "Delay 1/8 trip") under the footswitch arrow,
  and Tuner shows "Tuner". Before, both showed only a dash after the brief message.
- The drum machine file is now built for size (-Os instead of -O3) to make room: about 870 bytes back. Its processor use is not measured.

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

