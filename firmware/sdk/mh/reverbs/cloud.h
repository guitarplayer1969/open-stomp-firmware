/* Cloud Reverb, on the SDK: an ambient reverb (a bloom). The hall made long and soft: cascaded diffusion in front of and
 * inside an 8-line tank where every line moves (two slow LFOs, in pairs of opposite sign), decaying in 1.5 .. 30 s.
 *   Decay      1.5 .. 30 s          Diffusion  how much the high end smears an onset (the bloom)
 *   Pre-delay  0 .. 99 ms           Mod        how far the lines move
 *   Tone       damping of the tail  Low End    high-passes the tank's input and output (500 .. 20 Hz)
 *   High Cut   a low-pass on the wet (the build's Low Cut had to go: a module has at most 8 knobs)
 * Ported from our build's Cloud; our own code. */
#pragma once
#include "rev_common.h"

struct Cloud : os::Effect<Cloud> {
    static constexpr os::Info info = os::Info{"Cloud", os::Kind::Reverb}.id("mh.cloud").author("Michael H.").ring_out();
    os::Knob decay{"Decay", 0.0f, 1.0f, 0.5f};
    os::Knob predelay{"Pre-delay", 0.0f, 99.0f, 20.0f, os::Unit::ms};
    os::Knob tone{"Tone", 0.0f, 1.0f, 0.5f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.4f, os::Unit::Percent};
    os::Knob lowend{"Low End", 0.0f, 1.0f, 0.6f, os::Unit::Percent};
    os::Knob diffusion{"Diffusion", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob modk{"Mod", 0.0f, 1.0f, 0.5f, os::Unit::Percent};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 20000.0f, os::Unit::Hz, os::Taper::Log};

    static constexpr int N = 8, MODX = 24;
    static constexpr int L[N] = {1601, 1867, 2053, 2251, 2399, 2617, 2789, 3011}, D[4] = {229, 173, 613, 449};
    static constexpr int C[4] = {1031, 1327, 1777, 2269}, I[2] = {337, 491}, X[2] = {3313, 4177};
    os::DelayLine pre, df[4], l[N], cd4[4], ia[2], cx[2];
    float lpz[N] = {0}, g[N] = {0}, rt = -1.0f, c_damp = 0.3f, hi = 0.0f, ho = 0.0f;
    float df_ = 0.6f, dg2 = 0.6f, me = 1.0f, hc = 0.0f;
    os::Lfo m1, m2;
    int pd = 1;
    mh::Cuts cuts;

    void init(os::Host &h)
    {
        pre.init(h, 4800);
        for (int i = 0; i < 4; i++) { df[i].init(h, D[i]); cd4[i].init(h, C[i]); }
        for (int i = 0; i < N; i++) l[i].init(h, L[i] + MODX);
        ia[0].init(h, I[0]); ia[1].init(h, I[1]); cx[0].init(h, X[0]); cx[1].init(h, X[1]);
        m2.ph = 0.37f;
    }
    void block()
    {
        float k = glide_k();
        float t60 = 1.5f * os::pow10(1.3f * os::clamp(decay, 0.0f, 1.0f));
        if (rt < 0.0f) rt = t60;
        rt += (t60 - rt) * k;
        for (int i = 0; i < N; i++) g[i] = os::exp2(-3.0f * 3.321928f * (float)L[i] / (rt * fs()));
        float w = os::two_pi * 1500.0f * os::exp2(3.0f * os::clamp(tone, 0.0f, 1.0f)) / fs();
        c_damp += (w / (1.0f + w) - c_damp) * k;
        pd = (int)(os::clamp(predelay, 0.0f, 99.0f) * 0.001f * fs()) + 1;
        df_ = 0.40f + 0.45f * os::clamp(diffusion, 0.0f, 1.0f);     /* 0.40 .. 0.85 */
        dg2 = df_;
        me = 1.0f + 21.0f * os::clamp(modk, 0.0f, 1.0f);
        float wl = os::two_pi * 500.0f * os::exp2(-4.6f * os::clamp(lowend, 0.0f, 1.0f)) / fs();   /* 500 .. 20 Hz */
        hc = wl / (1.0f + wl);
        m1.block(0.31f, n(), fs()); m2.block(0.47f, n(), fs());
        cuts.block(20.0f, highcut, fs());
    }
    float sample(float in)
    {
        float level = ramp(mix);
        pre.in(in);
        float x = pre.tap(pd) * 0.35f;
        hi += hc * (x - hi); x -= hi;
        x = os::allpass(df[0], x, df_); x = os::allpass(df[1], x, df_); x = os::allpass(df[2], x, dg2); x = os::allpass(df[3], x, dg2);
        for (int j = 0; j < 4; j++) x = os::allpass(cd4[j], x, dg2);
        x = os::allpass(cx[0], x, dg2); x = os::allpass(cx[1], x, dg2);
        float o[N], s1 = me * m1.next(), s2 = me * m2.next();
        for (int j = 0; j < N; j++) {
            float sj = ((j & 1) ? s2 : s1) * ((j & 2) ? -1.0f : 1.0f);   /* every line moves, in pairs of opposite sign */
            float r = l[j].tapf((float)L[j] + sj);
            lpz[j] += c_damp * (r - lpz[j]);
            o[j] = lpz[j] * g[j];
        }
        o[1] = os::allpass(ia[0], o[1], 0.5f * df_); o[6] = os::allpass(ia[1], o[6], 0.5f * df_);
        for (int s = 1; s < N; s <<= 1)
            for (int j = 0; j < N; j += 2 * s)
                for (int q = j; q < j + s; q++) { float a = o[q], b = o[q + s]; o[q] = a + b; o[q + s] = a - b; }
        for (int j = 0; j < N; j++) l[j].in(x + o[j] * 0.35355339f);
        float y = (lpz[0] - lpz[1] + lpz[2] - lpz[3] + lpz[4] - lpz[5] + lpz[6] - lpz[7]) * 0.36f;
        ho += hc * (y - ho); y -= ho;
        return cuts.tick(y) * level;
    }
};
OS_EFFECT(Cloud)
