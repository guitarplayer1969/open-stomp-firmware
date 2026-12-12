/* Your HX One preset "Plumes" (Pillars, based on the EarthQuaker Devices Plumes): values 0.47, 0.62, 0.2, 0. Our own Plumes-style overdrive (Tube Screamer family, with the real pedal's Level, Tone, Gain and three clipping modes). Mapping of the four numbers: Level 0.47, Tone 0.62, Gain 0.2, Mode 0 = our approximation. */
#pragma once
#include "../../drive_core.h"

struct Plumes : os::Effect<Plumes> {
    static constexpr os::Info info = os::Info{"Plumes", os::Kind::Drive}.id("mh.hx-plumes").author("Michael H.");
    os::Knob level{"Level", 0.0f, 1.0f, 0.47f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.62f};
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.2f};
    mh::DriveCore core;
    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 180; c.keep = 0.4f; c.gain_db = os::lin(gain, 4, 38); c.lp_pre_hz = 9500;
        c.knee_p = c.knee_n = 0.3f; c.post = 1; c.treble_db = os::lin(tone, -9, 9); c.bass_db = -0.3f * c.treble_db;
        c.out_db = os::lin(level, -15, 9) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(Plumes)
