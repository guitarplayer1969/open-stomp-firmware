/* Your HX One favorite "KOT - Yellow" (Heir Apparent = the Prince of Tone, the single, softer side of the King of Tone): Gain 0.37,
 * Tone 0.38, Level 0.93, Presence 0.17. Our own drive in the Bluesbreaker style the pedal is built on: the bass rolls off early
 * (a Marshall high-treble voice), a modest gain (about 40 dB at most) into soft clipping, Tone cuts or lifts the treble, Presence
 * adds air at the top. Voltage, Clipping and Gain Mod are not reproduced (this is the soft side). */
#pragma once
#include "../../drive_core.h"

struct KotYellow : os::Effect<KotYellow> {
    static constexpr os::Info info = os::Info{"KoT Yellow", os::Kind::Drive}.id("mh.hx-kot-yellow").author("Michael H.");
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.37f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.38f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.93f};
    os::Knob presence{"Presence", 0.0f, 1.0f, 0.17f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 260; c.keep = 0.35f; c.gain_db = os::lin(gain, 4, 40); c.lp_pre_hz = 10000;
        c.knee_p = c.knee_n = 0.35f; c.post = 3;
        c.treble_db = os::lin(tone, -9, 5); c.pres_db = os::lin(presence, 0, 8);
        c.bass_db = 0; c.mid_db = 0; c.mid_hz = 800; c.notch_hz = 0;
        c.out_db = os::lin(level, -15, 9) - 0.5f * c.gain_db + KOFF;
        core.setup(c, fs());
    }
    static constexpr float KOFF = 0.0f;
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(KotYellow)
