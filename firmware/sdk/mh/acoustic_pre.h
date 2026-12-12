/* Acoustic Pre, on the SDK: ported from the custom build (Para DI style; notch for feedback; our own code). */
#pragma once
#include "drive_core.h"

struct AcousticPre : os::Effect<AcousticPre> {
    static constexpr os::Info info = os::Info{"Acoustic Pre", os::Kind::Drive}.id("mh.acoustic-pre").author("Michael H.");
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.3f};
    os::Knob volume{"Volume", 0.0f, 1.0f, 0.6f};
    os::Knob bass{"Bass", 0.0f, 1.0f, 0.5f};
    os::Knob mid{"Mid", 0.0f, 1.0f, 0.5f};
    os::Knob midfreq{"Mid Freq", 0.0f, 1.0f, 0.5f};
    os::Knob presence{"Presence", 0.0f, 1.0f, 0.5f};
    os::Knob treble{"Treble", 0.0f, 1.0f, 0.5f};
    os::Knob notch{"Notch", 0.0f, 1.0f, 0.0f};
    mh::DriveCore core;

    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 20; c.keep = 0; c.gain_db = os::lin(gain, 0, 12); c.knee_p = c.knee_n = 0.95f; c.post = 3;
        c.bass_db = os::lin(bass, -12, 12); c.mid_db = os::lin(mid, -12, 12); c.mid_hz = 200.0f * os::exp2(midfreq * 4.0f);
        c.pres_db = os::lin(presence, -12, 12); c.treble_db = os::lin(treble, -12, 12);
        c.notch_hz = notch < 0.02f ? 0.0f : 98.0f * os::exp2(notch * 1.33f);      /* 98 .. 247 Hz; off at 0 */
        c.out_db = os::lin(volume, -18, 12) - 0.3f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(AcousticPre)
