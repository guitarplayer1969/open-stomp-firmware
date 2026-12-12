/* Your HX One preset "KoT Yellow / KOT - Yellow" (Heir Apparent = Analogman Prince of Tone, the single side of the King of Tone). Our own drive in the
 * Bluesbreaker style the pedal is built on: bass rolls off early, modest gain (about 40 dB at most), Tone cuts or lifts the treble,
 * Presence adds air. Clipping: Overdrive (soft), Distortion (hard) or Boost (clean). Gain Mod adds a little more gain and low-mid
 * body. Voltage: 9 V clips earlier and softer, 18 V has more headroom. The Clipping list order and what Gain Mod does are our
 * reading of the knob values, not verified. Saved settings: Gain 0.37, Tone 0.39, Presence 0.17, Level 0.92, Clipping Overdrive, Voltage 18 V. */
#pragma once
#include "../../drive_core.h"

struct KotYellow : os::Effect<KotYellow> {
    static constexpr os::Info info = os::Info{"KoT Yellow", os::Kind::Drive}.id("mh.hx-kot-yellow").author("Michael H.");
    static constexpr const char *CL[3] = {"Overdrive", "Distortion", "Boost"};
    static constexpr const char *GM[2] = {"Off", "On"};
    static constexpr const char *VO[2] = {"9 V", "18 V"};
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.37f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.39f};
    os::Knob presence{"Presence", 0.0f, 1.0f, 0.17f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.92f};
    os::Knob clipping{"Clipping", CL, 3, 0};
    os::Knob gmod{"Gain Mod", GM, 2, 0};
    os::Knob voltage{"Voltage", VO, 2, 1};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        int cl = (int)(clipping.value() + 0.5f), gm = (int)(gmod.value() + 0.5f), hv = (int)(voltage.value() + 0.5f);
        c.hp_hz = 260; c.keep = gm ? 0.55f : 0.35f; c.gain_db = os::lin(gain, 4, 40) + (gm ? 4.0f : 0.0f) + (cl == 1 ? 4.0f : 0.0f);
        c.lp_pre_hz = 10000;
        float kn = cl == 0 ? 0.35f : cl == 1 ? 0.08f : 0.92f;
        if (cl != 2) kn += hv ? 0.08f : -0.06f;
        c.knee_p = c.knee_n = os::clamp(kn, 0.02f, 0.95f);
        c.bias = (!hv && cl != 2) ? 0.03f : 0.0f;
        c.post = 3;
        c.treble_db = os::lin(tone, -9, 5); c.pres_db = os::lin(presence, 0, 8);
        c.bass_db = 0; c.mid_db = gm ? 3.0f : 0.0f; c.mid_hz = 500; c.notch_hz = 0;
        c.out_db = os::lin(level, -15, 9) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(KotYellow)
