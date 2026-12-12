/* Ross Comp, on the SDK: ported from the custom build (Ross / Dyna Comp style compressor; our own code). */
#pragma once
#include "drive_core.h"

struct RossComp : os::Effect<RossComp> {
    static constexpr os::Info info = os::Info{"Ross Comp", os::Kind::Drive}.id("mh.ross-comp").author("Michael H.");
    os::Knob sens{"Sensitivity", 0.0f, 1.0f, 0.5f};
    os::Knob ratio{"Ratio", 0.0f, 1.0f, 0.5f};
    os::Knob attack{"Attack", 0.0f, 1.0f, 0.3f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.6f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.comp = true; c.thr_db = os::lin(sens, -6, -44); c.ratio = 1.5f * os::exp2(ratio * 3.7f); c.knee_db = 6;
        c.att_ms = 0.5f * os::exp2(attack * 5.9f); c.rel_ms = 150;
        c.makeup_db = -c.thr_db * (1 - 1 / c.ratio) * 0.55f; c.lp_fix_hz = 12000; c.out_db = os::lin(level, -18, 12);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(RossComp)
