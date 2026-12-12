/* Your HX One preset "Klon" (Minotaur, the Klon Centaur): Gain 0.15, Tone 0.49, Level 0.7; our Klone drive. Our own code. */
#pragma once
#include "../../drive_core.h"

struct HxKlon : os::Effect<HxKlon> {
    static constexpr os::Info info = os::Info{"HxKlon", os::Kind::Drive}.id("mh.hx-klon").author("Michael H.");
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.7f};
    os::Knob drive{"Drive", 0.0f, 1.0f, 0.15f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.49f};
    /* dB to add at the gain knob's 0, 1/4, 1/2, 3/4, 1 so the level at noon matches bypass (measured on the firmware) */
    static constexpr float LOUD[5] = {-3.40f, -7.17f, -11.75f, -15.11f, -17.15f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 400; c.keep = 0.45f; c.gain_db = os::lin(drive, 3, 32); c.lp_pre_hz = 6500;
        c.knee_p = c.knee_n = 0.35f; c.post = 1; c.treble_db = os::lin(tone, -10, 10); c.lp_fix_hz = 10000;
        c.low_blend = os::lin(drive, 0.8f, 0.25f); c.low_hz = 1200;
        c.out_db = os::lin(volume, -15, 15) + os::table(LOUD, drive);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(HxKlon)
