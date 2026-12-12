/* Shared parts of Michael's delays (ported from the custom build's Delay engine; our own code):
 *   Smear   four all-passes in the repeats' path (89 + 137 + 211 + 263 samples, lattice form): each pass blurs the attack a
 *           little more, the level at every frequency stays. The read goes SML samples earlier so the repeats still come at
 *           the set time; switching it on crossfades in over SMX samples while the all-passes fill.
 *   Timing  a Note list (Free, 1/4, dotted 1/8, 1/8, 1/8 triplet, 1/16) that follows the tempo, and a time that glides. */
#pragma once
#include "../../os/osfx.h"

namespace mh {

constexpr const char *NOTE_NAMES[6] = {"Free", "1/4", "Dotted 1/8", "1/8", "1/8 Triplet", "1/16"};

inline float note_to_ms(int i, float bpm)
{
    static constexpr os::Note N[6] = {os::Note::Quarter, os::Note::Quarter, os::Note::DottedEighth, os::Note::Eighth,
                                      os::Note::EighthTriplet, os::Note::Sixteenth};
    return os::note_ms(bpm, N[i < 1 ? 1 : i > 5 ? 5 : i]);
}

struct Smear {
    static constexpr int SML = 700, SMX = 2800;
    static constexpr int L[4] = {89, 137, 211, 263};
    float *mem = nullptr;
    int si[4] = {0, 0, 0, 0};
    int fc = 0;                                              /* samples since it was switched on */
    bool was_on = false;
    float g = 0.0f;                                          /* the all-passes' coefficient (per block) */
    void init(os::Host &h) { mem = h.alloc(SML); clear(); }
    void clear() { if (mem) for (int i = 0; i < SML; i++) mem[i] = 0.0f; for (int s = 0; s < 4; s++) si[s] = 0; fc = 0; }
    /* once per block: amount 0..1 -> the coefficient; returns whether it runs */
    bool block(float amount)
    {
        float tg = mem ? os::clamp(amount, 0.0f, 1.0f) * 0.75f : 0.0f;
        bool on = tg > 0.004f;
        if (!on && was_on) clear();
        was_on = on;
        g = on ? tg : 0.0f;
        return on;
    }
    float tick(float x)
    {
        float *b = mem;
        for (int s = 0; s < 4; s++) {
            int j = si[s];
            float wd = b[j], w = x - g * wd;
            b[j] = w; x = g * w + wd;
            si[s] = ++j >= L[s] ? 0 : j;
            b += L[s];
        }
        return x;
    }
    /* the smeared repeat from the early read `early` and the plain read `plain` (crossfading in while it fills) */
    float mix(float early, float plain)
    {
        float v = tick(early);
        if (fc < SMX) { float w = (float)fc++ * (1.0f / (float)SMX); v = v * w + plain * (1.0f - w); }
        return v;
    }
};

}  // namespace mh
