/* Hall Reverb with cuts, on the SDK: pre-delay, four all-pass diffusers, an 8-line feedback network (Hadamard mixing, damped,
 * two lines wobbling), 0.8 .. 20 s... as our build's Hall, plus Low Cut / High Cut on the wet. Our own code. */
#pragma once
#include "rev_common.h"

struct HallCuts : os::Effect<HallCuts> {
    static constexpr os::Info info = os::Info{"Hall Cuts", os::Kind::Reverb}.id("mh.hall-cuts").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.5f};
    os::Knob predelay{"Pre-delay", 0.0f, 99.0f, 20.0f, os::Unit::ms};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.35f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 20.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 20000.0f, os::Unit::Hz, os::Taper::Log};

    static constexpr int N = 8, MODX = 24;
    static constexpr int L[N] = {1601, 1867, 2053, 2251, 2399, 2617, 2789, 3011}, D[4] = {229, 173, 613, 449};
    os::DelayLine pre, df[4], l[N];
    float lpz[N] = {0}, g[N] = {0}, rt = -1.0f, c_damp = 0.3f;
    os::Lfo m1, m2;
    int pd = 1;
    mh::Cuts cuts;

    void init(os::Host &h)
    {
        pre.init(h, 4800);
        for (int i = 0; i < 4; i++) df[i].init(h, D[i]);
        for (int i = 0; i < N; i++) l[i].init(h, L[i] + MODX);
        m2.ph = 0.37f;
    }
    void block()
    {
        float k = glide_k();
        float t60 = 0.8f * os::pow10(1.398f * os::clamp(decay, 0.0f, 1.0f));
        if (rt < 0.0f) rt = t60;
        rt += (t60 - rt) * k;
        for (int i = 0; i < N; i++) g[i] = os::exp2(-3.0f * 3.321928f * (float)L[i] / (rt * fs()));
        float w = os::two_pi * 1500.0f * os::exp2(3.0f * os::clamp(tone, 0.0f, 1.0f)) / fs();
        c_damp += (w / (1.0f + w) - c_damp) * k;
        pd = (int)(os::clamp(predelay, 0.0f, 99.0f) * 0.001f * fs()) + 1;
        m1.block(0.6f, n(), fs()); m2.block(0.83f, n(), fs());
        cuts.block(lowcut, highcut, fs());
    }
    float sample(float in)
    {
        float level = ramp(mix);
        pre.in(in);
        float x = pre.tap(pd) * 0.35f;
        x = os::allpass(df[0], x, 0.7f); x = os::allpass(df[1], x, 0.7f);
        x = os::allpass(df[2], x, 0.6f); x = os::allpass(df[3], x, 0.6f);
        float o[N], s1 = 8.0f * m1.next(), s2 = 8.0f * m2.next();
        for (int j = 0; j < N; j++) {
            float sj = j == 0 ? s1 : j == 5 ? s2 : 0.0f;
            float r = sj != 0.0f ? l[j].tapf((float)L[j] + sj) : l[j].tap(L[j]);
            lpz[j] += c_damp * (r - lpz[j]);
            o[j] = lpz[j] * g[j];
        }
        for (int s = 1; s < N; s <<= 1)
            for (int j = 0; j < N; j += 2 * s)
                for (int q = j; q < j + s; q++) { float a = o[q], b = o[q + s]; o[q] = a + b; o[q + s] = a - b; }
        for (int j = 0; j < N; j++) l[j].in(x + o[j] * 0.35355339f);
        float y = (lpz[0] - lpz[1] + lpz[2] - lpz[3] + lpz[4] - lpz[5] + lpz[6] - lpz[7]) * 0.45f;
        return cuts.tick(y) * level;
    }
};
OS_EFFECT(HallCuts)
