/* Your HX One preset "KWB" (Benadrian Kowloon Walled Bunny): values 0.34, 1, 2, 0.006, -0.861, 0.88, 0. Our own Bunny-style overdrive: tight, mid-forward, with a Gain, Tone, Level and a Mid Shape switch. How your seven numbers map to the knobs is our approximation: Gain 0.34, Tone 0.5, Level 0.88 are our best guess. */
#pragma once
#include "../../drive_core.h"

struct Kwb : os::Effect<Kwb> {
    static constexpr os::Info info = os::Info{"KWB", os::Kind::Drive}.id("mh.hx-kwb").author("Michael H.");
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.34f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.88f};
    mh::DriveCore core;
    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 200; c.keep = 0.3f; c.gain_db = os::lin(gain, 6, 42); c.lp_pre_hz = 8000;
        c.knee_p = 0.18f; c.knee_n = 0.22f; c.post = 3; c.mid_db = 4.0f; c.mid_hz = 900;
        c.treble_db = os::lin(tone, -9, 7); c.bass_db = -2.0f; c.pres_db = 0; c.notch_hz = 0;
        c.out_db = os::lin(level, -15, 9) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(Kwb)
