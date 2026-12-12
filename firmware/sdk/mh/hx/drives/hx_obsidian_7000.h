/* Your HX One preset "Obsidian 7000" (based on the Darkglass Microtubes B7K Ultra): about 13 values, 0.63, 0.59, 0.65 and more. Our approximation of the B7K: Level, Blend, Drive, Bass, Treble, Grunt and Attack on the real pedal; here Drive, Blend (clean lows), Bass, Treble and Level. We matched the first values only, the rest of the preset is not reproduced. */
#pragma once
#include "../../drive_core.h"

struct Obsidian7000 : os::Effect<Obsidian7000> {
    static constexpr os::Info info = os::Info{"Obsidian 7000", os::Kind::Drive}.id("mh.hx-obsidian-7000").author("Michael H.");
    os::Knob drive{"Drive", 0.0f, 1.0f, 0.63f};
    os::Knob blend{"Blend", 0.0f, 1.0f, 0.59f};
    os::Knob bass{"Bass", 0.0f, 1.0f, 0.5f};
    os::Knob treble{"Treble", 0.0f, 1.0f, 0.5f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.65f};
    mh::DriveCore core;
    void init(os::Host &) { core.init(); }
    void knobs_changed()
    {
        mh::Cfg c;
        c.hp_hz = 60; c.keep = 0.3f; c.gain_db = os::lin(drive, 4, 38); c.lp_pre_hz = 10000;
        c.knee_p = c.knee_n = 0.15f; c.post = 1; c.bass_db = os::lin(bass, -12, 12); c.treble_db = os::lin(treble, -12, 12);
        c.low_blend = os::lin(blend, 0.9f, 0.0f); c.low_hz = 130;
        c.out_db = os::lin(level, -15, 9) - 0.5f * c.gain_db;
        core.setup(c, fs());
    }
    void block() { core.glide(glide_k()); }
    void run(const float *x, float *y, int n) { core.run(x, y, n); }
};
OS_EFFECT(Obsidian7000)
