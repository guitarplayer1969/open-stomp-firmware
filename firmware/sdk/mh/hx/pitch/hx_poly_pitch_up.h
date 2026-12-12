/* Your HX One favorite "Poly Pitch Up" (Poly Pitch): +12 semitones, Mix 0.66, Auto EQ 0.57. ("PLYPitch Ramp Up" is the same settings with tempo sync on and Shift Time 0, so it is this one.) A pitch shifter on a delay line (the SDK's): it follows any playing, chords included, but the octave up has a slight
 * waver. Auto EQ rounds off the shifted highs (0 = none). Tracking, Shift Time and Return Time are not reproduced. Our own code. */
#pragma once
#include "../../drive_core.h"

struct PolyPitchUp : os::Effect<PolyPitchUp> {
    static constexpr os::Info info = os::Info{"Poly Pitch Up", os::Kind::Mod}.id("mh.hx-poly-pitch-up").author("Michael H.").warm(30);
    os::Knob interval{"Interval", -24.0f, 24.0f, 12.0f, os::Unit::Semitones};
    os::Knob cents{"Cents", -50.0f, 50.0f, 0.0f, os::Unit::Cents};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.66f, os::Unit::Percent};
    os::Knob autoeq{"Auto EQ", 0.0f, 1.0f, 0.57f, os::Unit::Percent};
    os::Ring line;
    os::Shifter sh;
    os::LowPass1 eq;
    void init(os::Host &h) { line.init(h, 4096); }
    void block()
    {
        sh.set(os::exp2(((float)interval + (float)cents * 0.01f) / 12.0f));
        eq.set_fast(14000.0f * os::exp2(-2.5f * (float)autoeq), fs());
    }
    float sample(float x)
    {
        line.push(x);
        float m = ramp(mix), w = eq.tick(sh.tick(line));
        return x * (1.0f - m) + w * m;
    }
};
OS_EFFECT(PolyPitchUp)
