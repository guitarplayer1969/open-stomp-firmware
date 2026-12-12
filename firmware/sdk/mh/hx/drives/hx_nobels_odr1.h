/* Your HX One preset "Nobels ODR-1" (Prize Drive, the Nobels ODR-1 overdrive): Drive 0.42, Spectrum 0.74, Level 0.4. Our own drive: a
 * mid-focused soft-clipping overdrive; Spectrum tilts the tone from dark to bright. The two switches the preset stores are not
 * reproduced. The order of the three knob values is our reading of the file, not verified. */
#pragma once
#include "../../drive_core.h"

struct NobelsOdr1 : os::Effect<NobelsOdr1> {
    static constexpr os::Info info = os::Info{"Nobels ODR-1", os::Kind::Drive}.id("mh.hx-nobels-odr1").author("Michael H.");
    os::Knob drive{"Drive", 0.0f, 1.0f, 0.42f};
    os::Knob spectrum{"Spectrum", 0.0f, 1.0f, 0.74f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.4f};
    mh::DriveCore core;
    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 180; c.keep = 0.4f; c.gain_db = os::lin(drive, 6, 38); c.lp_pre_hz = 9000;
        c.knee_p = 0.22f; c.knee_n = 0.30f; c.post = 1;
        c.treble_db = os::lin(spectrum, -9, 9); c.bass_db = -0.4f * c.treble_db;
        c.out_db = os::lin(level, -15, 9) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(NobelsOdr1)
