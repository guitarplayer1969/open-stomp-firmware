/* Shared parts of Michael's reverbs (ported from the custom build's Reverb engine; our own code): the Low Cut / High Cut on
 * the wet signal (12 dB per octave each way; Off at 20 Hz / 20 kHz), and a few helpers. */
#pragma once
#include "../../os/osfx.h"

namespace mh {

constexpr float S48 = 48000.0f / 29761.0f;                  /* Dattorro's lengths are for 29.761 kHz */
constexpr int sc(int n) { return (int)((float)n * S48 + 0.5f); }

struct Cuts {
    float cs[4] = {0, 0, 0, 0};
    float lo_c = 0.0f, hi_c = 0.0f;
    bool lo_on = false, hi_on = false;
    void block(float lo, float hi, float fs)
    {
        lo_on = lo > 21.0f && lo <= 1000.0f;
        hi_on = hi >= 1000.0f && hi < 19900.0f;
        if (lo_on) { float w = os::two_pi * lo / fs; lo_c = w / (1.0f + w); }
        if (hi_on) { float w = os::two_pi * hi / fs; hi_c = w / (1.0f + w); }
    }
    float tick(float w)
    {
        if (lo_on) { cs[0] += lo_c * (w - cs[0]); float y = w - cs[0]; cs[1] += lo_c * (y - cs[1]); w = y - cs[1]; }
        if (hi_on) { cs[2] += hi_c * (w - cs[2]); cs[3] += hi_c * (cs[2] - cs[3]); w = cs[3]; }
        return w;
    }
};

}  // namespace mh
