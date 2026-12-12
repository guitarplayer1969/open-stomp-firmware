/* Plate Reverb with cuts, on the SDK: Dattorro's plate (a pre-delay, input diffusers, a figure-eight tank with slowly moving
 * all-passes), plus Low Cut / High Cut on the wet. Ported from our build; our own code. */
#pragma once
#include "plate_core.h"

struct PlateCuts : os::Effect<PlateCuts> {
    static constexpr os::Info info = os::Info{"Plate Cuts", os::Kind::Reverb}.id("mh.plate-cuts").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.5f};
    os::Knob predelay{"Pre-delay", 0.0f, 99.0f, 10.0f, os::Unit::ms};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.6f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.3f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 20.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 20000.0f, os::Unit::Hz, os::Taper::Log};
    mh::PlateCore<false> core;
    mh::Cuts cuts;
    void init(os::Host &h) { core.init(h, fs()); }
    void block() { core.block(decay, predelay, tone, glide_k(), n()); cuts.block(lowcut, highcut, fs()); }
    float sample(float in) { float level = ramp(mix); return cuts.tick(core.tick(in)) * level; }
};
OS_EFFECT(PlateCuts)
