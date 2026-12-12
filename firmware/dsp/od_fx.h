/* OD/FX block types 1..9, named and laid out like stock's (Dual Stomp Lite: Red Comp, RS Comp, Yellow Dist,
 * Boost RC, Boost AC, Red Drive, Cruncher, Face Fuzz, ST Drive; knob names and order from open-stomp-lib's
 * catalog). Type 0, "Drive", is os_dsp.cpp's original drive. Written for this project from how these circuit
 * styles behave; no code or data from SORAN's firmware.
 *
 *   Drive engine (types 3..9): pre-filter (one-pole high-pass that keeps `keep` of the lows) -> gain -> one-pole
 *     low-pass (op-amp bandwidth) -> 4x oversampled waveshaper (knee per polarity, negative-side ceiling, bias)
 *     -> DC blocker -> post filter (two biquads: low-pass sweep, bass/treble shelves, or tilt) -> fixed one-pole
 *     low-pass -> output level; ST Drive adds back a clean low band (bass stays solid).
 *   Compressor engine (types 1, 2): peak detector with attack/release, soft-knee gain computer in dB, make-up,
 *     a fixed one-pole low-pass (these pedals are a little dark).
 *
 * Knobs k[0..3] are 0..1, in the order the UI shows them (stock's). All controls glide per block; filter
 * coefficients follow the glided knobs. Nothing allocates; the oversampler is the caller's. */
#pragma once
#include "os_math.h"
#include "arm_math.h"

namespace odfx {
#define ODFX_SETUP __attribute__((optimize("Os"), noinline))   /* per knob change, not per sample: small code */

enum { T_DRIVE = 0, T_RED_COMP, T_RS_COMP, T_YELLOW_DIST, T_BOOST_RC, T_BOOST_AC, T_RED_DRIVE, T_CRUNCHER,
       T_FACE_FUZZ, T_ST_DRIVE,
       /* added after the Lite's nine (old presets keep their numbers): the Dual Stomp's other drives, plus Timmy */
       T_DS1, T_TS9, T_BD2, T_KLONE, T_RATT2, T_MUFF, T_BOOST, T_TIMMY,
       /* build 78: preamps (tube studio mic pre, tube bass DI, acoustic FET pre) and two clean FET boosts */
       T_STUDIO, T_BASSDI, T_ACOUSTIC, T_JFET, T_ROSS, T_COUNT };
constexpr int ODK = 8;                                    /* knobs per type (the Acoustic Pre uses eight) */
constexpr int OS = 4;
constexpr float TWO_PI = 6.28318531f;

struct Cfg {
    bool comp = false;
    /* drive engine */
    float hp_hz = 30, keep = 1, gain_db = 0, lp_pre_hz = 20000;
    float knee_p = 0, knee_n = 0, ceil_n = 1, bias = 0;
    int post = 0;                                         /* 0 low-pass sweep, 1 shelves, 2 tilt */
    float lp_hz = 20000, bass_db = 0, treble_db = 0, tilt_db = 0, lp_fix_hz = 20000, low_blend = 0;
    float low_hz = 120;                                   /* corner of the clean band low_blend adds back */
    /* post == 3 (Acoustic Pre): five biquads: low shelf, mid peak, treble shelf, presence shelf, notch (hz 0: off) */
    float mid_db = 0, mid_hz = 800, pres_db = 0, notch_hz = 0;
    /* compressor */
    float thr_db = 0, ratio = 1, knee_db = 6, att_ms = 5, rel_ms = 200, makeup_db = 0;
    /* both */
    float out_db = 0;
};

inline float lin(float k, float a, float b) { return a + (b - a) * k; }
inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

/* Loudness: for the distortion types, dB added at the gain knob's 0, 1/4, 1/2, 3/4, 1 so that the level knob at noon
 * matches bypass at any gain (measured with tools/od_check.py --calibrate on a -20 dBFS RMS bass line; the level knob
 * then gives -15..+15 dB around that). */
constexpr float GAIN_COMP[T_COUNT][5] = {
    /* Drive (not used) */ {0.00f, 0.00f, 0.00f, 0.00f, 0.00f},
    /* Red Comp */ {0.00f, 0.00f, 0.00f, 0.00f, 0.00f},
    /* RS Comp */ {0.00f, 0.00f, 0.00f, 0.00f, 0.00f},
    /* Yellow Dist */ {0.07f, -8.10f, -13.83f, -16.79f, -18.27f},
    /* Boost RC */ {0.00f, 0.00f, 0.00f, 0.00f, 0.00f},
    /* Boost AC */ {0.00f, 0.00f, 0.00f, 0.00f, 0.00f},
    /* Red Drive */ {2.38f, -4.95f, -10.62f, -14.53f, -16.93f},
    /* Cruncher */ {-11.19f, -14.49f, -16.45f, -17.55f, -18.15f},
    /* Face Fuzz */ {-9.97f, -13.67f, -15.70f, -16.76f, -17.28f},
    /* ST Drive */ {0.65f, -6.04f, -11.87f, -15.55f, -17.57f},
    /* DS1 */ {-7.51f, -14.42f, -17.68f, -19.05f, -19.68f},
    /* TS9 */ {5.65f, -1.86f, -8.12f, -12.78f, -15.85f},
    /* BD2 */ {-2.65f, -10.11f, -14.88f, -17.58f, -18.98f},
    /* Klone */ {-3.40f, -7.17f, -11.75f, -15.11f, -17.15f},
    /* Ratt2 */ {-6.21f, -14.34f, -17.85f, -19.02f, -19.42f},
    /* Muff */ {-14.21f, -16.70f, -18.25f, -19.15f, -19.66f},
    /* Boost */ {0.00f, 0.00f, 0.00f, 0.00f, 0.00f},
    /* Timmy */ {4.15f, -4.77f, -11.75f, -15.78f, -17.87f},
    /* Studio, Bass DI, Acoustic, JFET, Ross Comp (level set in configure) */
    {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
};
inline float gain_comp(int t, float k)
{
    float x = clamp01(k) * 4.0f;
    int i = (int)x;
    if (i > 3) i = 3;
    return GAIN_COMP[t][i] + (GAIN_COMP[t][i + 1] - GAIN_COMP[t][i]) * (x - (float)i);
}

/* knob settings -> engine settings, per type. out_db includes loudness compensation for the gain. */
ODFX_SETUP static void configure(int t, const float *k, Cfg &c)
{
    c = Cfg();
    switch (t) {
    case T_RED_COMP:                                      /* OUTPUT, SENSITIVITY: fast, firm, a bit dark */
        c.comp = true; c.thr_db = lin(k[1], -8, -42); c.ratio = 8; c.knee_db = 4; c.att_ms = 3; c.rel_ms = 250;
        c.makeup_db = -c.thr_db * (1 - 1 / c.ratio) * 0.55f; c.lp_fix_hz = 7000; c.out_db = lin(k[0], -18, 12);
        break;
    case T_RS_COMP:                                       /* SUSTAIN, LEVEL: slower, softer knee, smoother */
        c.comp = true; c.thr_db = lin(k[0], -8, -38); c.ratio = 5; c.knee_db = 12; c.att_ms = 9; c.rel_ms = 400;
        c.makeup_db = -c.thr_db * (1 - 1 / c.ratio) * 0.55f; c.lp_fix_hz = 10000; c.out_db = lin(k[1], -18, 12);
        break;
    case T_YELLOW_DIST:                                   /* OUTPUT, DISTORTION: op-amp gain, diodes to ground */
        c.hp_hz = 250; c.keep = 0.3f; c.gain_db = lin(k[1], 6, 40); c.lp_pre_hz = 9000;
        c.knee_p = c.knee_n = 0.45f; c.post = 0; c.lp_hz = 20000; c.lp_fix_hz = 4800;
        c.out_db = lin(k[0], -15, 15) + gain_comp(t, k[1]);
        break;
    case T_BOOST_RC:                                      /* GAIN, VOLUME, BASS, TREBLE: clean, big headroom */
        c.hp_hz = 25; c.keep = 0; c.gain_db = lin(k[0], 0, 20); c.knee_p = c.knee_n = 0.85f;
        c.post = 1; c.bass_db = lin(k[2], -15, 15); c.treble_db = lin(k[3], -15, 15);
        c.out_db = lin(k[1], -18, 12) - 0.5f * c.gain_db;
        break;
    case T_BOOST_AC:                                      /* GAIN, VOLUME, BASS, TREBLE: pushes into soft clipping */
        c.hp_hz = 60; c.keep = 0.5f; c.gain_db = lin(k[0], 0, 26); c.lp_pre_hz = 12000;
        c.knee_p = c.knee_n = 0.3f; c.bias = 0.05f; c.post = 1;
        c.bass_db = lin(k[2], -12, 12); c.treble_db = lin(k[3], -12, 12);
        c.out_db = lin(k[1], -18, 12) - 0.6f * c.gain_db;
        break;
    case T_RED_DRIVE:                                     /* DRIVE, TONE, LEVEL: mid-hump overdrive */
        c.hp_hz = 700; c.keep = 0.25f; c.gain_db = lin(k[0], 8, 42); c.lp_pre_hz = 6000;
        c.knee_p = c.knee_n = 0.1f; c.post = 0; c.lp_hz = 700.0f * osm::exp2(k[1] * 3.3f);   /* 700 Hz .. 6.9 kHz */
        c.out_db = lin(k[2], -15, 15) + gain_comp(t, k[0]);
        break;
    case T_CRUNCHER:                                      /* VOLUME, TONE, GAIN: high gain, asymmetric */
        c.hp_hz = 120; c.keep = 0.6f; c.gain_db = lin(k[2], 16, 46); c.lp_pre_hz = 4000;
        c.knee_p = 0.35f; c.knee_n = 0.2f; c.ceil_n = 0.8f; c.bias = 0.1f;
        c.post = 2; c.tilt_db = lin(k[1], -10, 10); c.lp_fix_hz = 7000;
        c.out_db = lin(k[0], -15, 15) + gain_comp(t, k[2]);
        break;
    case T_FACE_FUZZ:                                     /* GAIN, TONE, OUTPUT: full bass, lopsided clipping */
        c.hp_hz = 30; c.keep = 1; c.gain_db = lin(k[0], 12, 44); c.lp_pre_hz = 6000;
        c.knee_p = 0.5f; c.knee_n = 0.0f; c.ceil_n = 0.6f; c.bias = 0.3f;
        c.post = 0; c.lp_hz = 1500.0f * osm::exp2(k[1] * 2.75f);                            /* 1.5 .. 10 kHz */
        c.out_db = lin(k[2], -15, 15) + gain_comp(t, k[0]);
        break;
    case T_ST_DRIVE:                                      /* VOLUME, GAIN, FILTER: bass/amp-style drive */
        c.hp_hz = 150; c.keep = 0.4f; c.gain_db = lin(k[1], 0, 38); c.lp_pre_hz = 7000;
        c.knee_p = 0.2f; c.knee_n = 0.2f; c.bias = 0.08f; c.post = 2; c.tilt_db = lin(k[2], -8, 10);
        c.lp_fix_hz = 9000; c.low_blend = 0.5f;
        c.out_db = lin(k[0], -15, 15) + gain_comp(t, k[1]);
        break;
    case T_DS1:                                           /* GAIN, TONE, VOLUME: transistor + op-amp, hard diodes to ground */
        c.hp_hz = 100; c.keep = 0.35f; c.gain_db = lin(k[0], 10, 44); c.lp_pre_hz = 8000;
        c.knee_p = c.knee_n = 0.6f; c.post = 1;                                              /* tone: lows <-> highs, */
        c.bass_db = lin(k[1], 6, -4); c.treble_db = lin(k[1], -10, 9); c.lp_fix_hz = 6500;   /* a dip between */
        c.out_db = lin(k[2], -15, 15) + gain_comp(t, k[0]);
        break;
    case T_TS9:                                           /* DRIVE, TONE, LEVEL: mid hump, soft feedback diodes */
        c.hp_hz = 720; c.keep = 0.2f; c.gain_db = lin(k[0], 6, 40); c.lp_pre_hz = 5500;
        c.knee_p = c.knee_n = 0.05f; c.post = 0; c.lp_hz = 1000.0f * osm::exp2(k[1] * 2.9f);  /* 1 .. 7.5 kHz */
        c.lp_fix_hz = 8000;
        c.out_db = lin(k[2], -15, 15) + gain_comp(t, k[0]);
        break;
    case T_BD2:                                           /* LEVEL, TONE, GAIN: full range, amp-like, a bit lopsided */
        c.hp_hz = 80; c.keep = 0.55f; c.gain_db = lin(k[2], 4, 40); c.lp_pre_hz = 9000;
        c.knee_p = 0.25f; c.knee_n = 0.2f; c.bias = 0.04f; c.post = 1;
        c.bass_db = 1.0f; c.treble_db = lin(k[1], -9, 9); c.lp_fix_hz = 9500;
        c.out_db = lin(k[0], -15, 15) + gain_comp(t, k[2]);
        break;
    case T_KLONE:                                         /* VOLUME, DRIVE, TONE: clean + clipped blend, mid push */
        c.hp_hz = 400; c.keep = 0.45f; c.gain_db = lin(k[1], 3, 32); c.lp_pre_hz = 6500;
        c.knee_p = c.knee_n = 0.35f; c.post = 1; c.treble_db = lin(k[2], -10, 10); c.lp_fix_hz = 10000;
        c.low_blend = lin(k[1], 0.8f, 0.25f); c.low_hz = 1200;                  /* less clean as the drive goes up */
        c.out_db = lin(k[0], -15, 15) + gain_comp(t, k[1]);
        break;
    case T_RATT2:                                         /* DIST, FILTER, VOLUME: big op-amp gain, hard clipping */
        c.hp_hz = 560; c.keep = 0.35f; c.gain_db = lin(k[0], 14, 52); c.lp_pre_hz = 5000;
        c.knee_p = c.knee_n = 0.7f; c.post = 0; c.lp_hz = 9000.0f * osm::exp2(-k[1] * 3.6f);  /* 9 kHz .. 740 Hz */
        c.lp_fix_hz = 8000;                                                   /* (turned up = darker, like the pedal) */
        c.out_db = lin(k[2], -15, 15) + gain_comp(t, k[0]);
        break;
    case T_MUFF:                                          /* VOLUME, TONE, SUSTAIN: cascaded fuzz, scooped tone */
        c.hp_hz = 60; c.keep = 0.85f; c.gain_db = lin(k[2], 20, 48); c.lp_pre_hz = 4500;
        c.knee_p = c.knee_n = 0.15f; c.bias = 0.03f; c.post = 1;
        c.bass_db = lin(k[1], 8, -6); c.treble_db = lin(k[1], -6, 9); c.lp_fix_hz = 6000;
        c.out_db = lin(k[0], -15, 15) + gain_comp(t, k[2]);
        break;
    case T_BOOST:                                         /* GAIN BOOST, VOLUME: clean boost, a touch of sparkle */
        c.hp_hz = 30; c.keep = 0; c.gain_db = lin(k[0], 0, 20); c.knee_p = c.knee_n = 0.9f;
        c.post = 1; c.bass_db = 1.5f; c.treble_db = 1.5f;
        c.out_db = lin(k[1], -18, 12) - 0.5f * c.gain_db;
        break;
    case T_TIMMY:                                         /* VOLUME, GAIN, BASS, TREBLE: transparent; cut-only EQ */
        c.hp_hz = 400; c.keep = lin(k[2], 0.15f, 1); c.gain_db = lin(k[1], 0, 36); c.lp_pre_hz = 12000;
        c.knee_p = c.knee_n = 0.3f; c.post = 0; c.lp_hz = 1500.0f * osm::exp2(k[3] * 3.5f);  /* 1.5 .. 17 kHz */
        c.out_db = lin(k[0], -15, 15) + gain_comp(t, k[1]);
        break;
    case T_STUDIO:                                        /* GAIN, HPF, LPF, OUTPUT: tube mic preamp (Requisite Y7 style) */
        c.hp_hz = 20.0f * osm::exp2(k[1] * 4.3f); c.keep = 0; c.gain_db = lin(k[0], 0, 24); c.lp_pre_hz = 18000;
        c.knee_p = c.knee_n = 0.5f; c.bias = 0.04f; c.post = 0; c.lp_hz = 20000.0f * osm::exp2(-k[2] * 4.3f);
        c.out_db = lin(k[3], -18, 12) - 0.5f * c.gain_db;
        break;
    case T_BASSDI:                                        /* VOLUME, BASS, TREBLE, LOW CUT: tube bass DI (Noble style) */
        c.hp_hz = k[3] > 0.5f ? 90.0f : 20.0f; c.keep = 0; c.gain_db = lin(k[0], 0, 20); c.lp_pre_hz = 20000;
        c.knee_p = c.knee_n = 0.6f; c.bias = 0.03f; c.post = 1;
        c.bass_db = lin(k[1], -12, 18); c.treble_db = lin(k[2], -12, 20);
        c.out_db = lin(k[0], -20, 0);
        break;
    case T_ACOUSTIC:                                      /* GAIN, VOLUME, BASS, MID, MID FREQ, PRESENCE, TREBLE, NOTCH (Para DI style) */
        c.hp_hz = 20; c.keep = 0; c.gain_db = lin(k[0], 0, 12); c.knee_p = c.knee_n = 0.95f; c.post = 3;
        c.bass_db = lin(k[2], -12, 12); c.mid_db = lin(k[3], -12, 12); c.mid_hz = 200.0f * osm::exp2(k[4] * 4.0f);
        c.pres_db = lin(k[5], -12, 12); c.treble_db = lin(k[6], -12, 12);
        c.notch_hz = k[7] < 0.02f ? 0.0f : 98.0f * osm::exp2(k[7] * 1.33f);                /* 98 .. 247 Hz; off at 0 */
        c.out_db = lin(k[1], -18, 12) - 0.3f * c.gain_db;
        break;
    case T_JFET:                                          /* BOOST, LEVEL, TONE, BASS: smooth, slightly compressed, warm */
        c.hp_hz = 20; c.keep = 0; c.gain_db = lin(k[0], 0, 20); c.lp_pre_hz = 14000;
        c.knee_p = c.knee_n = 0.45f; c.bias = 0.06f; c.post = 1;
        c.bass_db = lin(k[3], -9, 9); c.treble_db = lin(k[2], -9, 9);
        c.out_db = lin(k[1], -18, 12) - 0.5f * c.gain_db;
        break;
    case T_ROSS:                                          /* SENSITIVITY, RATIO, ATTACK, LEVEL: Ross / Dyna Comp style */
        c.comp = true; c.thr_db = lin(k[0], -6, -44); c.ratio = 1.5f * osm::exp2(k[1] * 3.7f); c.knee_db = 6;
        c.att_ms = 0.5f * osm::exp2(k[2] * 5.9f); c.rel_ms = 150;
        c.makeup_db = -c.thr_db * (1 - 1 / c.ratio) * 0.55f; c.lp_fix_hz = 12000; c.out_db = lin(k[3], -18, 12);
        break;
    default:
        break;
    }
}

/* waveshaper: slope 1 at 0; above the knee t a soft saturation toward 1 (t = 0: soft throughout, t -> 1: hard) */
inline float knee_sat(float a, float t)
{
    if (a <= t) return a;
    float u = (a - t) / (1.0f - t);
    return t + (1.0f - t) * u / (1.0f + u);
}
inline float shape(float x, float tp, float tn, float cn)
{
    return x >= 0.0f ? knee_sat(x, tp) : -cn * knee_sat(-x / cn, tn);
}

struct OnePole {                                          /* low-pass; high-pass = x - lp */
    float a = 1, y = 0;
    void set(float fc, float fs) { a = 1.0f - osm::exp2(-TWO_PI * fc / fs * 1.44269504f); if (a > 1) a = 1; }
    inline float tick(float x) { y += a * (x - y); return y; }
};

struct OdFx {
    float fs = 48000.0f;
    int type = -1;
    float sk[ODK] = {0};                           /* glided knobs */
    float g = 1, out = 1;                                 /* glided linear gains */
    float made[ODK] = {-1, -1, -1, -1, -1, -1, -1, -1};                     /* knobs the coefficients were made for */
    Cfg cfg;
    OnePole hp_lp, lp_pre, lp_fix, low_lp;
    float dc_x1 = 0, dc_y1 = 0, dc_a = 0.99869f;          /* ~10 Hz DC blocker after the shaper */
    arm_biquad_cascade_df2T_instance_f32 bq;
    float coef[25], state[10];
    float env = 0, k_att = 0, k_rel = 0;                  /* compressor */
    float in_env = 0, in_rel = 0.99985f;                  /* input peak, ~140 ms release at 48 kHz */
    float w[64];

    void init(float f) { fs = f; type = -1; in_env = 0; in_rel = osm::exp2(-1.44269504f / (0.14f * f)); }

    static void norm(float *c, float b0, float b1, float b2, float a0, float a1, float a2)
    {
        c[0] = b0 / a0; c[1] = b1 / a0; c[2] = b2 / a0; c[3] = -a1 / a0; c[4] = -a2 / a0;
    }
    void unity(float *c) { c[0] = 1; c[1] = c[2] = c[3] = c[4] = 0; }
    ODFX_SETUP void shelf(float *c, float f0, float db, bool high)
    {
        float A = osm::pow10(db * 0.025f), w0 = TWO_PI * f0 / fs, cw = osm::cos(w0), sw = osm::sin(w0);
        float s = 2.0f * __builtin_sqrtf(A) * sw * 0.70710678f;
        if (!high)
            norm(c, A * ((A + 1) - (A - 1) * cw + s), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - s),
                 (A + 1) + (A - 1) * cw + s, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - s);
        else
            norm(c, A * ((A + 1) + (A - 1) * cw + s), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - s),
                 (A + 1) - (A - 1) * cw + s, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - s);
    }
    ODFX_SETUP void peak(float *c, float f0, float db)      /* bell, Q about 0.8 */
    {
        float A = osm::pow10(db * 0.025f), w0 = TWO_PI * f0 / fs, cw = osm::cos(w0), al = osm::sin(w0) * 0.625f;
        norm(c, 1 + al * A, -2 * cw, 1 - al * A, 1 + al / A, -2 * cw, 1 - al / A);
    }
    ODFX_SETUP void notch(float *c, float f0)               /* narrow cut, Q about 4 */
    {
        float w0 = TWO_PI * f0 / fs, cw = osm::cos(w0), al = osm::sin(w0) * 0.125f;
        norm(c, 1, -2 * cw, 1, 1 + al, -2 * cw, 1 - al);
    }
    ODFX_SETUP void lowpass(float *c, float f0)
    {
        if (f0 > 0.45f * fs) { unity(c); return; }
        float w0 = TWO_PI * f0 / fs, cw = osm::cos(w0), alpha = osm::sin(w0) * 0.70710678f;
        norm(c, (1 - cw) * 0.5f, 1 - cw, (1 - cw) * 0.5f, 1 + alpha, -2 * cw, 1 - alpha);
    }

    /* coefficients and filter corners for the current knobs */
    ODFX_SETUP void make()
    {
        configure(type, sk, cfg);
        hp_lp.set(cfg.hp_hz, fs);
        lp_pre.set(cfg.lp_pre_hz > 0.45f * fs ? 0.45f * fs : cfg.lp_pre_hz, fs);
        if (cfg.lp_pre_hz >= 20000) lp_pre.a = 1;
        lp_fix.set(cfg.lp_fix_hz > 0.45f * fs ? 0.45f * fs : cfg.lp_fix_hz, fs);
        if (cfg.lp_fix_hz >= 20000) lp_fix.a = 1;
        low_lp.set(cfg.low_hz, fs);
        if (cfg.post == 0) { lowpass(coef, cfg.lp_hz); unity(coef + 5); }
        else if (cfg.post == 1) { shelf(coef, 100.0f, cfg.bass_db, false); shelf(coef + 5, 3500.0f, cfg.treble_db, true); }
        else if (cfg.post == 2) { shelf(coef, 400.0f, -0.5f * cfg.tilt_db, false); shelf(coef + 5, 1500.0f, 0.5f * cfg.tilt_db, true); }
        else {
            shelf(coef, 85.0f, cfg.bass_db, false); peak(coef + 5, cfg.mid_hz, cfg.mid_db);
            shelf(coef + 10, 3500.0f, cfg.treble_db, true); shelf(coef + 15, 9000.0f, cfg.pres_db, true);
            if (cfg.notch_hz > 0) notch(coef + 20, cfg.notch_hz); else unity(coef + 20);
        }
        k_att = 1.0f - osm::exp2(-1.44269504f / (cfg.att_ms * 0.001f * fs));
        k_rel = 1.0f - osm::exp2(-1.44269504f / (cfg.rel_ms * 0.001f * fs));
        for (int i = 0; i < ODK; i++) made[i] = sk[i];
    }

    /* a new type: clean state, knobs taken as they are (no glide from the old type's) */
    ODFX_SETUP void start(int t, const float *k)
    {
        type = t;
        for (int i = 0; i < ODK; i++) sk[i] = clamp01(k[i]);
        hp_lp.y = lp_pre.y = lp_fix.y = low_lp.y = 0;
        dc_x1 = dc_y1 = 0;
        for (int i = 0; i < 10; i++) state[i] = 0;
        env = 0;
        make();
        arm_biquad_cascade_df2T_init_f32(&bq, cfg.post == 3 ? 5 : 2, coef, state);
        g = osm::pow10(cfg.gain_db * 0.05f);
        out = osm::pow10(cfg.out_db * 0.05f);
    }

    /* n samples (n <= 64) of type t from x to y; up / down / ubuf: the caller's 4x oversampler */
    void process(int t, const float *k, const float *x, float *y, int n, float k_ctl,
                 arm_fir_interpolate_instance_f32 *up, arm_fir_decimate_instance_f32 *down, float *ubuf)
    {
        for (int i = 0; i < n; i++) {                     /* the input's peak level, kept whatever the type */
            float a = x[i] < 0 ? -x[i] : x[i];
            in_env = a > in_env ? a : in_env * in_rel;
        }
        if (t != type) {
            start(t, k);
            env = in_env;                                 /* a compressor starts at the input's level, not at */
        }                                                 /* silence (else: a burst of make-up gain) */
        bool moved = false;
        for (int i = 0; i < ODK; i++) {
            sk[i] += (clamp01(k[i]) - sk[i]) * k_ctl;
            float d = sk[i] - made[i];
            moved |= d > 0.002f || d < -0.002f;
        }
        if (moved) make();                                /* (the biquad keeps its state, only coefficients change) */
        float inv = 1.0f / (float)n;
        float o0 = out, o1 = out + (osm::pow10(cfg.out_db * 0.05f) - out) * k_ctl;
        if (cfg.comp) {
            float thr = cfg.thr_db, kn = cfg.knee_db, slope = 1.0f / cfg.ratio - 1.0f;
            for (int i = 0; i < n; i++) {
                float a = x[i] < 0 ? -x[i] : x[i];
                env += (a - env) * (a > env ? k_att : k_rel);
                /* soft knee, without branches: u = position in the knee (0..kn); above it, straight at `slope` */
                float over = osm::db(env + 1e-9f) - thr;
                float u = __builtin_fminf(__builtin_fmaxf(over + 0.5f * kn, 0.0f), kn);
                float gr = slope * (u * u * (0.5f / kn) + __builtin_fmaxf(over - 0.5f * kn, 0.0f));
                float v = lp_fix.tick(x[i] * osm::pow10((gr + cfg.makeup_db) * 0.05f));
                y[i] = v * (o0 + (o1 - o0) * (float)(i + 1) * inv);
            }
            out = o1;
            return;
        }
        float g0 = g, g1 = g + (osm::pow10(cfg.gain_db * 0.05f) - g) * k_ctl;
        for (int i = 0; i < n; i++) {
            float v = x[i];
            v = v - (1.0f - cfg.keep) * hp_lp.tick(v);   /* high-pass that keeps `keep` of the lows */
            v = lp_pre.tick(v * (g0 + (g1 - g0) * (float)(i + 1) * inv));
            w[i] = v;
        }
        g = g1;
        arm_fir_interpolate_f32(up, w, ubuf, (uint32_t)n);
        const float tp = cfg.knee_p, tn = cfg.knee_n, cn = cfg.ceil_n, b = cfg.bias, sb = shape(b, tp, tn, cn);
        for (int i = 0; i < OS * n; i++) ubuf[i] = shape(ubuf[i] + b, tp, tn, cn) - sb;
        arm_fir_decimate_f32(down, ubuf, w, (uint32_t)(OS * n));
        for (int i = 0; i < n; i++) {                     /* DC blocker (asymmetric clipping makes some) */
            float v = w[i], d = v - dc_x1 + dc_a * dc_y1;
            dc_x1 = v; dc_y1 = d; w[i] = d;
        }
        arm_biquad_cascade_df2T_f32(&bq, w, w, (uint32_t)n);
        for (int i = 0; i < n; i++) {
            float v = lp_fix.tick(w[i]);
            if (cfg.low_blend > 0) v += cfg.low_blend * low_lp.tick(x[i]);   /* clean lows, same volume */
            y[i] = v * (o0 + (o1 - o0) * (float)(i + 1) * inv);
        }
        out = o1;
    }
};

} // namespace odfx
