/* Your HX One preset "RAT" (Ratatouille, the RAT): Drive 0.9, Filter 0.5, Level 0.75; our Ratt2 drive. Our own code. */
#pragma once
#include "../../drive_core.h"

struct HxRat : os::Effect<HxRat> {
    static constexpr os::Info info = os::Info{"HxRat", os::Kind::Drive}.id("mh.hx-rat").author("Michael H.");
    os::Knob dist{"Dist", 0.0f, 1.0f, 0.9f};
    os::Knob filter{"Filter", 0.0f, 1.0f, 0.5f};
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.75f};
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
OS_EFFECT(HxRat)
