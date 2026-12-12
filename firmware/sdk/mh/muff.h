/* Muff, on the SDK: ported from the custom build's Muff drive (our own code). Cascaded fuzz, scooped tone. */
#pragma once
#include "drive_core.h"

struct Muff : os::Effect<Muff> {
    static constexpr os::Info info = os::Info{"Muff", os::Kind::Drive}.id("mh.muff").author("Michael H.");
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.5f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob sustain{"Sustain", 0.0f, 1.0f, 0.5f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {-14.21f, -16.70f, -18.25f, -19.15f, -19.66f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 60; c.keep = 0.85f; c.gain_db = os::lin(sustain, 20, 48); c.lp_pre_hz = 4500;
        c.knee_p = c.knee_n = 0.15f; c.bias = 0.03f; c.post = 1;
        c.bass_db = os::lin(tone, 8, -6); c.treble_db = os::lin(tone, -6, 9); c.lp_fix_hz = 6000;
        c.out_db = os::lin(volume, -15, 15) + os::table(LOUD, sustain);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(Muff)
