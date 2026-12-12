/* Your HX One favorite "Chorus - L6 ST" (Chorus, a Line 6 original): Speed 0.35, Depth 0.5, Predelay 0.45, Mix 0.54, Tone 0.44,
 * Spread 1. The knobs keep the HX One's 0..1 values; the scaling behind them is ours (speed 0.2 .. 12.8 Hz, pre-delay 0 .. 20 ms,
 * tone a high cut of the wet 2 .. 16 kHz), so it is an approximation. Two voices per side; the sides run a half turn apart at
 * Spread 1. Level and Wave Shape are not reproduced. Our own code. */
#pragma once
#include "../../delays/dly_common.h"

struct ChorusL6St : os::Effect<ChorusL6St> {
    static constexpr os::Info info = os::Info{"Chorus L6 ST", os::Kind::Mod}.id("mh.hx-chorus-l6-st").author("Michael H.").warm(30).stereo();
    os::Knob speed{"Speed", 0.0f, 1.0f, 0.35f};
    os::Knob depth{"Depth", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob predelay{"Predelay", 0.0f, 1.0f, 0.45f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.54f, os::Unit::Percent};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.44f};
    os::Knob spread{"Spread", 0.0f, 1.0f, 1.0f, os::Unit::Percent};

    os::Ring line;
    os::Lfo a, b;
    os::LowPass1 ta, tb;
    float base = 0, range = 0, ph0 = 0;
    bool right_due = false;

    void init(os::Host &h) { line.init(h, 4096); }
    void block()
    {
        ph0 = a.ph;
        a.block(0.2f * os::exp2(6.0f * speed), n(), fs());
        right_due = true;
        base = (0.004f + 0.020f * predelay) * fs() + 8.0f;
        range = 0.004f * fs() * depth;
        ta.set_fast(2000.0f * os::exp2(3.0f * tone), fs()); tb.set_fast(2000.0f * os::exp2(3.0f * tone), fs());
    }
    float sample(float x)
    {
        line.push(x);
        float s = a.next();
        float w = ta.tick(0.5f * (line.read(base + range * s) + line.read(base - range * s)));
        return x * (1.0f - 0.5f * mix) + w * mix;
    }
    void sample(float &l, float &r)
    {
        if (right_due) {
            float q = ph0 + 0.5f * spread;
            b.ph = q >= 1.0f ? q - 1.0f : q;
            b.block(0.2f * os::exp2(6.0f * speed), n(), fs());
            right_due = false;
        }
        line.push(0.5f * (l + r));
        float s = a.next(), c = b.next();
        float wl = ta.tick(0.5f * (line.read(base + range * s) + line.read(base - range * s)));
        float wr = tb.tick(0.5f * (line.read(base + range * c) + line.read(base - range * c)));
        float m = mix, k = 1.0f - 0.5f * m;
        l = l * k + wl * m;
        r = r * k + wr * m;
    }
};
OS_EFFECT(ChorusL6St)
