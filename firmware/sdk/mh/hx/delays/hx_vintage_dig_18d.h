/* Your HX One favorite "1/8d Vintage Dig": dotted 1/8 note, Feedback 0.57, Mix 0.32, Depth 0.15 (here Mod), Bit Depth 7 / Sample Rate 3 (here Grit 0.5); as our Vintage Digital delay. Our own code. */
#pragma once
#include "../../delays/dly_common.h"

struct VintageDig18d : os::Effect<VintageDig18d> {
    static constexpr os::Info info = os::Info{"1/8d Vintage Dig", os::Kind::Delay}.id("mh.hx-vintage-dig-18d").author("Michael H.").ring_out();
    os::Knob time{"Time", 20.0f, 2000.0f, 400.0f, os::Unit::ms, os::Taper::Log, os::Glide::None};
    os::Knob note{"Note", mh::NOTE_NAMES, 6, 2};
    os::Knob feedback{"Feedback", 0.0f, 0.95f, 0.57f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.32f, os::Unit::Percent};
    os::Knob grit{"Grit", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob mod{"Mod", 0.0f, 1.0f, 0.15f, os::Unit::Percent};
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
OS_EFFECT(VintageDig18d)
