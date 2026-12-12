# Custom changes on top of Open Stomp 1.0.1 (build 72)

This branch (`custom-drives-cloud-delays`) is Michael Hallerbach's work on top of Frank's Open Stomp firmware 1.0.1. It is
built and tested on the desktop and in the ARM emulator suites; **it has not been heard on a real pedal yet** — the new
effects are a first pass tuned by measurement. All new DSP is written from scratch (nothing copied from SORAN or Strymon).
No existing effect was removed, and existing presets sound the same unless noted below. Latest build: **87**.

Frank, thank you for the project. Everything here is a starting point: take what is useful, change what isn't.

## What was added

**Drive / comp block** (now titled **DRV/COMP**; the USB command still accepts the old name `od/fx`). Type list is now 23 long;
the new types come after ST Drive, so old presets are unchanged:

| `od_type` | Name | Knobs |
|---|---|---|
| 10 | DS1 | Gain, Tone, Volume |
| 11 | TS9 | Drive, Tone, Level |
| 12 | BD2 | Level, Tone, Gain |
| 13 | Klone | Volume, Drive, Tone |
| 14 | Ratt2 | Dist, Filter, Volume |
| 15 | Muff | Volume, Tone, Sustain |
| 16 | Boost | Gain, Volume |
| 17 | Timmy | Volume, Gain, Bass, Treble |
| 18 | Studio Pre | Gain, HPF, LPF, Output |
| 19 | Bass DI | Volume, Bass, Treble, Low cut (off/on) |
| 20 | Acoustic Pre | Gain, Volume, Bass, Mid, Mid freq, Presence, Treble, Notch |
| 21 | JFET Boost | Boost, Level, Tone, Bass |
| 22 | Ross Comp | Sensitivity, Ratio, Attack, Level (release fixed at 150 ms) |

**Delay:** type 5 **Vintage digital** (Feedback, Mix, Grit, Mod, plus Time and Tap note); the **Analog** type gets a Mod knob
(0 = the old behaviour). `delay_type` is now 0..5.

**Reverb:** type 5 **Cloud** (Decay, Pre-delay, Mix, Tone, Low end, Diffusion, Mod; BigSky-style ambient). **Low cut / High cut** rows
on every reverb type (off at 20 Hz / 20 kHz). Hall Decay now reaches about 20 s, and every reverb's Decay reads in seconds.
`rev_type` is now 0..5.

**Levels:** a **Level** row (−12..+12 dB) on every Mod, Delay and Reverb page and their copies, plus **Preset level** and **Scene 1..4 level**
on the Preset page. The Preset page opens with an **Output level** meter.

**Scenes:** **Scenes used** (1..4) per preset; next/previous scene wraps inside it. Scenes always start at 1.

**Cab:** a **Length** row on the Cab page (`cab_len`, 0..4, default 2) says how much of the IR plays. The pedal's list shows each entry as a name and the length in samples (the name carries the time); an IR shorter than the setting plays in full. Not a MIDI CC target. A browser list should show the same:

| `cab_len` | Name on the pedal | IR samples |
|---|---|---|
| 0 | Economy (8 ms) | 384 (the original length) |
| 1 | Light (11 ms) | 512 |
| 2 | Normal (21 ms), **default** | 1024 |
| 3 | High-res (43 ms) | 2048 |
| 4 | Max (85 ms) | 4096 (the stock maximum) |

**Footswitches:** long press jobs and a long-press time; **Presets: first / last** range for next/previous preset (global);
per-preset footswitch and tempo settings (`pfs_*`, `ptempo_*`); "Delay: next subdivision" as a footswitch job.

**Tap tempo / display:** a BPM splash on each tap with a line per delay; the bottom bar shows the tap tempo and a beat dot; the
Delay tile on Home shows its subdivision (for example `Tape 1/8`) while it follows the tapped tempo.

**Home screen:** the preset number now sits in front of the name; an **output meter** across the top (average level: 0 dB = −18 dBFS,
green to 0, yellow to +3, red above, black markers, red clip light on real peaks; switch: Settings › Display › Output meter);
unused scenes are dimmed, the active scene is a larger yellow box, and a short **SCENE n** splash shows on a scene change
(Settings › Display › Scene splash).

**Code space:** the fonts' glyph tables now live in the flash resource area (with the font pixels), which freed about 4 KB of
code memory; tuner and drums code are built for size.

## What the Open Stomp Manager / open-stomp-lib (the browser tool) will need

I have not seen the Manager's code, so this is the list of everything on the pedal side that it might mirror. Anything that
reads the parameter list from the pedal needs nothing; anything with a hard-coded table needs the items below.

1. **Parameter keys.** Every parameter is a named key (the same names the USB commands and the stored presets use). The new keys, with their
   ranges, are in the table at the end. Nothing was removed or renamed; only three ranges grew (below).
2. **Type lists (enumerations):** `od_type` 0..9 → **0..22** (names above), `delay_type` 0..4 → **0..5** (…, Reverse, **Vintage digital**),
   `rev_type` 0..4 → **0..5** (…, Shimmer, **Cloud**), `cab_len` 0..4 (new; names and sample counts in the Cab table above).
3. **Per-type knob pages.** The drive block shows a different set of knobs per `od_type` (table above); each knob is its own key
   (for example `ts9_drive`, `acpre_notch`). Delay and reverb pages gained rows (`ana_mod`, `vdly_*`, `cloud_*`, `*_lcut`, `*_hcut`).
4. **Block name:** block 2 is now called **DRV/COMP** (tile name "Drive"); the USB `block` command accepts `drv/comp` and still accepts `od/fx`.
5. **Level rows** on Mod / Delay / Reverb and the new **Preset page** rows (preset level, scenes used, Scene 1..4 level).
6. **Presets and scenes:** new keys are stored by name in presets like all others, so old presets load unchanged. The **Scene level**
   keys and **Scenes used** are *not* scene-able values (they are per preset); everything else follows the existing scene rules.
7. **MIDI CC assignments:** every new key can be a CC target, except `cab_len`, `pfs_*` and `ptempo_*`.
8. **Settings** (global, stored with the settings, not the preset): `home_meter`, `scene_splash`, `fs_press_time`, `fs_pre_lo`, `fs_pre_hi`.
9. **Firmware version / build** is in the `ok version … build …` reply and under Settings › Info › Firmware, as before; builds on this branch go up to 87 (the build number is bumped for every delivered build).

## The browser simulator ("Try it" page) — what to do on Frank's side

`firmware/sim` builds the firmware itself (main.c, the UI, presets, the DSP code) for WebAssembly, so the new effects, pages,
the Home layout and the meter come along when it is rebuilt; no separate port is needed. I could **not** run Emscripten here, so
the simulator has not been rebuilt or looked at with these changes. To pick them up:

1. Rebuild `pedal.js` / `pedal.wasm` with `sim/build.sh` (see `firmware/sim/README.md`).
2. Regenerate `demo-flash.bin` with `tools/demo_flash.py`; the demo presets are made by the firmware in the emulator, so they pick up the new keys.
   (`tests/emu_flash.py` was updated for the new key count — 351 keys — and the new parameter block size; `demo_flash.py` may want the same.)
3. In the simulator the DSP never runs, so the new **Output meter** stays at its floor and the Delay tile's subdivision (which needs a tapped tempo) only
   shows if the page sends tap-tempo presses. The Settings › Display › Output meter / Scene splash switches work as on the pedal.
4. Anything on the website that lists drive types, delay types or reverb types by name needs the new names (tables above).

**Frank's next step, as Michael described it:** loading effects into the pedal from the browser, starting from base templates of other
pedals. For that, the pedal-side pieces here are: stable key names for every knob, a type list per block (`od_type`, `delay_type`,
`rev_type`) that a template can select, and per-type knob pages, so a template only has to name a type and set its knobs.

## Next up

**Stereo**, built so mono stays the default: a Mono/Stereo choice per Mod, Delay and Reverb block, a Spread control, an optional Delay
left/right time ratio, and a stereo reverb that takes both sides of a stereo delay. After that, parallel paths with a Balance/Pan control.
These need more code space (now available) and new keys — I will list them here when they exist.

## Full list of new keys

Ranges are min / max as stored (drive knobs are 0..1; levels in dB).

**Drive / comp types (`od_type` 10..22), per-type knobs, all 0..1**

| key | min | max |
|---|---|---|
| `ds1_gain` | 0 | 1 |
| `ds1_tone` | 0 | 1 |
| `ds1_volume` | 0 | 1 |
| `ts9_drive` | 0 | 1 |
| `ts9_tone` | 0 | 1 |
| `ts9_level` | 0 | 1 |
| `bd2_level` | 0 | 1 |
| `bd2_tone` | 0 | 1 |
| `bd2_gain` | 0 | 1 |
| `klone_volume` | 0 | 1 |
| `klone_drive` | 0 | 1 |
| `klone_tone` | 0 | 1 |
| `ratt2_dist` | 0 | 1 |
| `ratt2_filter` | 0 | 1 |
| `ratt2_volume` | 0 | 1 |
| `muff_volume` | 0 | 1 |
| `muff_tone` | 0 | 1 |
| `muff_sustain` | 0 | 1 |
| `boost_gain` | 0 | 1 |
| `boost_volume` | 0 | 1 |
| `timmy_volume` | 0 | 1 |
| `timmy_gain` | 0 | 1 |
| `timmy_bass` | 0 | 1 |
| `timmy_treble` | 0 | 1 |
| `studio_gain` | 0 | 1 |
| `studio_hpf` | 0 | 1 |
| `studio_lpf` | 0 | 1 |
| `studio_output` | 0 | 1 |
| `bassdi_volume` | 0 | 1 |
| `bassdi_bass` | 0 | 1 |
| `bassdi_treble` | 0 | 1 |
| `bassdi_lowcut` | 0 | 1 |
| `acpre_gain` | 0 | 1 |
| `acpre_volume` | 0 | 1 |
| `acpre_bass` | 0 | 1 |
| `acpre_mid` | 0 | 1 |
| `acpre_midfreq` | 0 | 1 |
| `acpre_presence` | 0 | 1 |
| `acpre_treble` | 0 | 1 |
| `acpre_notch` | 0 | 1 |
| `jfet_boost` | 0 | 1 |
| `jfet_level` | 0 | 1 |
| `jfet_tone` | 0 | 1 |
| `jfet_bass` | 0 | 1 |
| `ross_sens` | 0 | 1 |
| `ross_ratio` | 0 | 1 |
| `ross_attack` | 0 | 1 |
| `ross_level` | 0 | 1 |

**Delay: Analog Mod and Vintage digital**

| key | min | max |
|---|---|---|
| `ana_mod` | 0 | 1 |
| `vdly_fb` | 0 | 0.95 |
| `vdly_mix` | 0 | 1 |
| `vdly_grit` | 0 | 1 |
| `vdly_mod` | 0 | 1 |

**Reverb: Cloud, and Low cut / High cut on every reverb**

| key | min | max |
|---|---|---|
| `cloud_decay` | 0 | 1 |
| `cloud_pre` | 0 | 99 |
| `cloud_tone` | 0 | 1 |
| `cloud_mix` | 0 | 1 |
| `cloud_low` | 0 | 1 |
| `cloud_diff` | 0 | 1 |
| `cloud_mod` | 0 | 1 |
| `rev_lcut` | 20 | 1000 |
| `rev_hcut` | 1000 | 20000 |
| `hall_lcut` | 20 | 1000 |
| `hall_hcut` | 1000 | 20000 |
| `plate_lcut` | 20 | 1000 |
| `plate_hcut` | 1000 | 20000 |
| `spr_lcut` | 20 | 1000 |
| `spr_hcut` | 1000 | 20000 |
| `shim_lcut` | 20 | 1000 |
| `shim_hcut` | 1000 | 20000 |
| `cloud_lcut` | 20 | 1000 |
| `cloud_hcut` | 1000 | 20000 |

**Levels and scenes (per preset)**

| key | min | max |
|---|---|---|
| `mod_level` | -12 | 12 |
| `delay_level` | -12 | 12 |
| `rev_level` | -12 | 12 |
| `preset_level` | -12 | 12 |
| `scenes_used` | 1 | 4 |
| `scene1_level` | -12 | 12 |
| `scene2_level` | -12 | 12 |
| `scene3_level` | -12 | 12 |
| `scene4_level` | -12 | 12 |

**Cab**

| key | min | max |
|---|---|---|
| `cab_len` | 0 | 4 |

**Per-preset footswitch and tempo**

| key | min | max |
|---|---|---|
| `pfs_on` | 0 | 1 |
| `pfs_mode` | 0 | 4 |
| `pfs_l` | 0 | 40 |
| `pfs_r` | 0 | 40 |
| `pfs_hl` | 0 | 41 |
| `pfs_hr` | 0 | 41 |
| `ptempo_on` | 0 | 1 |
| `ptempo_bpm` | 40 | 240 |

**Settings (global)**

| key | min | max |
|---|---|---|
| `home_meter` | 0 | 1 |
| `scene_splash` | 0 | 1 |
| `fs_press_time` | 0 | 3 |
