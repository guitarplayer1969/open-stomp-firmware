/* Bass DI, on the SDK: ported from the custom build (tube bass DI, Noble style; Low Cut above half = 90 Hz; our own code). */
#pragma once
#include "drive_core.h"

struct BassDI : os::Effect<BassDI> {
    static constexpr os::Info info = os::Info{"Bass DI", os::Kind::Drive}.id("mh.bass-di").author("Michael H.");
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.5f};
    os::Knob bass{"Bass", 0.0f, 1.0f, 0.5f};
    os::Knob treble{"Treble", 0.0f, 1.0f, 0.5f};
    os::Knob lowcut{"Low Cut", 0.0f, 1.0f, 0.0f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = lowcut > 0.5f ? 90.0f : 20.0f; c.keep = 0; c.gain_db = os::lin(volume, 0, 20); c.lp_pre_hz = 20000;
        c.knee_p = c.knee_n = 0.6f; c.bias = 0.03f; c.post = 1;
        c.bass_db = os::lin(bass, -12, 18); c.treble_db = os::lin(treble, -12, 20);
        c.out_db = os::lin(volume, -20, 0);
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(BassDI)
