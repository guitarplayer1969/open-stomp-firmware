/* Shimmer Reverb with cuts, on the SDK: the plate with an octave-up pitch shifter in its tank, so the tail climbs. Amount is how
 * much of the shifted sound goes back in. Low Cut / High Cut on the wet. Ported from our build; our own code. */
#pragma once
#include "plate_core.h"

struct ShimmerCuts : os::Effect<ShimmerCuts> {
    static constexpr os::Info info = os::Info{"Shimmer Cuts", os::Kind::Reverb}.id("mh.shimmer-cuts").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.6f};
    os::Knob amount{"Amount", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.6f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.4f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 20.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 20000.0f, os::Unit::Hz, os::Taper::Log};
    mh::PlateCore<true> core;
    mh::Cuts cuts;
    void init(os::Host &h) { core.init(h, fs()); }
    void block() { core.block(decay, amount, tone, glide_k(), n()); cuts.block(lowcut, highcut, fs()); }
    float sample(float in) { float level = ramp(mix); return cuts.tick(core.tick(in)) * level; }
};
OS_EFFECT(ShimmerCuts)
