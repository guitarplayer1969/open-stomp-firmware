/* Your HX One favorite "Dual Pitch POG" (Dual Pitch): voice 1 an octave up at full level, voice 2 an octave down at 0.38, Mix 0.37,
 * Level +2.3 dB. Two pitch shifters on one line (the SDK's delay-line shifter: it works on any playing, chords included, but the
 * octave up has a slight waver, and a few milliseconds of delay). Cents, voice delays and Stereo are not reproduced. Our own code. */
#pragma once
#include "../../drive_core.h"

struct DualPitchPog : os::Effect<DualPitchPog> {
    static constexpr os::Info info = os::Info{"Dual Pitch POG", os::Kind::Mod}.id("mh.hx-dual-pitch-pog").author("Michael H.").warm(30);
    os::Knob int1{"Interval 1", -24.0f, 24.0f, 12.0f, os::Unit::Semitones};
    os::Knob int2{"Interval 2", -24.0f, 24.0f, -12.0f, os::Unit::Semitones};
    os::Knob lv1{"Voice 1 Level", 0.0f, 1.0f, 1.0f, os::Unit::Percent};
    os::Knob lv2{"Voice 2 Level", 0.0f, 1.0f, 0.38f, os::Unit::Percent};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.37f, os::Unit::Percent};
    os::Knob level{"Level", -12.0f, 12.0f, 2.3f, os::Unit::dB};
    os::Ring line;
    os::Shifter s1, s2;
    void init(os::Host &h) { line.init(h, 4096); }
    void block() { s1.set(os::exp2((float)int1 / 12.0f)); s2.set(os::exp2((float)int2 / 12.0f)); }
    float sample(float x)
    {
        line.push(x);
        float m = ramp(mix);
        float w = s1.tick(line) * lv1 + s2.tick(line) * lv2;
        return (x * (1.0f - m) + w * m) * os::db_to_gain(level);
    }
};
OS_EFFECT(DualPitchPog)
