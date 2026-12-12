/* Ice Delay, on the SDK: a delay whose repeats are pitch shifted. Two heads sweep through the line at the pitch ratio,
 * crossfaded; each repeat is shifted again, so the interval stacks (+12 climbs an octave a repeat). Interval is in
 * semitones (-12 .. +24), Blend mixes the shifted repeats into the plain ones, Slice (20 .. 200 ms) is the length of each
 * sweep. Ported from our build's Ice delay; our own code. */
#pragma once
#include "dly_common.h"

struct IceDelay : os::Effect<IceDelay> {
    static constexpr os::Info info = os::Info{"Ice", os::Kind::Delay}.id("mh.ice").author("Michael H.").ring_out();
    os::Knob time{"Time", 20.0f, 2000.0f, 500.0f, os::Unit::ms, os::Taper::Log, os::Glide::None};
    os::Knob note{"Note", mh::NOTE_NAMES, 6, 0};
    os::Knob feedback{"Feedback", 0.0f, 0.95f, 0.4f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob interval{"Interval", -12.0f, 24.0f, 12.0f, os::Unit::Semitones};
    os::Knob blend{"Blend", 0.0f, 1.0f, 0.6f, os::Unit::Percent};
    os::Knob slice{"Slice", 20.0f, 200.0f, 80.0f, os::Unit::ms};

    os::Ring line;
    float d = -1.0f, target = 0.0f, glide = 0.0f, ph = 0.0f, ice_r = 1.0f, ice_s = 3840.0f, ice_b = 0.0f;

    void init(os::Host &h) { line.init(h, 1u << 18); glide = 1.0f / (0.25f * fs()); }
    void block()
    {
        float ms = (int)(note.value() + 0.5f) > 0 ? mh::note_to_ms((int)(note.value() + 0.5f), bpm()) : (float)time;
        target = os::clamp(ms, 20.0f, 2000.0f) * 0.001f * fs();
        if (d < 0.0f) d = target;
        ice_r = os::exp2(os::clamp(interval, -12.0f, 24.0f) * (1.0f / 12.0f));
        ice_b = os::clamp(blend, 0.0f, 1.0f);
        float dv = ice_r > 1.0f ? ice_r - 1.0f : 1.0f - ice_r, sl = os::clamp(slice, 20.0f, 200.0f) * 0.001f * fs();
        float lim = dv > 0.001f ? 2.0f * (d - 2.0f) / dv : sl;   /* (the sweep must fit inside the delay time) */
        ice_s = sl < lim ? sl : lim;
        if (ice_s < 64.0f) ice_s = 64.0f;
    }
    float sample(float in)
    {
        float fb = ramp(feedback), level = ramp(mix);
        d += (target - d) * glide;
        ph += 1.0f / ice_s;
        if (ph >= 1.0f) ph -= 1.0f;
        float p2 = ph + 0.5f >= 1.0f ? ph - 0.5f : ph + 0.5f;
        float a = 2.0f * ph - 1.0f, w1 = 1.0f - (a < 0.0f ? -a : a), w2 = 1.0f - w1;
        float sw = (ice_r - 1.0f) * ice_s, h1 = d + sw * (0.5f - ph), h2 = d + sw * (0.5f - p2);
        float eu = line.read(d), es = line.read(h1 < 2.0f ? 2.0f : h1) * w1 + line.read(h2 < 2.0f ? 2.0f : h2) * w2;
        float e = eu + (es - eu) * ice_b;                       /* (each repeat is shifted again: the interval stacks) */
        line.push(in + fb * e);
        return e * level;
    }
};
OS_EFFECT(IceDelay)
