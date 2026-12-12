/* Studio Pre, on the SDK: ported from the custom build (tube mic preamp, Requisite Y7 style; our own code). */
#pragma once
#include "drive_core.h"

struct StudioPre : os::Effect<StudioPre> {
    static constexpr os::Info info = os::Info{"Studio Pre", os::Kind::Drive}.id("mh.studio-pre").author("Michael H.");
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.5f};
    os::Knob hpf{"HPF", 0.0f, 1.0f, 0.2f};
    os::Knob lpf{"LPF", 0.0f, 1.0f, 0.0f};
    os::Knob output{"Output", 0.0f, 1.0f, 0.6f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 20.0f * os::exp2(hpf * 4.3f); c.keep = 0; c.gain_db = os::lin(gain, 0, 24); c.lp_pre_hz = 18000;
        c.knee_p = c.knee_n = 0.5f; c.bias = 0.04f; c.post = 0; c.lp_hz = 20000.0f * os::exp2(-lpf * 4.3f);
        c.out_db = os::lin(output, -18, 12) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(StudioPre)
