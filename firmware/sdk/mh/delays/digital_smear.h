/* Digital Smear Delay, on the SDK: a clean digital delay whose repeats can be blurred (Smear). Ported from our build's
 * Digital delay with Smear; our own code. */
#pragma once
#include "dly_common.h"

struct DigitalSmear : os::Effect<DigitalSmear> {
    static constexpr os::Info info = os::Info{"Digital Smear", os::Kind::Delay}.id("mh.digital-smear").author("Michael H.").ring_out();
    os::Knob time{"Time", 20.0f, 2000.0f, 400.0f, os::Unit::ms, os::Taper::Log, os::Glide::None};
    os::Knob note{"Note", mh::NOTE_NAMES, 6, 0};
    os::Knob feedback{"Feedback", 0.0f, 0.95f, 0.35f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.35f, os::Unit::Percent};
    os::Knob smear{"Smear", 0.0f, 1.0f, 0.0f, os::Unit::Percent};

    os::Ring line;
    mh::Smear sm;
    float d = -1.0f, target = 0.0f, glide = 0.0f, dc = 0.0f;
    bool son = false;

    void init(os::Host &h) { line.init(h, 1u << 18); sm.init(h); glide = 1.0f / (0.25f * fs()); }
    void block()
    {
        float ms = (int)(note.value() + 0.5f) > 0 ? mh::note_to_ms((int)(note.value() + 0.5f), bpm()) : (float)time;
        target = os::clamp(ms, 20.0f, 2000.0f) * 0.001f * fs();
        if (d < 0.0f) d = target;
        son = sm.block(smear);
        dc = son ? (float)mh::Smear::SML : 0.0f;
    }
    float sample(float in)
    {
        float fb = ramp(feedback), level = ramp(mix);
        d += (target - d) * glide;
        float e = line.read(d - dc);
        if (son) e = sm.mix(e, line.read(d));
        line.push(in + fb * e);
        return e * level;
    }
};
OS_EFFECT(DigitalSmear)
