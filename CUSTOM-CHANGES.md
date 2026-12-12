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
| 14 | Ratt2 | Distortion, Filter, Volume |
| 15 | Muff | Volume, Tone, Sustain |
| 16 | Boost | Gain, Volume |
| 17 | Timmy | Volume, Gain, Bass, Treble |
| 18 | Studio Pre | Gain, HPF, LPF, Output |
| 19 | Bass DI | Volume, Bass, Treble, Low Cut (off/on) |
| 20 | Acoustic Pre | Gain, Volume, Bass, Mid, Mid Frequency, Presence, Treble, Notch |
| 21 | JFET Boost | Boost, Level, Tone, Bass |
| 22 | Ross Comp | Sensitivity, Ratio, Attack, Level (release fixed at 150 ms) |

**Delay:** type 5 **Vintage digital** (Feedback, Mix, Grit, Mod, plus Time and Tap Note); the **Analog** type gets a Mod knob
(0 = the old behaviour). `delay_type` is now 0..5.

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

**Footswitches:** long-press actions and a long-press time; **Presets: first / last** range for next/previous preset (global);
per-preset footswitch and tempo settings (`pfs_*`, `ptempo_*`); "Delay: next subdivision" as a footswitch action.

**Tap tempo / display:** a BPM splash on each tap with a line per delay; the bottom bar shows the tap tempo and a beat dot; the
Delay tile on Home shows its subdivision (for example `Tape 1/8`) while it follows the tapped tempo.

**Home screen:** the preset number now sits in front of the name; an **output meter** across the top (average level: 0 dB = −18 dBFS,
green to 0, yellow to +3, red above, black markers, red clip light on real peaks; switch: Settings › Display › Output Meter);
unused scenes are dimmed, the active scene is a larger yellow box, and a short **SCENE n** splash shows on a scene change
(Settings › Display › Scene Splash).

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
   keys and **Scenes Used** are *not* scene-able values (they are per preset); everything else follows the existing scene rules.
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
3. In the simulator the DSP never runs, so the new **Output Meter** stays at its floor and the Delay tile's subdivision (which needs a tapped tempo) only
   shows if the page sends tap-tempo presses. The Settings › Display › Output Meter / Scene Splash switches work as on the pedal.
4. Anything on the website that lists drive types, delay types or reverb types by name needs the new names (tables above).

**Frank's next step, as Michael described it:** loading effects into the pedal from the browser, starting from base templates of other
pedals. For that, the pedal-side pieces here are: stable key names for every knob, a type list per block (`od_type`, `delay_type`,
`rev_type`) that a template can select, and per-type knob pages, so a template only has to name a type and set its knobs.

## Parameter reference: how each control is stored, shown and what it does

For the browser, where there is room to explain. Most knobs are stored as a number from 0 to 1 and the pedal *shows* them differently; a
browser control should show what the pedal shows.

**How values are shown**

| Pedal shows | Stored as | Browser control |
|---|---|---|
| Knob 0.0 to 10.0 | 0..1 (shown ×10, one decimal) | a knob or slider labelled 0–10 |
| Percent | 0..1 (shown ×100) | a slider labelled 0–100 % |
| dB | dB (whole steps) | slider in dB, 0 = unchanged for Level rows |
| ms / Hz | the real value (Hz and delay time on a log or free scale) | slider with units |
| Low Cut / High Cut | Hz: 20..1000 and 1000..20000 | log slider; the end stops (20 Hz / 20 kHz) read **Off** |
| Decay | 0..1 | **seconds, from the table below** (not the 0..1 value) |
| List | whole number 0, 1, 2 … | drop-down with the names |

**Drive / comp types** (all knobs 0 to 10; each type remembers its own knob settings; level at noon is about the same as bypass).

| Type | Knob | What it does |
|---|---|---|
| DS1 | Gain, Tone, Volume | Boss DS-1 style hard clipping; Tone goes from bassy to bright |
| TS9 | Drive, Tone, Level | Tube Screamer style: mid hump, soft clipping |
| BD2 | Level, Tone, Gain | Blues Driver style: full range, amp-like |
| Klone | Volume, Drive, Tone | Klon style: clean plus clipped blend; less clean as Drive goes up |
| Ratt2 | Distortion, Filter, Volume | RAT style, high gain; Filter turned up = darker |
| Muff | Volume, Tone, Sustain | Big Muff style fuzz with a mid scoop |
| Boost | Gain boost, Volume | clean boost |
| Timmy | Volume, Gain, Bass, Treble | transparent drive; Bass and Treble only cut |
| Studio Pre | Gain, High-Pass Filter, Low-Pass Filter, Output | microphone-preamp style: Gain drives it, the two filters trim the low and high ends (0–10, not Hz), Output Level |
| Bass DI | Volume, Bass, Treble, Low Cut (Off/On) | bass preamp/DI; the bass shelf corner is 100 Hz |
| Acoustic Pre | Gain, Volume, Bass, Mid, Mid Frequency, Presence, Treble, Notch (0 = off) | acoustic preamp/DI: Mid freq sweeps the mid band, Presence is a 9 kHz shelf, Notch is a notch filter (0 = off; its depth is my own choice) |
| JFET Boost | Boost, Level, Tone, Bass | smooth, slightly compressed, warm boost |
| Ross Comp | Sensitivity, Ratio, Attack, Level | Dyna-Comp style compressor: Sensitivity = how much of the signal is squeezed; Ratio about 1.5:1 to 19:1; Attack about 0.5 to 30 ms; Level = make-up/output; release is fixed at 150 ms. With Ratio low it works as a boost. |

**Delay** (every type also has Time 20–2000 ms, Tap Note, and Level −12 to +12 dB; Feedback and Mix are percent).

| Type | Knobs | Notes |
|---|---|---|
| Digital, Reverse | Feedback, Mix | Feedback up to 95 % |
| Analog | Feedback (to 105 %), Mix, Tone, **Modulation** | Modulation 0 = the original light wobble; higher = deeper, faster chorus on the repeats |
| Tape | Feedback (to 105 %), Mix, Wow and Flutter, Age | |
| Modulation | Feedback, Mix, Rate (0.1–3 Hz), Depth | |
| **Vintage digital** | Feedback, Mix, **Grit**, **Modulation** | Grit 0 = clean 24-bit / 48 kHz; turning it up lowers bit depth and sample rate together, down to about 8-bit / 8 kHz. Modulation = chorus on the repeats |

Tap Note list (`delay_note`): 0 = 1/4, 1 = Dotted 1/8, 2 = 1/8, 3 = 1/8 triplet, 4 = 1/16; the delay time is the tapped beat times 1, 0.75, 0.5, 1/3, 0.25.

**Reverb** (every type has Mix in percent, Tone 0–10, Low Cut and High Cut, Level; the knobs by type are Room: Decay, Tone, Mix; Hall/Plate: Decay, Pre-Delay, Tone, Mix; Spring: Decay, Tone, Mix; Shimmer: Decay, Shimmer %, Tone, Mix; **Cloud**: Decay, Pre-Delay, Mix, Tone, Low End, Diffusion, Modulation).
**Decay is shown in seconds**, read from this table (the knob at 0, 10, 20 … 100 %; the pedal interpolates between steps):

| Type | 0 % | 10 | 20 | 30 | 40 | 50 | 60 | 70 | 80 | 90 | 100 % |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Room | 0.7 | 0.7 | 0.8 | 0.9 | 1.1 | 1.3 | 1.6 | 2.1 | 2.7 | 4.3 | 9.9 |
| Hall | 0.8 | 1.1 | 1.5 | 2.1 | 2.9 | 4.0 | 5.5 | 7.6 | 10.5 | 14.5 | 20 |
| Plate | 1.2 | 1.4 | 1.6 | 2.0 | 2.4 | 3.0 | 3.8 | 5.0 | 7.2 | 12.6 | 41 |
| Spring | 0.4 | 0.4 | 0.5 | 0.6 | 0.7 | 0.8 | 1.0 | 1.2 | 1.6 | 2.4 | 4.5 |
| Shimmer | 1.2 | 1.4 | 1.6 | 1.8 | 2.1 | 2.5 | 3.0 | 3.6 | 4.4 | 5.6 | 7.9 |
| Cloud | 1.5 | 2.0 | 2.7 | 3.7 | 5.0 | 6.7 | 9.0 | 12.2 | 16.4 | 22.2 | 30 |

Hall and Cloud show their design time; the others are bench-measured (low-frequency tail to −60 dB) and approximate. The highs die away sooner than the number
suggests (that is what Tone is for). The Hall's Decay used to top out near 8 s; the knob's curve is stretched, so an old preset's Hall is longer than before.
Cloud: Pre-Delay 0–99 ms; Low End = how much bass the tail keeps; Diffusion low = grainy, separate particles, high = smooth wash; Modulation = how much the tail drifts. **Low Cut / High Cut** filter the reverb's own sound (12 dB/oct).

**Levels and scenes.** Level rows (Mod, Delay, Reverb and their copies) are −12 to +12 dB, 0 = unchanged. On the Preset page: Output Level (a live meter: the chain's *average* level, 0 dB = −18 dBFS; green up to 0, yellow to +3, red above; a separate red clip light on real peaks — in the browser it can be a meter or left out, the simulator has no audio), Preset Level and Scene 1–4 Level (−12 to +12 dB; each scene's level adds to the preset's), and **Scenes Used** 1–4 (next/previous scene wraps after that many; scene 1 is always the first).

**Cab Length** and the footswitch/settings options are described in the sections above; "Preset Starts In" has the values Presets, Scenes, Stomp, Looper and Keep current mode (do not change the mode).

**Footswitch actions** are the things a footswitch can do when it is pressed (or held, for the long-press ones): Previous Preset, Next Preset, a block on/off
(Gate, Drive/Comp, Amp, Cab, EQ, Mod, Delay, Reverb …), Tap Tempo, Previous Scene, Next Scene, Scene 1–4, Looper: Record / Play / Overdub, Looper: Stop / Play,
and Delay: Next Subdivision. In `pfs_l`, `pfs_r`, `pfs_hl` and `pfs_hr` an action is stored as a whole number that indexes this list on the pedal.

## Next up

**Stereo**, built so mono stays the default: a Mono/Stereo choice per Mod, Delay and Reverb block, a Spread control, an optional Delay
left/right time ratio, and a stereo reverb that takes both sides of a stereo delay. After that, parallel paths with a Balance/Pan control.
These need more code space (now available) and new keys — I will list them here when they exist.

## Full list of new keys, with spelled-out names

The pedal's small screen abbreviates; **the browser should use the spelled-out name** (Modulation, not Mod; High-pass filter, not HPF; Wow and flutter, not Wow/flutter). Drive knobs are stored 0..1 and shown 0.0–10.0.

| key | label on the pedal | spelled out for the browser | stored range | shown as |
|---|---|---|---|---|
| `pfs_on` | Switches for | Preset: Use This Preset's Own Footswitch Settings | 0/1 | This preset / Global |
| `pfs_mode` | Preset starts in | Preset: Footswitch Mode the Preset Starts in (Presets, Scenes, Stomp, Looper, Keep current mode) | 0..4 | list |
| `pfs_l` | Left footswitch | Preset: Left Footswitch Action | 0..40 | list of actions |
| `pfs_r` | Right footswitch | Preset: Right Footswitch Action | 0..40 | list of actions |
| `pfs_hl` | Left long press | Preset: Left Footswitch Long-Press Action | 0..41 | list of actions (0 = Nothing) |
| `pfs_hr` | Right long press | Preset: Right Footswitch Long-Press Action | 0..41 | list of actions (0 = Nothing) |
| `ptempo_on` | Tempo | Preset: Use This Preset's Own Tempo (Global or This preset) | 0/1 | This preset / Global |
| `ptempo_bpm` | Tempo | Preset: Tempo in Beats per Minute | 40..240 | BPM |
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
| `studio_gain` | Gain | Studio Pre (microphone Preamp): Gain | 0..1 | 0.0–10.0 |
| `studio_hpf` | HPF | Studio Pre (microphone Preamp): High-Pass Filter | 0..1 | 0.0–10.0 |
| `studio_lpf` | LPF | Studio Pre (microphone Preamp): Low-Pass Filter | 0..1 | 0.0–10.0 |
| `studio_output` | Output | Studio Pre (microphone Preamp): Output | 0..1 | 0.0–10.0 |
| `bassdi_volume` | Volume | Bass DI (bass Preamp): Volume | 0..1 | 0.0–10.0 |
| `bassdi_bass` | Bass | Bass DI (bass Preamp): Bass | 0..1 | 0.0–10.0 |
| `bassdi_treble` | Treble | Bass DI (bass Preamp): Treble | 0..1 | 0.0–10.0 |
| `bassdi_lowcut` | Low cut | Bass DI (bass Preamp): Low-Cut Filter | 0..1 | Off / On |
| `acpre_gain` | Gain | Acoustic Pre (acoustic-Guitar Preamp): Gain | 0..1 | 0.0–10.0 |
| `acpre_volume` | Volume | Acoustic Pre (acoustic-Guitar Preamp): Volume | 0..1 | 0.0–10.0 |
| `acpre_bass` | Bass | Acoustic Pre (acoustic-Guitar Preamp): Bass | 0..1 | 0.0–10.0 |
| `acpre_mid` | Mid | Acoustic Pre (acoustic-Guitar Preamp): Mid | 0..1 | 0.0–10.0 |
| `acpre_midfreq` | Mid freq | Acoustic Pre (acoustic-Guitar Preamp): Mid Frequency | 0..1 | 0.0–10.0 |
| `acpre_presence` | Presence | Acoustic Pre (acoustic-Guitar Preamp): Presence | 0..1 | 0.0–10.0 |
| `acpre_treble` | Treble | Acoustic Pre (acoustic-Guitar Preamp): Treble | 0..1 | 0.0–10.0 |
| `acpre_notch` | Notch (0 = off) | Acoustic Pre (acoustic-Guitar Preamp): Notch Filter Depth (0 = off) | 0..1 | 0.0–10.0 |
| `jfet_boost` | Boost | JFET Boost: Boost | 0..1 | 0.0–10.0 |
| `jfet_level` | Level | JFET Boost: Level | 0..1 | 0.0–10.0 |
| `jfet_tone` | Tone | JFET Boost: Tone | 0..1 | 0.0–10.0 |
| `jfet_bass` | Bass | JFET Boost: Bass | 0..1 | 0.0–10.0 |
| `ross_sens` | Sensitivity | Ross Comp (compressor): Sensitivity | 0..1 | 0.0–10.0 |
| `ross_ratio` | Ratio | Ross Comp (compressor): Ratio | 0..1 | 0.0–10.0 |
| `ross_attack` | Attack | Ross Comp (compressor): Attack | 0..1 | 0.0–10.0 |
| `ross_level` | Level | Ross Comp (compressor): Level | 0..1 | 0.0–10.0 |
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
