/* DS1, on the SDK: ported from the custom build's DS1 drive (our own code). Transistor + op-amp, hard diodes to ground. */
#pragma once
#include "drive_core.h"

struct DS1 : os::Effect<DS1> {
    static constexpr os::Info info = os::Info{"DS1", os::Kind::Drive}.id("mh.ds1").author("Michael H.");
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.5f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.5f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {-7.51f, -14.42f, -17.68f, -19.05f, -19.68f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 100; c.keep = 0.35f; c.gain_db = os::lin(gain, 10, 44); c.lp_pre_hz = 8000;
        c.knee_p = c.knee_n = 0.6f; c.post = 1;
        c.bass_db = os::lin(tone, 6, -4); c.treble_db = os::lin(tone, -10, 9); c.lp_fix_hz = 6500;
        c.out_db = os::lin(volume, -15, 15) + os::table(LOUD, gain);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(DS1)
