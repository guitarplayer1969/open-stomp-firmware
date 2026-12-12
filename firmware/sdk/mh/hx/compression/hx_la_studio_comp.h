/* Your HX One presets "LA Comp 1" / "Astc Studio Comp" (LA Studio Comp, based on the Teletronix LA-2A): Peak Reduction 0.78, Gain 0.62,
 * Comp, Emphasis 0.09, Mix 1.0, Level 0 dB (the acoustic one: 0.71, 0.55, Comp, 0.09, 1.0, -8 dB). Our own opto-style leveler: a smooth,
 * program-dependent compressor with a fast first release and a slow tail, a soft knee, Comp (3:1) or Limit (10:1), Peak
 * Reduction lowering the threshold, Emphasis lifting the highs in the detector (so they are squeezed more), Gain after the
 * compression, Mix blending the dry back in. The order of the six stored values is our reading, matched to Line 6's control
 * list; the amounts are ours. */
#pragma once
#include "../../drive_core.h"

struct LaStudioComp : os::Effect<LaStudioComp> {
    static constexpr os::Info info = os::Info{"LA Studio Comp", os::Kind::Drive}.id("mh.hx-la-studio-comp").author("Michael H.");
    static constexpr const char *CL[2] = {"Comp", "Limit"};
    os::Knob peak{"Peak Reduction", 0.0f, 1.0f, 0.78f};
    os::Knob gain{"Gain", 0.0f, 1.0f, 0.62f};
    os::Knob cl{"Comp/Limit", CL, 2, 0};
    os::Knob emphasis{"Emphasis", 0.0f, 1.0f, 0.09f};
    os::Knob mix{"Mix", 0.0f, 1.0f, 1.0f, os::Unit::Percent};
    os::Knob level{"Level", -12.0f, 12.0f, 0.0f, os::Unit::dB};
    os::Biquad emph;
    float env = 0.0f, gf = 0.0f, gs = 0.0f, ka = 0.0f, krf = 0.0f, krs = 0.0f, kd = 0.0f;
    float thr = 0.0f, slope = 0.0f, mk = 1.0f;
    os::Smooth lv;
    void init(os::Host &) {}
    void knobs_changed()
    {
        float p = os::clamp(peak, 0.0f, 1.0f);
        thr = os::lin(p, -4.0f, -42.0f);
        slope = cl.value() > 0.5f ? 1.0f / 10.0f - 1.0f : 1.0f / 3.0f - 1.0f;
        mk = os::db_to_gain(os::lin(gain, -6.0f, 24.0f) * 0.55f);               /* (partly auto: half the knob's dB is makeup) */
        emph.high_shelf(3000.0f, os::lin(emphasis, 0.0f, 10.0f), fs());
        ka = 1.0f - os::exp2(-1.44269504f / (0.010f * fs()));
        krf = 1.0f - os::exp2(-1.44269504f / (0.18f * fs()));
        krs = 1.0f - os::exp2(-1.44269504f / (2.0f * fs()));
        kd = 1.0f - os::exp2(-1.44269504f / (0.004f * fs()));
        lv.to(os::db_to_gain(level));
    }
    void block() { lv.glide(glide_k()); }
    void run(const float *x, float *y, int n)
    {
        const float m = mix, inv = 1.0f / (float)n, kn = 8.0f;
        for (int i = 0; i < n; i++) {
            float d = emph.tick(x[i]); d = d < 0 ? -d : d;
            env += (d - env) * (d > env ? kd : krf);
            float over = os::gain_to_db(env + 1e-9f) - thr;
            float u = over + 0.5f * kn; u = u < 0 ? 0 : u > kn ? kn : u;
            float o2 = over - 0.5f * kn; o2 = o2 < 0 ? 0 : o2;
            float gr = -slope * (u * u * (0.5f / kn) + o2);                         /* dB of reduction, positive */
            gf += (gr - gf) * (gr > gf ? ka : krf);
            gs += (gr - gs) * (gr > gs ? ka : krs);
            float red = 0.65f * gf + 0.35f * gs;
            float c = x[i] * os::db_to_gain(-red) * mk;
            y[i] = (x[i] * (1.0f - m) + c * m) * lv.at((float)(i + 1) * inv);
        }
    }
};
OS_EFFECT(LaStudioComp)
