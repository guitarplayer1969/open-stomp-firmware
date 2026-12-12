/* Analog Mod Delay, on the SDK: our Analog delay with a Mod knob (how much the repeats wobble: 0 is the original light
 * wobble, 1 a deep chorus-like swing) and Smear. Each repeat comes back darker (Tone) and saturates on its way back. */
#pragma once
#include "dly_common.h"

struct AnalogMod : os::Effect<AnalogMod> {
    static constexpr os::Info info = os::Info{"Analog Mod", os::Kind::Delay}.id("mh.analog-mod").author("Michael H.").ring_out();
    os::Knob time{"Time", 20.0f, 2000.0f, 400.0f, os::Unit::ms, os::Taper::Log, os::Glide::None};
    os::Knob note{"Note", mh::NOTE_NAMES, 6, 0};
    os::Knob feedback{"Feedback", 0.0f, 1.05f, 0.4f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.4f, os::Unit::Percent};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob mod{"Mod", 0.0f, 1.0f, 0.0f, os::Unit::Percent};
    os::Knob smear{"Smear", 0.0f, 1.0f, 0.0f, os::Unit::Percent};

    os::Ring line;
    mh::Smear sm;
    os::Lfo wobble;
    os::LowPass1 dark, loop_cut;
    float d = -1.0f, target = 0.0f, glide = 0.0f, dc = 0.0f, depth = 0.0f, base = 0.0f, hpz = 0.0f;
    bool son = false;

    void init(os::Host &h) { line.init(h, 1u << 18); sm.init(h); glide = 1.0f / (0.25f * fs()); loop_cut.set_fast(70.0f, fs()); }
    void block()
    {
        float ms = (int)(note.value() + 0.5f) > 0 ? mh::note_to_ms((int)(note.value() + 0.5f), bpm()) : (float)time;
        target = os::clamp(ms, 20.0f, 2000.0f) * 0.001f * fs();
        if (d < 0.0f) d = target;
        dark.set_fast(700.0f * os::exp2(3.1f * tone), fs());
        float m = os::clamp(mod, 0.0f, 1.0f);
        wobble.block(0.4f + 0.6f * m, n(), fs());
        depth = (0.0004f + 0.0026f * m) * fs();                /* 0.4 .. 3 ms */
        son = sm.block(smear);
        dc = son ? (float)mh::Smear::SML : 0.0f;
    }
    float sample(float in)
    {
        float fb = ramp(feedback), level = ramp(mix);
        d += (target - d) * glide;
        float po = d + depth * (1.0f + wobble.next()) + 1.0f;
        float e = line.read(po - dc);
        if (son) e = sm.mix(e, line.read(po));
        float wet = dark.tick(e);
        line.push(os::sat(in + fb * loop_cut.hp(wet)));
        return wet * level;
    }
};
OS_EFFECT(AnalogMod)
