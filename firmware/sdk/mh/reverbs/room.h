/* Room Reverb with cuts, on the SDK: a Freeverb-style room (8 damped combs into 4 all-passes). Low Cut / High Cut shape the wet
 * signal. Ported from our build's Room with the cuts; our own code. */
#pragma once
#include "rev_common.h"

struct RoomCuts : os::Effect<RoomCuts> {
    static constexpr os::Info info = os::Info{"Room Cuts", os::Kind::Reverb}.id("mh.room-cuts").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.5f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.6f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.3f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 20.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 20000.0f, os::Unit::Hz, os::Taper::Log};

    static constexpr int NC = 8, NA = 4;
    os::DelayLine c[NC], a[NA];
    float store[NC] = {0}, fb = 0.84f, damp = 0.2f;
    os::LowPass1 hp;
    mh::Cuts cuts;

    void init(os::Host &h)
    {
        static const int cl[NC] = {1215, 1293, 1390, 1476, 1548, 1623, 1695, 1760}, al[NA] = {605, 480, 371, 245};
        for (int i = 0; i < NC; i++) c[i].init(h, cl[i]);
        for (int i = 0; i < NA; i++) a[i].init(h, al[i]);
        hp.set(150.0f, fs());
    }
    void block()
    {
        float k = glide_k();
        fb += (0.70f + 0.28f * os::clamp(decay, 0.0f, 1.0f) - fb) * k;
        damp += ((1.0f - os::clamp(tone, 0.0f, 1.0f)) * 0.45f - damp) * k;
        cuts.block(lowcut, highcut, fs());
    }
    float sample(float in)
    {
        float level = ramp(mix), d1 = 1.0f - damp;
        float x = hp.hp(in) * 0.015f, acc = 0.0f;
        for (int j = 0; j < NC; j++) {
            float o = c[j].out();
            store[j] = o * d1 + store[j] * damp;
            c[j].in(x + store[j] * fb);
            acc += o;
        }
        for (int j = 0; j < NA; j++) {
            float bo = a[j].out();
            a[j].in(acc + bo * 0.5f);
            acc = bo - acc;
        }
        return cuts.tick(acc * 3.0f) * level;
    }
};
OS_EFFECT(RoomCuts)
