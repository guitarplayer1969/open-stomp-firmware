/* Your HX One preset "EP Boost WT" (Kinky Boost, the Xotic EP Booster): Boost 0.2. Our own clean boost in the Echoplex-preamp style: up to
 * +20 dB with a little warmth and a low-mid body, and little clipping until pushed. Bright lifts the top. The two other values
 * stored in the preset are not reproduced. */
#pragma once
#include "../../drive_core.h"

struct EpBoost : os::Effect<EpBoost> {
    static constexpr os::Info info = os::Info{"EP Boost", os::Kind::Drive}.id("mh.hx-ep-boost").author("Michael H.");
    static constexpr const char *BR[2] = {"Off", "On"};
    os::Knob boost{"Boost", 0.0f, 1.0f, 0.2f};
    os::Knob bright{"Bright", BR, 2, 1};
    os::Knob level{"Level", 0.0f, 1.0f, 0.5f};
    mh::DriveCore core;
    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 40; c.keep = 1.0f; c.gain_db = os::lin(boost, 0, 20); c.lp_pre_hz = 16000;
        c.knee_p = c.knee_n = 0.8f; c.bias = 0.02f; c.post = 1;
        c.bass_db = 2.0f; c.treble_db = bright.value() > 0.5f ? 3.0f : -1.0f;
        c.out_db = os::lin(level, -12, 6) - 0.3f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(EpBoost)
