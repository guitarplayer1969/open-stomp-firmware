/* Your HX One favorite "Trem ST" (Tremolo): Speed 3.5 Hz, Intensity 0.8, Duty Cycle 0.5, Spread 0.6, Level +2 dB. Our own stereo
 * tremolo: a sine LFO (duty cycle bends it to spend more of the cycle dim or bright) on the gain; Spread turns the right side's
 * LFO away from the left (1 = opposite, an auto-pan). Wave Shape is not reproduced (it is a sine). Our own code. */
#pragma once
#include "../../drive_core.h"

struct TremSt : os::Effect<TremSt> {
    static constexpr os::Info info = os::Info{"Trem ST", os::Kind::Mod}.id("mh.hx-trem-st").author("Michael H.").stereo();
    os::Knob speed{"Speed", 0.5f, 15.0f, 3.5f, os::Unit::Hz, os::Taper::Log};
    os::Knob intensity{"Intensity", 0.0f, 1.0f, 0.8f, os::Unit::Percent};
    os::Knob duty{"Duty Cycle", 0.1f, 0.9f, 0.5f, os::Unit::Percent};
    os::Knob spread{"Spread", 0.0f, 1.0f, 0.6f, os::Unit::Percent};
    os::Knob level{"Level", -12.0f, 12.0f, 2.0f, os::Unit::dB};
    float ph = 0.0f, inc = 0.0f;

    void init(os::Host &) {}
    void block() { inc = (float)speed / fs(); }
    float gain(float p)
    {
        float d = os::clamp(duty, 0.1f, 0.9f);
        float q = p < d ? 0.5f * p / d : 0.5f + 0.5f * (p - d) / (1.0f - d);
        float s = 0.5f * (1.0f + os::sin(os::two_pi * q));                                      /* 0..1 */
        return 1.0f - intensity * (1.0f - s);
    }
    void step() { ph += inc; if (ph >= 1.0f) ph -= 1.0f; }
    float sample(float x) { float g = gain(ph); step(); return x * g * os::db_to_gain(level); }
    void sample(float &l, float &r)
    {
        float pr = ph + 0.5f * spread; if (pr >= 1.0f) pr -= 1.0f;
        float lv = os::db_to_gain(level);
        l *= gain(ph) * lv; r *= gain(pr) * lv;
        step();
    }
};
OS_EFFECT(TremSt)
