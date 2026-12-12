/* Reverse Smear Delay, on the SDK: two heads reading the line backwards, crossfaded, with Smear on the repeats (it blends in
 * over the first 3 % of the knob, since a reverse has no delay to give back). Ported from our build's Reverse delay. */
#pragma once
#include "dly_common.h"

struct ReverseSmear : os::Effect<ReverseSmear> {
    static constexpr os::Info info = os::Info{"Reverse Smear", os::Kind::Delay}.id("mh.reverse-smear").author("Michael H.").ring_out();
    os::Knob time{"Time", 20.0f, 2000.0f, 400.0f, os::Unit::ms, os::Taper::Log, os::Glide::None};
    os::Knob note{"Note", mh::NOTE_NAMES, 6, 0};
    os::Knob feedback{"Feedback", 0.0f, 0.95f, 0.4f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.4f, os::Unit::Percent};
    os::Knob smear{"Smear", 0.0f, 1.0f, 0.0f, os::Unit::Percent};

    os::Ring line;
    mh::Smear sm;
    float d = -1.0f, target = 0.0f, glide = 0.0f, ph = 0.0f, rw = 0.0f;
    bool son = false;

    void init(os::Host &h) { line.init(h, 1u << 18); sm.init(h); glide = 1.0f / (0.25f * fs()); }
    void block()
    {
        float ms = (int)(note.value() + 0.5f) > 0 ? mh::note_to_ms((int)(note.value() + 0.5f), bpm()) : (float)time;
        target = os::clamp(ms, 20.0f, 2000.0f) * 0.001f * fs();
        if (d < 0.0f) d = target;
        son = sm.block(smear);
        rw = os::clamp(smear * 30.0f, 0.0f, 1.0f);
    }
    float sample(float in)
    {
        float fb = ramp(feedback), level = ramp(mix);
        d += (target - d) * glide;
        ph += 1.0f / (d > 64.0f ? d : 64.0f);
        if (ph >= 1.0f) ph -= 1.0f;
        float p2 = ph + 0.5f >= 1.0f ? ph - 0.5f : ph + 0.5f;
        float a = 2.0f * ph - 1.0f, w1 = 1.0f - (a < 0.0f ? -a : a), w2 = 1.0f - w1;
        float e = line.read(2.0f + 2.0f * d * ph) * w1 + line.read(2.0f + 2.0f * d * p2) * w2;
        if (son) {
            float v = sm.tick(e), w = rw;
            if (sm.fc < mh::Smear::SMX) { float q = (float)sm.fc++ * (1.0f / (float)mh::Smear::SMX); w *= q * q * (3.0f - 2.0f * q); }
            e = v * w + e * (1.0f - w);
        }
        line.push(in + fb * e);
        return e * level;
    }
};
OS_EFFECT(ReverseSmear)
