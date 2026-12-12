/* Boost, on the SDK: ported from the custom build's Boost drive (our own code). Clean boost, a touch of sparkle. */
#pragma once
#include "drive_core.h"

struct Boost : os::Effect<Boost> {
    static constexpr os::Info info = os::Info{"Boost", os::Kind::Drive}.id("mh.boost").author("Michael H.");
    os::Knob gain{"Gain Boost", 0.0f, 1.0f, 0.5f};
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.5f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 30; c.keep = 0; c.gain_db = os::lin(gain, 0, 20); c.knee_p = c.knee_n = 0.9f;
        c.post = 1; c.bass_db = 1.5f; c.treble_db = 1.5f;
        c.out_db = os::lin(volume, -18, 12) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(Boost)
