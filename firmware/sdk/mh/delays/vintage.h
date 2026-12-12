/* Vintage Digital Delay, on the SDK: an early digital delay. Grit lowers the bit depth and the sample rate of the repeats
 * together (24 bit / 48 kHz down to 8 bit / about 8 kHz); the crushed repeats feed back, so they degrade. Mod is a chorus on
 * the repeats (depth 0 .. 2 ms, rate 0.5 .. 1.5 Hz); Smear blurs them. Ported from our build; our own code. */
#pragma once
#include "dly_common.h"

struct VintageDigital : os::Effect<VintageDigital> {
    static constexpr os::Info info = os::Info{"Vintage Digital", os::Kind::Delay}.id("mh.vintage-digital").author("Michael H.").ring_out();
    os::Knob time{"Time", 20.0f, 2000.0f, 400.0f, os::Unit::ms, os::Taper::Log, os::Glide::None};
    os::Knob note{"Note", mh::NOTE_NAMES, 6, 0};
    os::Knob feedback{"Feedback", 0.0f, 0.95f, 0.4f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.4f, os::Unit::Percent};
    os::Knob grit{"Grit", 0.0f, 1.0f, 0.4f, os::Unit::Percent};
    os::Knob mod{"Mod", 0.0f, 1.0f, 0.3f, os::Unit::Percent};
    os::Knob smear{"Smear", 0.0f, 1.0f, 0.0f, os::Unit::Percent};

    os::Ring line;
    mh::Smear sm;
    os::Lfo chorus;
    os::LowPass1 aa;
    float d = -1.0f, target = 0.0f, glide = 0.0f, dc = 0.0f, depth = 0.0f, vsr = 1.0f, vq = 1.0f, ph = 0.0f, held = 0.0f;
    bool son = false;

    void init(os::Host &h) { line.init(h, 1u << 18); sm.init(h); glide = 1.0f / (0.25f * fs()); }
    void block()
    {
        float ms = (int)(note.value() + 0.5f) > 0 ? mh::note_to_ms((int)(note.value() + 0.5f), bpm()) : (float)time;
        target = os::clamp(ms, 20.0f, 2000.0f) * 0.001f * fs();
        if (d < 0.0f) d = target;
        float vg = os::clamp(grit, 0.0f, 1.0f), vm = os::clamp(mod, 0.0f, 1.0f);
        vsr = os::exp2(-2.6f * vg);
        vq = os::exp2(23.0f - 16.0f * vg);
        aa.set_fast(0.42f * fs() * vsr, fs());
        depth = 0.002f * fs() * vm;
        chorus.block(0.5f + vm, n(), fs());
        son = sm.block(smear);
        dc = son ? (float)mh::Smear::SML : 0.0f;
    }
    float sample(float in)
    {
        float fb = ramp(feedback), level = ramp(mix);
        d += (target - d) * glide;
        float po = d + depth * (1.0f + chorus.next()) + 1.0f;
        float e = line.read(po - dc);
        if (son) e = sm.mix(e, line.read(po));
        float lp = aa.tick(e);                                 /* (anti-alias before the lower rate) */
        ph += vsr;
        if (ph >= 1.0f) {                                      /* sample and hold at the lower rate, quantized */
            ph -= 1.0f;
            float v = lp * vq;
            held = (float)(int)(v + (v >= 0.0f ? 0.5f : -0.5f)) / vq;
        }
        line.push(in + fb * held);
        return held * level;
    }
};
OS_EFFECT(VintageDigital)
