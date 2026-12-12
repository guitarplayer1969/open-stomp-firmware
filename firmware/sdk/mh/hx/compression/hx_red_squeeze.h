/* "Red Squeeze" (a Line 6 model of the MXR Dyna Comp), from the HX One default preset: Sensitivity 0.44. Our own two-control compressor in
 * that style: a fast, squashing feed-forward compressor with a low threshold at high Sensitivity and a quick attack that
 * lets a little pick through, a medium release, and Level to set the output. Only Sensitivity is known from the preset; the Level
 * default is ours (unity at the middle). */
#pragma once
#include "../../drive_core.h"

struct RedSqueeze : os::Effect<RedSqueeze> {
    static constexpr os::Info info = os::Info{"Red Squeeze", os::Kind::Drive}.id("mh.hx-red-squeeze").author("Michael H.");
    os::Knob sens{"Sensitivity", 0.0f, 1.0f, 0.44f};
    os::Knob level{"Level", 0.0f, 1.0f, 0.5f};
    float env = 0.0f, ka = 0.0f, kr = 0.0f, thr = 0.0f, mk = 1.0f;
    os::Smooth lv;
    void init(os::Host &) {}
    void knobs_changed()
    {
        thr = os::lin(sens, -8.0f, -46.0f);
        mk = os::db_to_gain(-thr * (1.0f - 1.0f / 8.0f) * 0.5f);
        ka = 1.0f - os::exp2(-1.44269504f / (0.003f * fs()));
        kr = 1.0f - os::exp2(-1.44269504f / (0.22f * fs()));
        lv.to(os::db_to_gain(os::lin(level, -18.0f, 6.0f)));
    }
    void block() { lv.glide(glide_k()); }
    void run(const float *x, float *y, int n)
    {
        const float slope = 1.0f / 8.0f - 1.0f, kn = 6.0f, inv = 1.0f / (float)n;
        for (int i = 0; i < n; i++) {
            float a = x[i] < 0 ? -x[i] : x[i];
            env += (a - env) * (a > env ? ka : kr);
            float over = os::gain_to_db(env + 1e-9f) - thr;
            float u = over + 0.5f * kn; u = u < 0 ? 0 : u > kn ? kn : u;
            float o2 = over - 0.5f * kn; o2 = o2 < 0 ? 0 : o2;
            float gr = slope * (u * u * (0.5f / kn) + o2);
            y[i] = x[i] * os::db_to_gain(gr) * mk * lv.at((float)(i + 1) * inv);
        }
    }
};
OS_EFFECT(RedSqueeze)
