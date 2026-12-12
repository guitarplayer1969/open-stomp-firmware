/* The plate tank behind Plate Cuts and Shimmer Cuts (Dattorro's 1997 plate, scaled to 48 kHz; with shimmer, an octave-up
 * pitch shifter in the tank). Ported from our build; our own code. SHIM: false = plate (decay, pre-delay, tone),
 * true = shimmer (decay, amount, tone). */
#pragma once
#include "rev_common.h"

namespace mh {

template <bool SHIM> struct PlateCore {
    os::DelayLine pre, d1, d2, d3, d4, a1, a2, m1, m2, t1, t2, t3, t4;
    os::Ring ps;
    float bw = 0, dl = 0, dr = 0, lend = 0, rend = 0, ppos = 0, shz = 0, dec = 0.5f, damp = 0.3f;
    float fs = 48000.0f, shim = 0.0f, sh_c = 0.0f, L1 = 0.0f, L2 = 0.0f;
    int pd = 1;
    os::Lfo mo;

    void init(os::Host &h, float f)
    {
        fs = f;
        pre.init(h, 9600);
        d1.init(h, sc(142)); d2.init(h, sc(107)); d3.init(h, sc(379)); d4.init(h, sc(277));
        m1.init(h, sc(672) + 64); t1.init(h, sc(4453)); a1.init(h, sc(1800)); t2.init(h, sc(3720));
        m2.init(h, sc(908) + 64); t3.init(h, sc(4217)); a2.init(h, sc(2656)); t4.init(h, sc(3163));
        if (SHIM) ps.init(h, 4096);
        L1 = (float)sc(672) + 30.0f; L2 = (float)sc(908) + 30.0f;
        float w = os::two_pi * 300.0f / fs; sh_c = w / (1.0f + w);
    }
    /* once per block: k0, k1, k2 = the knobs; kc = the glide */
    void block(float k0, float k1, float k2, float kc, int n)
    {
        float tdec = SHIM ? 0.3f + 0.55f * os::clamp(k0, 0.0f, 1.0f) : 0.3f + 0.67f * os::clamp(k0, 0.0f, 1.0f);
        float tone = os::clamp(k2, 0.0f, 1.0f);
        shim = SHIM ? 0.55f * os::clamp(k1, 0.0f, 1.0f) : 0.0f;
        dec += (tdec - dec) * kc;
        damp += ((1.0f - tone) * 0.7f + 0.0005f - damp) * kc;
        pd = SHIM ? 1 : (int)(os::clamp(k1, 0.0f, 200.0f) * 0.001f * fs) + 1;
        mo.block(1.0f, n, fs);
    }
    static float mod_ap(os::DelayLine &d, float x, float g, float len)
    {
        float z = d.tapf(len), v = x - g * z;
        d.in(v);
        return z + g * v;
    }
    float tick(float in)
    {
        const float e = 16.0f * S48, W = 2048.0f;
        pre.in(in);
        float x = pre.tap(pd) * 0.5f;
        bw += 0.9995f * (x - bw);
        x = os::allpass(d1, bw, 0.75f); x = os::allpass(d2, x, 0.75f); x = os::allpass(d3, x, 0.625f); x = os::allpass(d4, x, 0.625f);
        if (SHIM) {                                          /* octave up (two heads, crossfaded) of the tank */
            ps.push(0.5f * (lend + rend));
            ppos += 1.0f / W; if (ppos >= 1.0f) ppos -= 1.0f;
            float p2 = ppos + 0.5f >= 1.0f ? ppos - 0.5f : ppos + 0.5f;
            float a = 2.0f * ppos - 1.0f, w1 = 1.0f - (a < 0.0f ? -a : a);
            float up = ps.read(2.0f + W * (1.0f - ppos)) * w1 + ps.read(2.0f + W * (1.0f - p2)) * (1.0f - w1);
            float hpo = up - shz; shz += sh_c * hpo;         /* no low octave mud */
            x += shim * hpo;
        }
        float s = mo.next();
        float l = mod_ap(m1, x + dec * rend, -0.7f, L1 + e * s);
        float tl = t1.out(); t1.in(l);
        dl += (1.0f - damp) * (tl - dl);
        float l2 = os::allpass(a1, dl * dec, 0.5f);
        float new_l = t2.out(); t2.in(l2);
        float r = mod_ap(m2, x + dec * lend, -0.7f, L2 - e * s);
        float tr = t3.out(); t3.in(r);
        dr += (1.0f - damp) * (tr - dr);
        float r2 = os::allpass(a2, dr * dec, 0.5f);
        float new_r = t4.out(); t4.in(r2);
        lend = os::sat(new_l); rend = os::sat(new_r);
        float yl = t3.tap(sc(266)) + t3.tap(sc(2974)) - a2.tap(sc(1913)) + t4.tap(sc(1996)) - t1.tap(sc(1990))
                 - a1.tap(sc(187)) - t2.tap(sc(1066));
        float yr = t1.tap(sc(353)) + t1.tap(sc(3627)) - a1.tap(sc(1228)) + t2.tap(sc(2673)) - t3.tap(sc(2111))
                 - a2.tap(sc(335)) - t4.tap(sc(121));
        return (yl + yr) * 0.3f;
    }
};

}  // namespace mh
