/* Spring Reverb with cuts, on the SDK: ten chirping all-passes into two damped loops (the drip of a spring tank), plus Low Cut /
 * High Cut on the wet. Ported from our build; our own code. */
#pragma once
#include "rev_common.h"

struct SpringCuts : os::Effect<SpringCuts> {
    static constexpr os::Info info = os::Info{"Spring Cuts", os::Kind::Reverb}.id("mh.spring-cuts").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.5f};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.35f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 20.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 20000.0f, os::Unit::Hz, os::Taper::Log};

    static constexpr int NS = 10, K = 4;
    float xs[NS][K] = {{0}}, ys[NS][K] = {{0}};
    int ci = 0;
    os::DelayLine l1, l2;
    float lp1 = 0, lp2 = 0, hpz = 0, g = 0.7f, c = 0.1f, ch = 0.0f;
    os::Lfo drip;
    mh::Cuts cuts;

    void init(os::Host &h) { l1.init(h, 2017 + 16); l2.init(h, 1531); float w = os::two_pi * 120.0f / fs(); ch = w / (1.0f + w); }
    void block()
    {
        g = 0.55f + 0.4f * os::clamp(decay, 0.0f, 1.0f);
        float w = os::two_pi * 1800.0f * os::exp2(2.0f * os::clamp(tone, 0.0f, 1.0f)) / fs();
        c = w / (1.0f + w);
        drip.block(0.35f, n(), fs());
        cuts.block(lowcut, highcut, fs());
    }
    float sample(float in)
    {
        float level = ramp(mix);
        float hpo = in - hpz; hpz += ch * hpo;
        float x = hpo;
        int j = ci;                                          /* slot j holds the values from K samples ago */
        for (int s = 0; s < NS; s++) {                       /* y = a x + x[n-K] - a y[n-K]: stretched all-pass, a 0.6 */
            float yv = 0.6f * x + xs[s][j] - 0.6f * ys[s][j];
            xs[s][j] = x; ys[s][j] = yv;
            x = yv;
        }
        ci = j + 1 >= K ? 0 : j + 1;
        float o1 = l1.tapf(2017.0f + 6.0f * drip.next()), o2 = l2.out();
        lp1 += c * (o1 - lp1); lp2 += c * (o2 - lp2);
        l1.in(x + g * lp2);
        l2.in(x * 0.7f + g * lp1);
        float y = (lp1 + 0.6f * lp2) * 0.45f + x * 0.15f;
        return cuts.tick(y) * level;
    }
};
OS_EFFECT(SpringCuts)
