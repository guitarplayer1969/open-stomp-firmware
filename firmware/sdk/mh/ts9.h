/* TS9, on the SDK: ported from the custom build's TS9 drive (our own code). Mid hump, soft feedback diodes. */
#pragma once
#include "drive_core.h"

struct TS9 : os::Effect<TS9> {
    static constexpr os::Info info = os::Info{"TS9", os::Kind::Drive}.id("mh.ts9").author("Michael H.");
    os::Knob drive{"Drive", 0.0f, 1.0f, 0.5f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.5f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {5.65f, -1.86f, -8.12f, -12.78f, -15.85f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 720; c.keep = 0.2f; c.gain_db = os::lin(drive, 6, 40); c.lp_pre_hz = 5500;
        c.knee_p = c.knee_n = 0.05f; c.post = 0; c.lp_hz = 1000.0f * os::exp2(tone * 2.9f);
        c.lp_fix_hz = 8000;
        c.out_db = os::lin(level, -15, 15) + os::table(LOUD, drive);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(TS9)
