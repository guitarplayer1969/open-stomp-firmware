/* Your HX One preset "Ampeg Scrambler" (Ampeg Scrambler Bass Overdrive): values 1.0, 1.0, 0.43, 0.6. Our own bass overdrive that keeps the lows (a clean low blend) while the highs drive. Knobs as on the real pedal: Drive, Blend, Tone, Level. The match of your numbers to knobs is our approximation. */
#pragma once
#include "../../drive_core.h"

struct AmpegScrambler : os::Effect<AmpegScrambler> {
    static constexpr os::Info info = os::Info{"Ampeg Scrambler", os::Kind::Drive}.id("mh.hx-ampeg-scrambler").author("Michael H.");
    os::Knob drive{"Drive", 0.0f, 1.0f, 1.0f};
    os::Knob blend{"Blend", 0.0f, 1.0f, 1.0f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.43f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.6f};
    mh::DriveCore core;
    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 80; c.keep = 0.2f; c.gain_db = os::lin(drive, 6, 40); c.lp_pre_hz = 12000;
        c.knee_p = c.knee_n = 0.25f; c.post = 1; c.treble_db = os::lin(tone, -10, 10); c.bass_db = 0;
        c.low_blend = os::lin(blend, 0.8f, 0.0f); c.low_hz = 140;
        c.out_db = os::lin(level, -15, 9) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(AmpegScrambler)
