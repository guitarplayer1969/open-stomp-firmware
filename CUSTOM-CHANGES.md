# Custom changes on top of Open Stomp 1.0.1 (build 72)

This branch (`custom-drives-cloud-delays`) is Michael Hallerbach's work on top of Frank's Open Stomp firmware 1.0.1. It is
built and tested on the desktop and in the ARM emulator suites; **it has not been heard on a real pedal yet** — the new
effects are a first pass tuned by measurement. All new DSP is written from scratch (nothing copied from SORAN or Strymon).
No existing effect was removed, and existing presets sound the same unless noted below. Latest build: **95**.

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
| 14 | Ratt2 | Distortion, Filter, Volume |
| 15 | Muff | Volume, Tone, Sustain |
| 16 | Boost | Gain, Volume |
| 17 | Timmy | Volume, Gain, Bass, Treble |
| 18 | Studio Pre | Gain, HPF, LPF, Output |
| 19 | Bass DI | Volume, Bass, Treble, Low Cut (off/on) |
| 20 | Acoustic Pre | Gain, Volume, Bass, Mid, Mid Frequency, Presence, Treble, Notch |
| 21 | JFET Boost | Boost, Level, Tone, Bass |
| 22 | Ross Comp | Sensitivity, Ratio, Attack, Level (release fixed at 150 ms) |

**Delay:** type 5 **Vintage digital** (Feedback, Mix, Grit, Modulation, plus Time and Tap Note); the **Analog** type gets a Modulation knob
(0 = the old behaviour). `delay_type` is now 0..6.

*Build 88:* a **Smear** knob on Digital, Analog, Reverse and Vintage digital (0 = exactly as before; up, the repeats are blurred by
a chain of four all-pass filters, which softens the attacks without changing the level at any frequency; the repeats still come at the
set time). New type 6 **Ice**: the repeats are pitch-shifted, and the shift stacks on every repeat (Interval −12..+24 semitones,
Blend of the shifted repeats into the plain ones, Slice Size 20..200 ms, plus Feedback, Mix, Time, Tap Note and Level). Ice is two
read heads crossfaded with triangular windows. The main block's Smear and Ice Slice Size share one fifth knob slot; the Delay
copies use slot `k[6]`. Fix: since the Vintage digital delay and the Cloud reverb were added, the *main* Delay and Reverb blocks played
Vintage digital as Digital and Cloud as Room, because a range check still stopped at 4 (the copies were fine); this is fixed in build 88.

**Reverb:** type 5 **Cloud** (Decay, Pre-Delay, Mix, Tone, Low End, Diffusion, Mod; BigSky-style ambient). **Low Cut / High Cut** rows
on every reverb type (off at 20 Hz / 20 kHz). Hall Decay now reaches about 20 s, and every reverb's Decay reads in seconds.
`rev_type` is now 0..5.

**Levels:** a **Level** row (−12..+12 dB) on every Mod, Delay and Reverb page and their copies, plus **Preset Level** and **Scene 1..4 level**
on the Preset page. The Preset page opens with an **Output Level** meter.

**Scenes:** **Scenes Used** (1..4) per preset; next/previous scene wraps inside it. Scenes always start at 1.

**Cab:** a **Length** row on the Cab page (`cab_len`, 0..4, default 2) says how much of the IR plays. The pedal's list shows each entry as a name and the length in samples (the name carries the time); an IR shorter than the setting plays in full. Not a MIDI CC target. A browser list should show the same:

| `cab_len` | Name on the pedal | IR samples |
|---|---|---|
| 0 | Economy (8 ms) | 384 (the original length) |
| 1 | Light (11 ms) | 512 |
| 2 | Normal (21 ms), **default** | 1024 |
| 3 | High-res (43 ms) | 2048 |
| 4 | Max (85 ms) | 4096 (the stock maximum) |

**Preset tempo row (build 93):** the song BPM is now a plain editable row, "Tempo" (`UI_BPM`: "Not set", then 40..240 BPM), on the Preset page right under Preset Level; the build 92 UI_LIST row in Settings > Footswitches is gone ("Preset: Tempo", This Preset / Global, stays there). The key is still `ptempo_bpm`, so build 92 presets load unchanged.

**Freeze keeps its level (build 95):** `Rev::process` tracks the wet level (`fenv`, mean of |wet|, about 50 ms) and, when Freeze engages, latches it (`fref`); while latched, a gain `min(1, fref / fenv)` is applied to the wet (interpolated across the block). Letting go does not snap it back: the latch clears once the tail has fallen to that level. Fixes the Cloud swell (about +6 dB with the tank filling after the loss is taken out; now +2 dB on the host, 50 ms window); Hall, Plate and Shimmer stay within about 3 dB.

**Shimmer Freeze hold (build 94):** the frozen Shimmer loop gain is now `0.998 - 0.013 * Amount` (was a flat 0.93), so it holds about 28 s: on the host (fx_check section 10, 34 s runs) it is within -8..+3 dB of the freeze level at 28 s at Amount 0.2, 0.6 and 1.0 with Tone full, bounded, and about 35 dB or more down 2 s after the release (the gain returns to the normal Decay, always below 1, so it fades and never self-oscillates). Hall, Plate, Cloud, Room and Spring unchanged.

**Reverb Freeze (build 93):** `dsp_params.rev_freeze` (last field, not a key, never stored in a preset or scene) goes to `Rev::process(..., frz)`. While set, the send closes (no new input) and each tank type pushes its own feedback toward unity: Room fb 0.997, Hall t60 600 s, Plate dec 0.9995 (Shimmer 0.93), Spring g 0.995, with the damping opened so it does not darken. The existing smoothing fades it in and out. Two drivers, both momentary: a footswitch job `FS_FREEZE` ("Reverb: freeze (hold)": on while that side's held bit is set, cleared in `fs_input`, like the Looper's `fs_lhold`; usable as a Stomp job or a Long press job) and the extra MIDI CC target `freeze` (`cc_xt[]`, switch kind, 64 or more on). Host measurements (fx_check section 10): Hall and Plate hold level, Cloud holds, Shimmer -37 dB / 12 s, Room -15 dB / 12 s, Spring dies after about 6 s; none blows up, and engaging does not click. Not heard on a pedal.

**Preset tempo (build 92):** `ptempo_on` now defaults to 1 (This Preset) and `ptempo_bpm` is 39..240, where 39 means "not set" (the tempo then carries over, as before). A new Settings row "Preset: BPM" (Footswitches group, after "Preset: Tempo") edits it; loading a preset with a BPM set sets the tap tempo, the delays and (with Tempo follows tap) the drums, so the tap splash shows it before any tap. Both keys are stored with the preset.

**Footswitches:** long-press actions and a long-press time; **Presets: first / last** range for next/previous preset (global);
per-preset footswitch and tempo settings (`pfs_*`, `ptempo_*`); "Delay: next subdivision" as a footswitch action.

**Tap tempo / display:** a BPM splash on each tap with a line per delay; the bottom bar shows the tap tempo and a beat dot, and keeps
updating while the splash is up. *Build 88:* the first tap press after a pause (more than 2 s) only shows the splash (the BPM, or "--" if none has been
set, and a line per delay with its subdivision and time in ms) and changes nothing; a second press within 2 s starts the tap. It is the same from the
footswitch, MIDI CC 64 and the USB `tap` command. Long presses and holds are unchanged. The Delay tile on Home shows the full effect name again
(the subdivision there did not fit). *Build 89:* the first line of each Home tile is the block's short label in capitals (GTE, DRV, AMP, CAB, EQ, MOD, DLY, REV), all one size, like the pedal buttons.

**Home screen:** the preset number now sits in front of the name; an **output meter** across the top (average level: 0 dB = −18 dBFS,
green to 0, yellow to +3, red above; the empty part of the bar is transparent, with black markers only over the lit part; a flashing red **CLIP** to the right of the meter shows on repeated peaks (two peaks of 98 % of full scale or more within 2 s), and the Preset page meter keeps its red block; switch: Settings › Display › Output Meter);
unused scenes are dimmed, the active scene is a larger yellow box, and a short **SCENE n** splash shows on a scene change
(Settings › Display › Scene Splash).

**Code space:** the fonts' glyph tables now live in the flash resource area (with the font pixels), which freed about 4 KB of
code memory; tuner and drums code are built for size.

## What the Open Stomp Manager / open-stomp-lib (the browser tool) will need

We have not seen the Manager's code, so this is the list of everything on the pedal side that it might mirror. Anything that
reads the parameter list from the pedal needs nothing; anything with a hard-coded table needs the items below.

1. **Parameter keys.** Every parameter is a named key (the same names the USB commands and the stored presets use). The new keys, with their
   ranges, are in the table at the end. Nothing was removed or renamed; only three ranges grew (below).
2. **Type lists (enumerations):** `od_type` 0..9 → **0..22** (names above), `delay_type` 0..4 → **0..6** (…, Reverse, **Vintage digital**, **Ice**),
   `rev_type` 0..4 → **0..5** (…, Shimmer, **Cloud**), `cab_len` 0..4 (new; names and sample counts in the Cab table above).
3. **Per-type knob pages.** The drive block shows a different set of knobs per `od_type` (table above); each knob is its own key
   (for example `ts9_drive`, `acpre_notch`). Delay and reverb pages gained rows (`ana_mod`, `vdly_*`, `cloud_*`, `*_lcut`, `*_hcut`).
4. **Block name:** block 2 is now called **DRV/COMP** (tile name "Drive"); the USB `block` command accepts `drv/comp` and still accepts `od/fx`.
5. **Level rows** on Mod / Delay / Reverb and the new **Preset page** rows (preset level, scenes used, Scene 1..4 level).
6. **Presets and scenes:** new keys are stored by name in presets like all others, so old presets load unchanged. The **Scene level**
   keys and **Scenes Used** are *not* scene-able values (they are per preset); everything else follows the existing scene rules.
7. **MIDI CC assignments:** every new key can be a CC target, except `cab_len`, `pfs_*` and `ptempo_*`.
8. **Settings** (global, stored with the settings, not the preset): `home_meter`, `scene_splash`, `fs_press_time`, `fs_pre_lo`, `fs_pre_hi`.
9. **Firmware version / build** is in the `ok version … build …` reply and under Settings › Info › Firmware, as before; builds on this branch go up to 95 (the build number is bumped for every delivered build).
10. **Labels (build 88):** the labels on the pedal were spelled out and capitalised to match the browser (Modulation, Low Cut, High Cut, Low End, Pre-Delay, Distortion, Gain Boost, High-Pass Filter, Low-Pass Filter, Mid Frequency, Wow and Flutter, Tap Note; Settings: Preset Level, Scenes Used, Scene 1..4 Level, Output Meter, Scene Splash, Long Press Time, Preset Starts In, Switches For, Presets: First / Last). The block name "Mod" and "DRV/COMP" stay short, because the tiles are tight. A slider row moves its bar right when the name is long.

## The browser simulator ("Try it" page) — what to do on Frank's side

`firmware/sim` builds the firmware itself (main.c, the UI, presets, the DSP code) for WebAssembly, so the new effects, pages,
the Home layout and the meter come along when it is rebuilt; no separate port is needed. We could **not** run Emscripten when preparing this, so
the simulator has not been rebuilt or looked at with these changes. To pick them up:

1. Rebuild `pedal.js` / `pedal.wasm` with `sim/build.sh` (see `firmware/sim/README.md`).
2. Regenerate `demo-flash.bin` with `tools/demo_flash.py`; the demo presets are made by the firmware in the emulator, so they pick up the new keys.
   (`tests/emu_flash.py` was updated for the new key count — 362 keys — and the new parameter block size; `demo_flash.py` may want the same.)
3. In the simulator the DSP never runs, so the new **Output Meter** stays at its floor and the Delay tile's subdivision (which needs a tapped tempo) only
   shows if the page sends tap-tempo presses. The Settings › Display › Output Meter / Scene Splash switches work as on the pedal.
4. Anything on the website that lists drive types, delay types or reverb types by name needs the new names (tables above).

## Next up

**Stereo**, built so mono stays the default: a Mono/Stereo choice per Mod, Delay and Reverb block, a Spread control, an optional Delay
left/right time ratio, and a stereo reverb that takes both sides of a stereo delay. After that, parallel paths with a Balance/Pan control.
These need more code space (now available) and new keys — they will be listed here when they exist.

## Full list of new keys, with spelled-out names

The pedal's small screen abbreviates; **the browser should use the spelled-out name** (Modulation, not Mod; High-pass filter, not HPF; Wow and flutter, not Wow/flutter). Drive knobs are stored 0..1 and shown 0.0–10.0.

| key | label on the pedal | spelled out for the browser | stored range | shown as |
|---|---|---|---|---|
| `pfs_on` | Switches for | Preset: Own Footswitch Settings (Global or This Preset) | 0/1 | This Preset / Global |
| `pfs_mode` | Preset starts in | Preset: Starting Footswitch Mode (Presets, Scenes, Stomp, Looper, Keep Current Mode) | 0..4 | list |
| `pfs_l` | Left footswitch | Preset: Left Footswitch Action | 0..40 | list of actions |
| `pfs_r` | Right footswitch | Preset: Right Footswitch Action | 0..40 | list of actions |
| `pfs_hl` | Left long press | Preset: Left Footswitch Long-Press Action | 0..41 | list of actions (0 = Nothing) |
| `pfs_hr` | Right long press | Preset: Right Footswitch Long-Press Action | 0..41 | list of actions (0 = Nothing) |
| `ptempo_on` | Tempo | Preset: Own Tempo (Global or This Preset) | 0/1 | This Preset / Global |
| `ptempo_bpm` | Tempo | Preset: Tempo (Beats per Minute) | 40..240 | BPM |
| `ana_mod` | Mod | Analog Delay: Modulation | 0..1 | 0–100 % |
| `vdly_fb` | Feedback | Vintage Digital Delay: Feedback | 0..0.95 | 0–95 % |
| `vdly_mix` | Mix | Vintage Digital Delay: Mix | 0..1 | 0–100 % |
| `vdly_grit` | Grit | Vintage Digital Delay: Grit (bit-depth and sample-rate reduction) | 0..1 | 0–100 % |
| `vdly_mod` | Mod | Vintage Digital Delay: Modulation (chorus on the repeats) | 0..1 | 0–100 % |
| `cloud_decay` | Decay | Cloud Reverb: Decay Time | 0..1 | seconds (table in the reference) |
| `cloud_pre` | Pre-delay | Cloud Reverb: Pre-Delay (time before the reverb starts) | 0..99 ms | ms |
| `cloud_tone` | Tone | Cloud Reverb: Tone (darker to brighter top end) | 0..1 | 0.0–10.0 |
| `cloud_mix` | Mix | Cloud Reverb: Mix (reverb blended with the dry sound) | 0..1 | 0–100 % |
| `cloud_low` | Low end | Cloud Reverb: Low End (how much bass the tail keeps) | 0..1 | 0.0–10.0 |
| `cloud_diff` | Diffusion | Cloud Reverb: Diffusion (grainy to smooth wash) | 0..1 | 0–100 % |
| `cloud_mod` | Mod | Cloud Reverb: Modulation (how much the tail drifts) | 0..1 | 0–100 % |
| `rev_lcut` | Low cut | Room Reverb: Low Cut (high-pass filter on the reverb sound) | 20..1000 Hz | Hz, Off at the end stop |
| `rev_hcut` | High cut | Room Reverb: High Cut (low-pass filter on the reverb sound) | 1000..20000 Hz | Hz, Off at the end stop |
| `hall_lcut` | Low cut | Hall Reverb: Low Cut (high-pass filter on the reverb sound) | 20..1000 Hz | Hz, Off at the end stop |
| `hall_hcut` | High cut | Hall Reverb: High Cut (low-pass filter on the reverb sound) | 1000..20000 Hz | Hz, Off at the end stop |
| `plate_lcut` | Low cut | Plate Reverb: Low Cut (high-pass filter on the reverb sound) | 20..1000 Hz | Hz, Off at the end stop |
| `plate_hcut` | High cut | Plate Reverb: High Cut (low-pass filter on the reverb sound) | 1000..20000 Hz | Hz, Off at the end stop |
| `spr_lcut` | Low cut | Spring Reverb: Low Cut (high-pass filter on the reverb sound) | 20..1000 Hz | Hz, Off at the end stop |
| `spr_hcut` | High cut | Spring Reverb: High Cut (low-pass filter on the reverb sound) | 1000..20000 Hz | Hz, Off at the end stop |
| `shim_lcut` | Low cut | Shimmer Reverb: Low Cut (high-pass filter on the reverb sound) | 20..1000 Hz | Hz, Off at the end stop |
| `shim_hcut` | High cut | Shimmer Reverb: High Cut (low-pass filter on the reverb sound) | 1000..20000 Hz | Hz, Off at the end stop |
| `cloud_lcut` | Low cut | Cloud Reverb: Low Cut (high-pass filter on the reverb sound) | 20..1000 Hz | Hz, Off at the end stop |
| `cloud_hcut` | High cut | Cloud Reverb: High Cut (low-pass filter on the reverb sound) | 1000..20000 Hz | Hz, Off at the end stop |
| `ds1_gain` | Gain | DS1 Distortion: Gain | 0..1 | 0.0–10.0 |
| `ds1_tone` | Tone | DS1 Distortion: Tone | 0..1 | 0.0–10.0 |
| `ds1_volume` | Volume | DS1 Distortion: Volume | 0..1 | 0.0–10.0 |
| `ts9_drive` | Drive | TS9 Overdrive: Drive | 0..1 | 0.0–10.0 |
| `ts9_tone` | Tone | TS9 Overdrive: Tone | 0..1 | 0.0–10.0 |
| `ts9_level` | Level | TS9 Overdrive: Level | 0..1 | 0.0–10.0 |
| `bd2_level` | Level | BD2 Overdrive: Level | 0..1 | 0.0–10.0 |
| `bd2_tone` | Tone | BD2 Overdrive: Tone | 0..1 | 0.0–10.0 |
| `bd2_gain` | Gain | BD2 Overdrive: Gain | 0..1 | 0.0–10.0 |
| `klone_volume` | Volume | Klone Overdrive: Volume | 0..1 | 0.0–10.0 |
| `klone_drive` | Drive | Klone Overdrive: Drive | 0..1 | 0.0–10.0 |
| `klone_tone` | Tone | Klone Overdrive: Tone | 0..1 | 0.0–10.0 |
| `ratt2_dist` | Dist | Ratt2 Distortion: Distortion | 0..1 | 0.0–10.0 |
| `ratt2_filter` | Filter | Ratt2 Distortion: Filter | 0..1 | 0.0–10.0 |
| `ratt2_volume` | Volume | Ratt2 Distortion: Volume | 0..1 | 0.0–10.0 |
| `muff_volume` | Volume | Muff Fuzz: Volume | 0..1 | 0.0–10.0 |
| `muff_tone` | Tone | Muff Fuzz: Tone | 0..1 | 0.0–10.0 |
| `muff_sustain` | Sustain | Muff Fuzz: Sustain | 0..1 | 0.0–10.0 |
| `boost_gain` | Gain boost | Clean Boost: Gain Boost | 0..1 | 0.0–10.0 |
| `boost_volume` | Volume | Clean Boost: Volume | 0..1 | 0.0–10.0 |
| `timmy_volume` | Volume | Timmy Overdrive: Volume | 0..1 | 0.0–10.0 |
| `timmy_gain` | Gain | Timmy Overdrive: Gain | 0..1 | 0.0–10.0 |
| `timmy_bass` | Bass | Timmy Overdrive: Bass | 0..1 | 0.0–10.0 |
| `timmy_treble` | Treble | Timmy Overdrive: Treble | 0..1 | 0.0–10.0 |
| `studio_gain` | Gain | Studio Pre (Microphone Preamp): Gain | 0..1 | 0.0–10.0 |
| `studio_hpf` | HPF | Studio Pre (Microphone Preamp): High-Pass Filter | 0..1 | 0.0–10.0 |
| `studio_lpf` | LPF | Studio Pre (Microphone Preamp): Low-Pass Filter | 0..1 | 0.0–10.0 |
| `studio_output` | Output | Studio Pre (Microphone Preamp): Output | 0..1 | 0.0–10.0 |
| `bassdi_volume` | Volume | Bass DI (Bass Preamp): Volume | 0..1 | 0.0–10.0 |
| `bassdi_bass` | Bass | Bass DI (Bass Preamp): Bass | 0..1 | 0.0–10.0 |
| `bassdi_treble` | Treble | Bass DI (Bass Preamp): Treble | 0..1 | 0.0–10.0 |
| `bassdi_lowcut` | Low cut | Bass DI (Bass Preamp): Low-Cut Filter | 0..1 | Off / On |
| `acpre_gain` | Gain | Acoustic Pre (Acoustic-Guitar Preamp): Gain | 0..1 | 0.0–10.0 |
| `acpre_volume` | Volume | Acoustic Pre (Acoustic-Guitar Preamp): Volume | 0..1 | 0.0–10.0 |
| `acpre_bass` | Bass | Acoustic Pre (Acoustic-Guitar Preamp): Bass | 0..1 | 0.0–10.0 |
| `acpre_mid` | Mid | Acoustic Pre (Acoustic-Guitar Preamp): Mid | 0..1 | 0.0–10.0 |
| `acpre_midfreq` | Mid freq | Acoustic Pre (Acoustic-Guitar Preamp): Mid Frequency | 0..1 | 0.0–10.0 |
| `acpre_presence` | Presence | Acoustic Pre (Acoustic-Guitar Preamp): Presence | 0..1 | 0.0–10.0 |
| `acpre_treble` | Treble | Acoustic Pre (Acoustic-Guitar Preamp): Treble | 0..1 | 0.0–10.0 |
| `acpre_notch` | Notch (0 = off) | Acoustic Pre (Acoustic-Guitar Preamp): Notch Filter Depth (0 = off) | 0..1 | 0.0–10.0 |
| `jfet_boost` | Boost | JFET Boost: Boost | 0..1 | 0.0–10.0 |
| `jfet_level` | Level | JFET Boost: Level | 0..1 | 0.0–10.0 |
| `jfet_tone` | Tone | JFET Boost: Tone | 0..1 | 0.0–10.0 |
| `jfet_bass` | Bass | JFET Boost: Bass | 0..1 | 0.0–10.0 |
| `ross_sens` | Sensitivity | Ross Comp (Compressor): Sensitivity | 0..1 | 0.0–10.0 |
| `ross_ratio` | Ratio | Ross Comp (Compressor): Ratio | 0..1 | 0.0–10.0 |
| `ross_attack` | Attack | Ross Comp (Compressor): Attack | 0..1 | 0.0–10.0 |
| `ross_level` | Level | Ross Comp (Compressor): Level | 0..1 | 0.0–10.0 |
| `mod_level` | Level | Modulation Block: Output Level | -12..12 dB | dB |
| `delay_level` | Level | Delay Block: Output Level | -12..12 dB | dB |
| `rev_level` | Level | Reverb Block: Output Level | -12..12 dB | dB |
| `preset_level` | Preset level | Preset: Overall Level | -12..12 dB | dB |
| `scenes_used` | Scenes used | Preset: Number of Scenes in Use | 1..4 | 1–4 |
| `scene1_level` | Scene 1 level | Scene 1: Level | -12..12 dB | dB |
| `scene2_level` | Scene 2 level | Scene 2: Level | -12..12 dB | dB |
| `scene3_level` | Scene 3 level | Scene 3: Level | -12..12 dB | dB |
| `scene4_level` | Scene 4 level | Scene 4: Level | -12..12 dB | dB |
| `cab_len` | Length | Cab: Impulse-Response Length (Economy 384 … Max 4096 samples) | 0..4 | list |
| `home_meter` | Output meter | Settings, Display: Output Level Meter on Home | 0/1 | Off / On |
| `scene_splash` | Scene splash | Settings, Display: Scene Number Splash on a Scene Change | 0/1 | Off / On |
| `fs_press_time` | Long press time | Settings, Footswitches: Long-Press Time (0.5, 0.75, 1, 1.5 s) | 0..3 | list |
| `delay_smear` | Smear | Digital Delay: Smear | 0..1 | 0–100 % |
| `ana_smear` | Smear | Analog Delay: Smear | 0..1 | 0–100 % |
| `rdly_smear` | Smear | Reverse Delay: Smear | 0..1 | 0–100 % |
| `vdly_smear` | Smear | Vintage Digital Delay: Smear | 0..1 | 0–100 % |
| `ice_fb` | Feedback | Ice Delay: Feedback | 0..0.95 | 0–95 % |
| `ice_mix` | Mix | Ice Delay: Mix | 0..1 | 0–100 % |
| `ice_interval` | Interval | Ice Delay: Interval (pitch shift of each repeat) | −12..+24 | semitones |
| `ice_blend` | Blend | Ice Delay: Blend (shifted repeats mixed into the plain ones) | 0..1 | 0–100 % |
| `ice_slice` | Slice Size | Ice Delay: Slice Size (length of each pitch-shift slice) | 20..200 ms | ms |
| `delay2_k6` | (Smear / Slice Size) | Delay Copy 2: fifth knob | per type | as the main block |
| `delay3_k6` | (Smear / Slice Size) | Delay Copy 3: fifth knob | per type | as the main block |
