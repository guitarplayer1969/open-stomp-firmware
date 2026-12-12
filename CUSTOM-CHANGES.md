# Custom changes on Open Stomp 1.1.0-beta.1 (build 82), custom build 83

This branch is Frank's beta tag plus our quality-of-life changes only. We did not touch his blocks, the SDK or the
module loader, and our own effects are not built in: they are separate modules (firmware/sdk/mh, .osfx files).
All new code is ours; nothing was copied from Soran or Strymon.

What we added:
- **Per-preset tempo.** Preset page > Tempo (Not set, 40..240 BPM), saved with the preset; loading the preset sets the tempo
  (Not set: the tempo carries over). Taps update it. Settings > Footswitches > Preset: Tempo (This Preset / Global).
- **Per-preset footswitch jobs** (Preset: Switches For, Preset: Starts In), **long-press jobs** per footswitch in Stomp mode
  with a Long Press Time, and the job "Delay: next subdivision".
- **Preset range** (Settings > Footswitches > Presets: First / Last) for next / previous preset.
- **Scenes Used** (Preset page): next / previous scene cycles only the scenes in use. Scene splash (Settings > Display).
- **Home output meter** across the top with a CLIP light, and the Preset page "Output level" row ("---" at or below -30 dB).
- **Tap tempo splash** and a three-letter capitalised tile label for each chain tile (biggest type that fits).
- **Overload shed order.** When the DSP falls behind: Gate, EQ and Mod together first, then Reverb, then Delay, then OD/FX.
  The Amp and the Cab are never shed (if they alone overload, only "DSP overload" shows).
- Tests: tests/emu_flash.py (new rows, keys, shed order), tests/emu_solo.py ignores the transient status line.

The desktop checks and the emulator suites pass (run_all); fxdsp_check and modfx_check need qemu-system-arm, which the
build machine here does not have, so they did not run.

Not included on purpose: Preset Level and per-scene levels, block output levels, Cab Length (his replaces ours),
Freeze, Cloud, Shimmer, Smear, Ice and our drives as built-in blocks.
