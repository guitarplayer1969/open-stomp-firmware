/* Timmy, on the SDK: ported from the custom build's Timmy drive (our own code). Transparent; a cut-only EQ. */
#pragma once
#include "drive_core.h"

struct Timmy : os::Effect<Timmy> {
    static constexpr os::Info info = os::Info{"Timmy", os::Kind::Drive}.id("mh.timmy").author("Michael H.");
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.5f};
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.5f};
    os::Knob bass{"Bass", 0.0f, 1.0f, 0.5f};
    os::Knob treble{"Treble", 0.0f, 1.0f, 0.5f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {4.15f, -4.77f, -11.75f, -15.78f, -17.87f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 400; c.keep = os::lin(bass, 0.15f, 1); c.gain_db = os::lin(gain, 0, 36); c.lp_pre_hz = 12000;
        c.knee_p = c.knee_n = 0.3f; c.post = 0; c.lp_hz = 1500.0f * os::exp2(treble * 3.5f);
        c.out_db = os::lin(volume, -15, 15) + os::table(LOUD, gain);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(Timmy)
