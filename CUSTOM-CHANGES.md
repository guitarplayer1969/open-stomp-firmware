# Custom additions on Open Stomp 1.0.1

**Status: built and passes the project's test suite (built with Arm GNU Toolchain 15.3.Rel1), but NOT yet
tested on a real pedal.** The drive voicings, the Cloud reverb and the Vintage digital delay are first passes
tuned by measurement, not by ear.

All DSP written from scratch (GPL-3.0, like the rest of the project). No code from SORAN or Strymon.

- **OD/FX: 8 more types** (18 in all): DS1, TS9, BD2, Klone, Ratt2, Muff, Boost, Timmy. Level-matched at noon.
- **Reverb: new "Cloud" type** (ambient, BigSky-Cloud-style): Decay (1.5 to 30 s), Pre-delay, Mix, Tone,
  Low end, Diffusion, Mod.
- **Reverb, every type: Low cut and High cut** (12 dB/oct, Off at the ends); **Hall Decay now reaches about 20 s**.
- **Delay: Analog gets a Mod knob** (0 = the old sound); **new "Vintage digital" type**: Feedback, Mix, Grit
  (bit depth and sample rate together), Mod.
- **Tap tempo:** a large BPM readout for about 2 s on each tap (with the Tap note and delay time); the delay
  tile shows the Tap note; changing the Tap note re-times the delay at once while a tempo is tapped.

Notes: preset keys are now 309 (emu_flash's count is updated); a CC mapped to the delay type spreads over six
types; code memory is nearly full (about 400 bytes free), so some rarely-run setup code is compiled with
`optimize("Os")`. The Manager's hard-coded type lists will need the new types added.
