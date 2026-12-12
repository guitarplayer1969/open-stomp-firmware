/* Ratt2, on the SDK: ported from the custom build's Ratt2 drive (our own code). Big op-amp gain, hard clipping; Filter up = darker. */
#pragma once
#include "drive_core.h"

struct Ratt2 : os::Effect<Ratt2> {
    static constexpr os::Info info = os::Info{"Ratt2", os::Kind::Drive}.id("mh.ratt2").author("Michael H.");
    os::Knob dist{"Dist", 0.0f, 1.0f, 0.5f};
    os::Knob filter{"Filter", 0.0f, 1.0f, 0.5f};
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.5f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {-6.21f, -14.34f, -17.85f, -19.02f, -19.42f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 560; c.keep = 0.35f; c.gain_db = os::lin(dist, 14, 52); c.lp_pre_hz = 5000;
        c.knee_p = c.knee_n = 0.7f; c.post = 0; c.lp_hz = 9000.0f * os::exp2(-filter * 3.6f);
        c.lp_fix_hz = 8000;
        c.out_db = os::lin(volume, -15, 15) + os::table(LOUD, dist);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(Ratt2)
