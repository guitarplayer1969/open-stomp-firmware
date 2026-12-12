/* Your HX One favorite "Poly Whammy +12" (Poly Wham): Heel Shift 0, Toe Shift +12, Position 1, Mix 0.70, Auto EQ 0.70. A pitch shifter that moves between Heel Shift and Toe Shift as the pedal rocks; Position glides (assign an expression pedal to it). Tracking is not reproduced. A shifter on a delay line: it follows chords, the octave up has a slight waver. Our own code. */
#pragma once
#include "../../drive_core.h"

#ifndef MH_TOE
#define MH_TOE 12.0f
#endif
#ifndef MH_NAME
#define MH_NAME "Poly Whammy +12"
#endif
#ifndef MH_ID
#define MH_ID "mh.hx-poly-whammy-12"
#endif

struct PolyWhammy : os::Effect<PolyWhammy> {
    static constexpr os::Info info = os::Info{MH_NAME, os::Kind::Mod}.id(MH_ID).author("Michael H.").warm(30);
    os::Knob heel{"Heel Shift", -24.0f, 24.0f, 0.0f, os::Unit::Semitones};
    os::Knob toe{"Toe Shift", -24.0f, 24.0f, MH_TOE, os::Unit::Semitones};
    os::Knob pos{"Position", 0.0f, 1.0f, 1.0f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.7f, os::Unit::Percent};
    os::Knob autoeq{"Auto EQ", 0.0f, 1.0f, 0.7f, os::Unit::Percent};
    os::Ring line;
    os::Shifter sh;
    os::LowPass1 eq;
    void init(os::Host &h) { line.init(h, 4096); }
    void block()
    {
        float semis = (float)heel + ((float)toe - (float)heel) * (float)pos;
        sh.set(os::exp2(semis / 12.0f));
        eq.set_fast(14000.0f * os::exp2(-2.5f * (float)autoeq), fs());
    }
    float sample(float x)
    {
        line.push(x);
        float m = ramp(mix), w = eq.tick(sh.tick(line));
        return x * (1.0f - m) + w * m;
    }
};
OS_EFFECT(PolyWhammy)
