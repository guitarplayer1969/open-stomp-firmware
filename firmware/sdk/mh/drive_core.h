/* The shared engine for Michael's drives (ported from the custom build's dsp/od_fx.h drive engine, our own code):
 * high-pass that keeps some of the lows, gain, a pre low-pass, a clip stage at 4x oversampling (a knee per polarity,
 * a bias), a DC blocker, a tone stage (a low-pass, or a low and a high shelf), a fixed low-pass, optional clean lows
 * blended back, and the level. Each drive fills a Cfg from its knobs. */
#pragma once
#include "../os/osfx.h"

namespace mh {

struct Cfg {
    float hp_hz = 30, keep = 1, gain_db = 0, lp_pre_hz = 20000;
    float knee_p = 0, knee_n = 0, bias = 0;
    int post = 0;                                            /* 0: tone is a low-pass (lp_hz); 1: two shelves */
    float lp_hz = 20000, bass_db = 0, treble_db = 0, lp_fix_hz = 20000, low_blend = 0, low_hz = 120;
    float out_db = 0;
    /* post == 3 (Acoustic Pre): low shelf, mid peak, treble shelf, presence shelf, notch (notch_hz 0: off) */
    float mid_db = 0, mid_hz = 800, pres_db = 0, notch_hz = 0;
    /* compressor (Ross Comp) */
    bool comp = false;
    float thr_db = 0, ratio = 1, knee_db = 6, att_ms = 5, rel_ms = 200, makeup_db = 0;
};

struct DriveCore {
    Cfg c;
    os::LowPass1 hp_lp, lp_pre, lp_fix, low_lp;
    os::Oversample4 up;
    os::DcBlock dc;
    os::Biquad b1, b2, b3, b4, b5;
    float env = 0, k_att = 0, k_rel = 0;
    os::Smooth gain, out;
    float bias_out = 0;

    void init() { up.init(); }
    void setup(const Cfg &n, float fs)
    {
        c = n;
        hp_lp.set(c.hp_hz, fs);
        lp_pre.set(c.lp_pre_hz > 0.45f * fs ? 0.45f * fs : c.lp_pre_hz, fs);
        if (c.lp_pre_hz >= 20000.0f) lp_pre.a = 1.0f;
        lp_fix.set(c.lp_fix_hz > 0.45f * fs ? 0.45f * fs : c.lp_fix_hz, fs);
        if (c.lp_fix_hz >= 20000.0f) lp_fix.a = 1.0f;
        low_lp.set(c.low_hz, fs);
        if (c.post == 0) { if (c.lp_hz > 0.45f * fs) b1.flat(); else b1.lowpass(c.lp_hz, 0.70710678f, fs); b2.flat(); }
        else if (c.post == 1) { b1.low_shelf(100.0f, c.bass_db, fs); b2.high_shelf(3500.0f, c.treble_db, fs); }
        else {
            b1.low_shelf(85.0f, c.bass_db, fs); b2.peak(c.mid_hz, 0.8f, c.mid_db, fs);
            b3.high_shelf(3500.0f, c.treble_db, fs); b4.high_shelf(9000.0f, c.pres_db, fs);
            if (c.notch_hz > 0.0f) b5.notch(c.notch_hz, 4.0f, fs); else b5.flat();
        }
        k_att = 1.0f - os::exp2(-1.44269504f / (c.att_ms * 0.001f * fs));
        k_rel = 1.0f - os::exp2(-1.44269504f / (c.rel_ms * 0.001f * fs));
        gain.to(os::db_to_gain(c.gain_db));
        out.to(os::db_to_gain(c.out_db));
        bias_out = os::asym_clip(c.bias, c.knee_p, c.knee_n, 1.0f);
    }
    void glide(float k) { gain.glide(k); out.glide(k); }
    void run(const float *x, float *y, int n)
    {
        float w[os::MAX_BLOCK], inv = 1.0f / (float)n;
        if (c.comp) {
            const float slope = 1.0f / c.ratio - 1.0f, kn = c.knee_db;
            for (int i = 0; i < n; i++) {
                float a = x[i] < 0 ? -x[i] : x[i];
                env += (a - env) * (a > env ? k_att : k_rel);
                float over = os::gain_to_db(env + 1e-9f) - c.thr_db;
                float u = over + 0.5f * kn; u = u < 0 ? 0 : u > kn ? kn : u;
                float o2 = over - 0.5f * kn; o2 = o2 < 0 ? 0 : o2;
                float gr = slope * (u * u * (0.5f / kn) + o2);
                y[i] = lp_fix.tick(x[i] * os::db_to_gain(gr + c.makeup_db)) * out.at((float)(i + 1) * inv);
            }
            return;
        }
        const float keep_hp = 1.0f - c.keep;
        for (int i = 0; i < n; i++) {
            float v = x[i];
            v = v - keep_hp * hp_lp.tick(v);
            w[i] = lp_pre.tick(v * gain.at((float)(i + 1) * inv));
        }
        const float tp = c.knee_p, tn = c.knee_n, b = c.bias, sb = bias_out;
        up.run(w, n, [tp, tn, b, sb](float s) { return os::asym_clip(s + b, tp, tn, 1.0f) - sb; });
        for (int i = 0; i < n; i++) w[i] = dc.tick(w[i]);
        b1.run(w, n); b2.run(w, n);
        if (c.post == 3) { b3.run(w, n); b4.run(w, n); b5.run(w, n); }
        for (int i = 0; i < n; i++) {
            float v = lp_fix.tick(w[i]);
            if (c.low_blend > 0.0f) v += c.low_blend * low_lp.tick(x[i]);
            y[i] = v * out.at((float)(i + 1) * inv);
        }
    }
};

}  // namespace mh
