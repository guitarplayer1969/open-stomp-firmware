/* Your HX One favorite "DLX Comp Subtle" (Deluxe Comp, a Line 6 original): Threshold -36 dB, Ratio 2, Attack 0.051, Release
 * 0.597, Knee 6 dB, Level +4 dB, Mix 0.74 (a parallel blend with the dry). Our own feed-forward compressor with a soft knee. */
#pragma once
#include "../../drive_core.h"

struct DlxCompSubtle : os::Effect<DlxCompSubtle> {
    static constexpr os::Info info = os::Info{"DLX Comp Subtle", os::Kind::Drive}.id("mh.hx-dlx-comp-subtle").author("Michael H.");
    os::Knob threshold{"Threshold", -60.0f, 0.0f, -36.0f, os::Unit::dB};
    os::Knob ratio{"Ratio", 1.0f, 20.0f, 2.0f};
    os::Knob attack{"Attack", 0.0f, 1.0f, 0.051f};
    os::Knob release{"Release", 0.0f, 1.0f, 0.597f};
    os::Knob knee{"Knee", 0.0f, 12.0f, 6.0f, os::Unit::dB};
    os::Knob level{"Level", -12.0f, 12.0f, 4.0f, os::Unit::dB};
    os::Knob mix{"Mix", 0.0f, 1.0f, 0.74f, os::Unit::Percent};
    float env = 0.0f, k_att = 0.0f, k_rel = 0.0f;
    os::Smooth lv;

    void init(os::Host &) {}
    void knobs_changed()
    {
        float att_ms = 0.5f * os::exp2(attack * 7.6f), rel_ms = 40.0f * os::exp2(release * 6.0f);      /* 0.5 .. 100 ms, 40 ms .. 2.6 s */
        k_att = 1.0f - os::exp2(-1.44269504f / (att_ms * 0.001f * fs()));
        k_rel = 1.0f - os::exp2(-1.44269504f / (rel_ms * 0.001f * fs()));
        lv.to(os::db_to_gain(level));
    }
    void block() { lv.glide(glide_k()); }
    void run(const float *x, float *y, int n)
    {
        const float slope = 1.0f / (float)ratio - 1.0f, kn = os::clamp(knee, 0.1f, 12.0f), thr = threshold, m = mix, inv = 1.0f / (float)n;
        for (int i = 0; i < n; i++) {
            float a = x[i] < 0 ? -x[i] : x[i];
            env += (a - env) * (a > env ? k_att : k_rel);
            float over = os::gain_to_db(env + 1e-9f) - thr;
            float u = over + 0.5f * kn; u = u < 0 ? 0 : u > kn ? kn : u;
            float o2 = over - 0.5f * kn; o2 = o2 < 0 ? 0 : o2;
            float gr = slope * (u * u * (0.5f / kn) + o2);
            y[i] = (x[i] * (1.0f - m) + x[i] * os::db_to_gain(gr) * m) * lv.at((float)(i + 1) * inv);
        }
    }
};
OS_EFFECT(DlxCompSubtle)
