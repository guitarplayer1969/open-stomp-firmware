/* Your HX One favorite "Plate Basic" (Plate): Decay 0.47, Mix 0.27, Pre-delay 142 ms, Low Cut 130 Hz, High Cut 12.8 kHz;
 * as our Plate with cuts. Our own code. */
#pragma once
#include "../../reverbs/plate_core.h"

struct PlateBasic : os::Effect<PlateBasic> {
    static constexpr os::Info info = os::Info{"Plate Basic", os::Kind::Reverb}.id("mh.hx-plate-basic").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.47f};
    os::Knob predelay{"Pre-delay", 0.0f, 200.0f, 142.0f, os::Unit::ms};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.6f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.27f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 130.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 12800.0f, os::Unit::Hz, os::Taper::Log};
    mh::PlateCore<false> core;
    mh::Cuts cuts;
    void init(os::Host &h) { core.init(h, fs()); }
    void block() { core.block(decay, predelay, tone, glide_k(), n()); cuts.block(lowcut, highcut, fs()); }
    float sample(float in) { float level = ramp(mix); return cuts.tick(core.tick(in)) * level; }
};
OS_EFFECT(PlateBasic)
