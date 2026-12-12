/* JFET Boost, on the SDK: ported from the custom build (smooth, slightly compressed, warm; our own code). */
#pragma once
#include "drive_core.h"

struct JfetBoost : os::Effect<JfetBoost> {
    static constexpr os::Info info = os::Info{"JFET Boost", os::Kind::Drive}.id("mh.jfet-boost").author("Michael H.");
    os::Knob boost{"Boost", 0.0f, 1.0f, 0.5f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.6f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob bass{"Bass", 0.0f, 1.0f, 0.5f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 20; c.keep = 0; c.gain_db = os::lin(boost, 0, 20); c.lp_pre_hz = 14000;
        c.knee_p = c.knee_n = 0.45f; c.bias = 0.06f; c.post = 1;
        c.bass_db = os::lin(bass, -9, 9); c.treble_db = os::lin(tone, -9, 9);
        c.out_db = os::lin(level, -18, 12) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(JfetBoost)
