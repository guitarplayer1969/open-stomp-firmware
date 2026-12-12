/* Your HX One favorite "Glitz Cloud" (Glitz, a Line 6 original: a plate whose tail glitters upward): Decay 0.71, Mix 0.23,
 * Low Cut 130 Hz, High Cut 8.6 kHz. We build it as our Shimmer (an octave-up shifter inside the plate tank). The Glitz's
 * own Delay, Rate, Depth and Crossover are not reproduced. Our own code. */
#pragma once
#include "../../reverbs/plate_core.h"

struct GlitzCloud : os::Effect<GlitzCloud> {
    static constexpr os::Info info = os::Info{"Glitz Cloud", os::Kind::Reverb}.id("mh.hx-glitz-cloud").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.71f};
    os::Knob amount{"Amount", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.6f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.23f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 130.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 8600.0f, os::Unit::Hz, os::Taper::Log};
    mh::PlateCore<true> core;
    mh::Cuts cuts;
    void init(os::Host &h) { core.init(h, fs()); }
    void block() { core.block(decay, amount, tone, glide_k(), n()); cuts.block(lowcut, highcut, fs()); }
    float sample(float in) { float level = ramp(mix); return cuts.tick(core.tick(in)) * level; }
};
OS_EFFECT(GlitzCloud)
