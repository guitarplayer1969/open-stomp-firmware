/* BD2, on the SDK: ported from the custom build's BD2 drive (our own code). Full range, amp-like, a bit lopsided. */
#pragma once
#include "drive_core.h"

struct BD2 : os::Effect<BD2> {
    static constexpr os::Info info = os::Info{"BD2", os::Kind::Drive}.id("mh.bd2").author("Michael H.");
    os::Knob level{"Level", 0.0f, 1.0f, 0.5f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.5f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {-2.65f, -10.11f, -14.88f, -17.58f, -18.98f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 80; c.keep = 0.55f; c.gain_db = os::lin(gain, 4, 40); c.lp_pre_hz = 9000;
        c.knee_p = 0.25f; c.knee_n = 0.2f; c.bias = 0.04f; c.post = 1;
        c.bass_db = 1.0f; c.treble_db = os::lin(tone, -9, 9); c.lp_fix_hz = 9500;
        c.out_db = os::lin(level, -15, 15) + os::table(LOUD, gain);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(BD2)
