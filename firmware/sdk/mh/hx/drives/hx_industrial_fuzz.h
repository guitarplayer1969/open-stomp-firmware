/* Your HX One preset "Industrial Fuzz" (based on the Z.Vex Fuzz Factory): values 0.56, 0.52, 1.0, 0.73, 0, 0.74. Our own fuzz, knobs laid out like the real pedal (Volume, Gate, Compression, Drive, Stability); the match of your six numbers to these knobs is our approximation. Gate sets how much the fuzz starves and sputters, Compression adds squash, Stability moves it from stable to wild and gated. */
#pragma once
#include "../../drive_core.h"

struct IndustrialFuzz : os::Effect<IndustrialFuzz> {
    static constexpr os::Info info = os::Info{"Industrial Fuzz", os::Kind::Drive}.id("mh.hx-industrial-fuzz").author("Michael H.");
    os::Knob vol{"Volume", 0.0f, 1.0f, 0.74f};
    os::Knob gate{"Gate", 0.0f, 1.0f, 0.56f};
    os::Knob comp{"Compression", 0.0f, 1.0f, 0.52f};
    os::Knob drive{"Drive", 0.0f, 1.0f, 0.73f};
    os::Knob stab{"Stability", 0.0f, 1.0f, 1.0f};
    mh::DriveCore core;
    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 120; c.keep = 0.2f; c.gain_db = os::lin(drive, 18, 52) + os::lin(comp, 0, 8); c.lp_pre_hz = 9000;
        c.knee_p = 0.02f; c.knee_n = os::lin(gate, 0.25f, 0.02f); c.bias = os::lin(gate, 0.0f, 0.25f) * (1.0f - 0.5f * stab); c.post = 1;
        c.bass_db = 2.0f; c.treble_db = -3.0f; c.lp_fix_hz = os::lin(stab, 4500, 8000);
        c.out_db = os::lin(vol, -24, 6) - 0.4f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(IndustrialFuzz)
