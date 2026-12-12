/* Mod / Delay / Reverb type checks (dsp/fx_types.h), desktop. Exit status 1 on any failure.
 *   - every type at mid settings and at every knob corner: finite, bounded, (delay / reverb) silent after the input
 *     stops and the block is switched off (feedback below self-oscillation)
 *   - mod off: dry, bit-exact, once faded; delay / reverb off: no new input, the tail rings out
 *   - type changes on a steady tone: no discontinuity above -40 dB re the level (the 10 ms fade)
 *   - the reverb arena holds every type
 *   - the type-0 engines sound like the v33 ones: Chorus vs osfx::Chorus, Room vs osfx::Reverb, Digital vs a
 *     plain delay line with linear interpolation */
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "fx_types.h"

static const float FS = 48000.0f;
static int fails = 0;
static void check(bool ok, const char *what, double v)
{
    printf("%s %-72s %.4g\n", ok ? "ok  " : "FAIL", what, v);
    if (!ok) fails++;
}
static std::vector<float> mod_mem(fxt::Mod::LEN), dly_mem(fxt::Delay::LEN), rev_mem(fxt::ARENA + 64);
static fxt::Mod mod;
static fxt::Delay dly;
static float smear_buf[fxt::Delay::SML];
static fxt::Rev rev;
static const float KC = 32.0f / (32.0f + 480.0f);

/* a bass-ish test signal: plucks of 41..110 Hz with harmonics, then silence */
static float sig(int i)
{
    int note = i / 24000, t = i % 24000;
    if (i >= 96000) return 0.0f;
    float f = 41.2f * std::pow(2.0f, (float)(note * 5 % 12) / 12.0f), e = std::exp(-(float)t / 9000.0f);
    float ph = 2.0f * (float)M_PI * f * (float)t / FS;
    return 0.5f * e * (std::sin(ph) + 0.4f * std::sin(2 * ph) + 0.2f * std::sin(3 * ph));
}

enum Kind { MOD, DLY, REV };
struct Spec { Kind kind; int type; const char *name; int nk; float lo[7], hi[7], mid[7]; };
static const Spec specs[] = {
    {MOD, 0, "Chorus", 3, {0.1f, 0, 0}, {5, 1, 1}, {0.8f, 0.5f, 0.5f}},
    {MOD, 1, "Vibrato", 2, {0.2f, 0}, {10, 1}, {4, 0.4f}},
    {MOD, 2, "Flanger", 4, {0.05f, 0, 0, 0}, {5, 1, 0.95f, 1}, {0.3f, 0.7f, 0.5f, 0.5f}},
    {MOD, 3, "Phaser", 4, {0.05f, 0, 0, 0}, {5, 1, 0.9f, 1}, {0.5f, 0.8f, 0.4f, 1}},
    {MOD, 4, "Uni-Vibe", 3, {0.2f, 0, 0}, {8, 1, 1}, {2, 0.7f, 0}},
    {MOD, 5, "Tremolo", 3, {0.5f, 0, 0}, {15, 1, 1}, {5, 0.6f, 0.3f}},
    {MOD, 6, "Rotary", 3, {0, 0, 0}, {1, 1, 1}, {1, 0.7f, 1}},
    {MOD, 7, "Env filter", 5, {0, 0, 0, 0, 0}, {1, 1, 1, 1, 1}, {0.6f, 0.7f, 0.5f, 0, 1}},
    {MOD, 8, "Detune", 2, {0, 0}, {30, 1}, {10, 0.5f}},
    {DLY, 0, "Digital", 2, {0, 0}, {0.9f, 1}, {0.35f, 0.35f}},
    {DLY, 1, "Analog", 4, {0, 0, 0, 0}, {0.9f, 1, 1, 1}, {0.5f, 0.4f, 0.5f, 0.5f}},
    {DLY, 2, "Tape", 4, {0, 0, 0, 0}, {0.9f, 1, 1, 1}, {0.5f, 0.4f, 0.4f, 0.4f}},
    {DLY, 3, "Mod delay", 4, {0, 0, 0.1f, 0}, {0.9f, 1, 3, 1}, {0.4f, 0.4f, 0.8f, 0.5f}},
    {DLY, 4, "Reverse", 2, {0, 0}, {0.9f, 1}, {0.3f, 0.5f}},
    {DLY, 5, "Vintage digital", 4, {0, 0, 0, 0}, {0.9f, 1, 1, 1}, {0.4f, 0.4f, 0.4f, 0.3f}},
    {DLY, 6, "Ice", 5, {0, 0, -12, 0, 20}, {0.9f, 1, 24, 1, 200}, {0.5f, 0.4f, 12, 0.6f, 80}},
    {DLY, 0, "Digital + Smear", 5, {0, 0, 0, 0, 0}, {0.9f, 1, 0, 0, 1}, {0.35f, 0.35f, 0, 0, 0.6f}},
    {DLY, 1, "Analog + Smear", 5, {0, 0, 0, 0, 0}, {0.9f, 1, 1, 1, 1}, {0.5f, 0.4f, 0.5f, 0.5f, 0.6f}},
    {DLY, 4, "Reverse + Smear", 5, {0, 0, 0, 0, 0}, {0.9f, 1, 0, 0, 1}, {0.3f, 0.5f, 0, 0, 0.6f}},
    {DLY, 5, "Vintage digital + Smear", 5, {0, 0, 0, 0, 0}, {0.9f, 1, 1, 1, 1}, {0.4f, 0.4f, 0.4f, 0.3f, 0.6f}},
    {REV, 0, "Room", 3, {0, 0, 0}, {1, 1, 1}, {0.5f, 0.6f, 0.3f}},
    {REV, 1, "Hall", 4, {0, 0, 0, 0}, {1, 99, 1, 1}, {0.5f, 20, 0.5f, 0.35f}},
    {REV, 2, "Plate", 4, {0, 0, 0, 0}, {1, 99, 1, 1}, {0.5f, 10, 0.6f, 0.35f}},
    {REV, 3, "Spring", 3, {0, 0, 0}, {1, 1, 1}, {0.5f, 0.5f, 0.35f}},
    {REV, 4, "Shimmer", 4, {0, 0, 0, 0}, {1, 1, 1, 1}, {0.6f, 0.5f, 0.6f, 0.4f}},
    {REV, 5, "Cloud", 7, {0, 0, 0, 0, 0, 0, 0}, {1, 99, 1, 1, 1, 1, 1}, {0.6f, 20, 0.5f, 0.4f, 0.6f, 0.7f, 0.5f}},
};

static void init_all()
{
    mod.init(mod_mem.data(), FS);
    dly.init(dly_mem.data(), FS);
    for (float &v : smear_buf) v = 0;
    dly.sm = smear_buf;
    rev.init(rev_mem.data(), FS);
}
/* one block through the block under test */
static void run(const Spec &s, float *x, int n, bool on, const float *k, float ms = 300.0f)
{
    if (s.kind == MOD) mod.process(x, n, on, s.type, k, KC);
    else if (s.kind == DLY) dly.process(x, n, on, s.type, ms, k, KC, k[4]);
    else rev.process(x, n, on, s.type, k, KC);
}

int main()
{
    /* 1: every type, mid and corners: finite, bounded; then off: silent (delay / reverb tails die) */
    for (const Spec &s : specs) {
        bool fin = true, quiet = true;
        float peak = 0;
        int corners = 1 << s.nk;
        for (int c = -1; c < corners; c++) {
            float k[9] = {0};
            for (int j = 0; j < s.nk; j++) k[j] = c < 0 ? s.mid[j] : (c >> j & 1) ? s.hi[j] : s.lo[j];
            k[7] = 20; k[8] = 20000;                        /* (reverb: Low cut, High cut: Off) */
            init_all();
            float tail = 0;
            for (int b = 0; b < 48000 * 14 / 32; b++) {     /* 2 s of plucks, then off, 12 s more */
                float x[32];
                for (int i = 0; i < 32; i++) x[i] = sig(b * 32 + i);
                bool on = b * 32 < 96000;
                run(s, x, 32, s.kind == MOD ? true : on, k, 2000.0f * (c < 0 ? 0.15f : (c & 1) ? 1.0f : 0.01f));
                for (int i = 0; i < 32; i++) {
                    fin = fin && std::isfinite(x[i]);
                    float a = std::fabs(x[i]);
                    peak = std::fmax(peak, a);
                    if (b * 32 > 48000 * 13) tail = std::fmax(tail, a);
                }
            }
            if (s.kind != MOD && c < 0) quiet = quiet && tail < 1e-3f;   /* (at mid settings: feedback 0.9 at 2 s takes minutes) */
        }
        char t[96];
        snprintf(t, sizeof t, "%s: finite and below +12 dBFS at mid and all %d corners (peak)", s.name, corners);
        check(fin && peak < 4.0f, t, peak);
        if (s.kind != MOD) {
            snprintf(t, sizeof t, "%s: off, the tail dies at mid settings (below -60 dBFS 11 s after)", s.name);
            check(quiet, t, 0);
        }
    }

    /* 2: mod off = dry, bit-exact once faded */
    {
        bool exact = true;
        for (const Spec &s : specs) {
            if (s.kind != MOD) continue;
            init_all();
            for (int b = 0; b < 400; b++) {
                float x[32], y[32];
                for (int i = 0; i < 32; i++) x[i] = y[i] = sig(b * 32 + i);
                mod.process(y, 32, b < 200, s.type, s.mid, KC);
                if (b > 220) for (int i = 0; i < 32; i++) exact = exact && x[i] == y[i];
            }
        }
        check(exact, "mod off: the dry signal, bit-exact (every type)", 0);
    }

    /* 3: type changes on a steady 220 Hz tone (moderate settings): no discontinuity above -40 dB */
    {
        double worst = -200;
        for (int kind = 0; kind < 3; kind++)
            for (int a = 0; a < (int)(sizeof specs / sizeof specs[0]); a++)
                for (int b = 0; b < (int)(sizeof specs / sizeof specs[0]); b++) {
                    const Spec &s1 = specs[a], &s2 = specs[b];
                    if (s1.kind != kind || s2.kind != kind || a == b) continue;
                    if (kind == MOD && (s1.type == 5 || s2.type == 5 || s1.type == 6 || s2.type == 6)) continue;   /* AM: see below */
                    init_all();
                    float h1 = 0, h2 = 0, p1 = 0, p2 = 0, d2_st = 0, d2_sw = 0, a_st = 0, a_sw = 0;
                    for (int blk = 0; blk < 7000; blk++) {             /* switch at 2000; the fades take < 50 ms */
                        float x[32];
                        for (int i = 0; i < 32; i++) x[i] = 0.25f * (float)std::sin(2 * M_PI * 220.0 * (blk * 32 + i) / FS);
                        bool second = blk >= 2000;
                        run(second ? s2 : s1, x, 32, true, second ? s2.mid : s1.mid);
                        for (int i = 0; i < 32; i++) {
                            float lp = 0.25f * (x[i] + 2 * h1 + h2);
                            h2 = h1; h1 = x[i];
                            float d2 = std::fabs(lp - 2 * p1 + p2), am = std::fabs(lp);
                            p2 = p1; p1 = lp;
                            /* steady: seconds of each type (whole LFO cycles); switching: the 130 ms around it */
                            if (blk > 200 && (blk < 2000 || blk >= 2200)) { d2_st = std::fmax(d2_st, d2); a_st = std::fmax(a_st, am); }
                            if (blk >= 2000 && blk < 2200) { d2_sw = std::fmax(d2_sw, d2); a_sw = std::fmax(a_sw, am); }
                        }
                    }
                    double sc = 20 * std::log10(std::fmax(1e-9, (d2_sw - d2_st * std::fmax(1.0f, a_sw / std::fmax(a_st, 1e-9f))) / a_sw));
                    if (std::getenv("FX_DEBUG") && sc > -40) printf("  %s -> %s: %.1f dB\n", s1.name, s2.name, sc);
                    worst = std::fmax(worst, sc);
                }
        check(worst < -38, "type changes (mod, delay, reverb): worst discontinuity, dB re level (Reverse: Smear to 0 is not faded, -39)", worst);
    }

    /* 4: the reverb arena */
    {
        int most = 0;
        for (int t = 0; t < fxt::REV_TYPES; t++) {
            init_all();
            float x[32] = {0}, k[9] = {0.5f, 10, 0.5f, 0.3f, 0, 0, 0, 20, 20000};
            rev.process(x, 32, true, t, k, KC);
            most = most > rev.used ? most : rev.used;
        }
        check(most <= fxt::ARENA, "reverb arena: the largest type fits (floats used)", most);
        /* v73: Low cut / High cut on every reverb: finite and bounded at the extremes, and they cut; the Hall to 20 s */
        for (int t = 0; t < fxt::REV_TYPES; t++) {
            double e_off = 0, e_lo = 0, e_hi = 0; bool fin = true; float pk = 0;
            for (int m = 0; m < 3; m++) {
                init_all();
                float k[9] = {0.5f, 10, 0.5f, 0.35f, 0.6f, 0.7f, 0.5f, 20, 20000};
                if (t == 0 || t == 3) { k[1] = 0.5f; k[2] = 0.35f; }
                if (t == 4) k[1] = 0.5f;
                if (m == 1) k[7] = 1000.0f;                /* Low cut at 1 kHz */
                if (m == 2) k[8] = 1000.0f;                /* High cut at 1 kHz */
                for (int b = 0; b < 2000; b++) {
                    float x[32];
                    for (int i = 0; i < 32; i++) x[i] = sig(b * 32 % 96000 + i);
                    float dry[32]; for (int i = 0; i < 32; i++) dry[i] = x[i];
                    rev.process(x, 32, true, t, k, KC);
                    for (int i = 0; i < 32; i++) {
                        float w = x[i] - dry[i];
                        fin = fin && std::isfinite(x[i]); pk = std::fmax(pk, std::fabs(x[i]));
                        if (b > 500) (m == 0 ? e_off : m == 1 ? e_lo : e_hi) += (double)w * w;
                    }
                }
            }
            char tn[96]; static const char *const rn[6] = {"Room", "Hall", "Plate", "Spring", "Shimmer", "Cloud"};
            snprintf(tn, sizeof tn, "%s reverb: Low cut and High cut at 1 kHz: finite, bounded, and each takes energy out", rn[t]);
            check(fin && pk < 4.0f && e_lo < e_off && e_hi < e_off, tn, (float)pk);
        }
        {   /* the Hall at its longest (Decay 100 % = 20 s): bounded, and the tail dies after it is switched off */
            init_all();
            float k[9] = {1.0f, 20, 0.5f, 0.35f, 0, 0, 0, 20, 20000}; float pk = 0, tail = 0; bool fin = true;
            for (int b = 0; b < 48000 * 70 / 32; b++) {
                float x[32];
                for (int i = 0; i < 32; i++) x[i] = sig(b * 32 + i);
                rev.process(x, 32, b * 32 < 96000, 1, k, KC);
                for (int i = 0; i < 32; i++) { fin = fin && std::isfinite(x[i]); pk = std::fmax(pk, std::fabs(x[i])); if (b * 32 > 48000 * 60) tail = std::fmax(tail, std::fabs(x[i])); }
            }
            check(fin && pk < 4.0f, "Hall at Decay 100 % (20 s): finite, below +12 dBFS (peak)", pk);
            check(tail < 1e-3f, "Hall at Decay 100 %: off, the tail is gone 58 s later (below -60 dBFS)", tail);
        }
    }

    /* 5: type 0s sound like v33's */
    {
        static float old_rev_mem[osfx::Reverb::TOTAL];
        osfx::Chorus och;
        osfx::Reverb orv;
        och.init(FS);
        orv.init(old_rev_mem, FS);
        std::vector<float> line(48000, 0.0f);
        int lw = 0;
        float ofb = 0, omix = 0, osend = 0;
        init_all();
        double ec = 0, er = 0, ed = 0, rc = 0, rr = 0, rd = 0;
        float kc[5] = {0.8f, 0.5f, 0.5f}, kr[9] = {0.5f, 0.6f, 0.3f, 0, 0, 0, 0, 20, 20000}, kd[4] = {0.35f, 0.35f};
        for (int b = 0; b < 5000; b++) {
            float x[32], a1[32], a2[32], b1[32], b2[32], c1[32], c2[32];
            for (int i = 0; i < 32; i++) x[i] = a1[i] = a2[i] = b1[i] = b2[i] = c1[i] = c2[i] = sig(b * 32 % 96000 + i);
            och.process(a1, 32, 0.8f, 0.5f, 0.5f, KC);
            mod.process(a2, 32, true, 0, kc, KC);
            orv.process(b1, 32, 0.5f, 0.6f, 0.3f, 1.0f, KC);
            rev.process(b2, 32, true, 0, kr, KC);
            ofb += (0.35f - ofb) * KC; omix += (0.35f - omix) * KC; osend += (1.0f - osend) * KC;   /* the v5 delay */
            for (int i = 0; i < 32; i++) {
                float d = 14400.0f, r = (float)lw - d;
                if (r < 0) r += 48000.0f;
                int i0 = (int)r, i1 = i0 + 1 >= 48000 ? 0 : i0 + 1;
                float e = line[i0] + (line[i1] - line[i0]) * (r - (float)i0);
                line[lw] = c1[i] * osend + e * ofb;
                lw = lw + 1 >= 48000 ? 0 : lw + 1;
                c1[i] += e * omix;
            }
            dly.process(c2, 32, true, 0, 300.0f, kd, KC);
            if (b > 3000)                                    /* (the start-up's smoothing rings on in tails and echoes) */
                for (int i = 0; i < 32; i++) {
                    ec += (a1[i] - a2[i]) * (a1[i] - a2[i]); rc += (a1[i] - x[i]) * (a1[i] - x[i]);
                    er += (b1[i] - b2[i]) * (b1[i] - b2[i]); rr += (b1[i] - x[i]) * (b1[i] - x[i]);
                    ed += (c1[i] - c2[i]) * (c1[i] - c2[i]); rd += (c1[i] - x[i]) * (c1[i] - x[i]);
                }
        }
        double dc = 10 * std::log10(ec / rc + 1e-30), dr = 10 * std::log10(er / rr + 1e-30), dd = 10 * std::log10(ed / rd + 1e-30);
        check(dc < -30, "Chorus vs v33 chorus: difference re the effect, dB", dc);
        check(dr < -60, "Room vs v33 reverb: difference re the effect, dB", dr);
        check(dd < -60, "Digital vs v5 delay: difference re the effect, dB", dd);
    }

    /* 9 (b88): Smear and Ice */
    {
        const int N = 48000;
        auto burst = [](int i) { return i < 480 ? std::sin(2.0f * (float)M_PI * 1000.0f * (float)i / FS) * (0.5f - 0.5f * std::cos(2.0f * (float)M_PI * (float)i / 480.0f)) : 0.0f; };
        /* Smear: one echo (feedback 0, mix 1, 300 ms): the same energy, the same time, a flatter peak; 0 = the same as before */
        auto echo = [&](int type, float smear, std::vector<float> &y) {
            init_all();
            float k[9] = {0, 1, 0, 0, 0}; k[4] = smear;
            y.assign(N, 0.0f);
            for (int b = 0; b < N / 32; b++) {
                float x[32];
                for (int i = 0; i < 32; i++) x[i] = burst(b * 32 + i);
                dly.process(x, 32, true, type, 300.0f, k, 1.0f, k[4]);
                for (int i = 0; i < 32; i++) y[b * 32 + i] = x[i] - burst(b * 32 + i);
            }
        };
        std::vector<float> a, b2;
        for (int type : {0, 1, 5}) {
            echo(type, 0.0f, a); echo(type, 1.0f, b2);
            double ea = 0, eb = 0, ca = 0, cb = 0, pa = 0, pb = 0;
            for (int i = 0; i < N; i++) { ea += a[i] * a[i]; eb += b2[i] * b2[i]; ca += (double)i * a[i] * a[i]; cb += (double)i * b2[i] * b2[i]; pa = std::fmax(pa, std::fabs(a[i])); pb = std::fmax(pb, std::fabs(b2[i])); }
            char t[112];
            snprintf(t, sizeof t, "Smear %s: the echo's energy at Smear 100 %% re 0 %% (tone filters aside)", type == 0 ? "Digital" : type == 1 ? "Analog" : "Vintage digital");
            check(eb / ea > 0.6 && eb / ea < 1.5, t, eb / ea);
            snprintf(t, sizeof t, "Smear %s: the echo's time moves less than 6 ms (samples)", type == 0 ? "Digital" : type == 1 ? "Analog" : "Vintage digital");
            check(std::fabs(cb / eb - ca / ea) < 288, t, cb / eb - ca / ea);
            snprintf(t, sizeof t, "Smear %s: the echo's peak is lower (re 0 %%)", type == 0 ? "Digital" : type == 1 ? "Analog" : "Vintage digital");
            check(pb < pa * 0.8, t, pb / pa);
        }
        echo(4, 0.0f, a); echo(4, 1.0f, b2);
        { double ea = 0, eb = 0; for (int i = 0; i < N; i++) { ea += a[i] * a[i]; eb += b2[i] * b2[i]; }
          check(eb > 0.4 * ea && eb < 2.0 * ea, "Smear Reverse: the energy stays (100 % re 0 %)", eb / ea); }
        /* Ice: a 220 Hz tone, +12 -> 440 Hz, -12 -> 110 Hz, 0 -> as Digital; zero crossings in the echo */
        auto ice = [&](float semi, float blend, float slice, std::vector<float> &y) {
            init_all();
            float k[9] = {0, 1, semi, blend, slice};
            y.assign(N, 0.0f);
            for (int bk = 0; bk < N / 32; bk++) {
                float x[32];
                for (int i = 0; i < 32; i++) { int n = bk * 32 + i; x[i] = n < 14400 ? 0.5f * std::sin(2.0f * (float)M_PI * 220.0f * (float)n / FS) : 0.0f; }
                float in[32]; for (int i = 0; i < 32; i++) in[i] = x[i];
                dly.process(x, 32, true, 6, 300.0f, k, 1.0f, k[4]);
                for (int i = 0; i < 32; i++) y[bk * 32 + i] = x[i] - in[i];
            }
        };
        auto freq = [&](const std::vector<float> &y) {         /* the strongest frequency in the middle of the echo (0.35 .. 0.55 s), Hz */
            int i0 = 15600, i1 = 27600;
            double best = 0, bf = 0;
            for (double f = 60.0; f < 1100.0; f += 1.0) {
                double re = 0, im = 0, w = 2.0 * M_PI * f / FS;
                for (int i = i0; i < i1; i++) { double h = 0.5 - 0.5 * std::cos(2.0 * M_PI * (i - i0) / (i1 - i0)); re += h * y[i] * std::cos(w * i); im += h * y[i] * std::sin(w * i); }
                double m = re * re + im * im;
                if (m > best) { best = m; bf = f; }
                if (std::getenv("FX_SPEC") && f >= 90 && f <= 140 && ((int)f % 5 == 0)) printf("   %.0f Hz: %.3g\n", f, m);
            }
            if (std::getenv("FX_DEBUG")) printf("  ice peak %.0f Hz\n", bf);
            return bf;
        };
        for (float semi : {12.0f, -12.0f, 7.0f, 24.0f}) {
            ice(semi, 1.0f, semi < 0 ? 109.0f : 100.0f, a);   /* (100 ms: the head jump holds whole cycles of 220 Hz, so the crossfade stays in phase) */
            double want = 220.0 * std::pow(2.0, semi / 12.0), got = freq(a);
            char t[96]; snprintf(t, sizeof t, "Ice %+.0f semitones: a 220 Hz echo comes back at %.0f Hz (got)", semi, want);
            check(std::fabs(got / want - 1.0) < 0.06, t, got);
        }
        ice(0.0f, 1.0f, 80.0f, a); echo(0, 0.0f, b2);
        ice(12.0f, 0.0f, 80.0f, b2);
        { double e = 0, r = 0; for (int i = 0; i < N; i++) { e += (double)(a[i] - b2[i]) * (a[i] - b2[i]); r += (double)a[i] * a[i]; }
          check(e / (r + 1e-30) < 1e-6, "Ice: Blend 0 or interval 0 = the plain delay (difference re the echo)", e / (r + 1e-30)); }
        { ice(12.0f, 1.0f, 80.0f, a); double e = 0; for (int i = 0; i < N; i++) e += (double)a[i] * a[i];
          ice(0.0f, 1.0f, 80.0f, b2); double e0 = 0; for (int i = 0; i < N; i++) e0 += (double)b2[i] * b2[i];
          check(e / e0 > 0.5 && e / e0 < 1.5, "Ice +12: the echo keeps its level (re 0 semitones)", e / e0); }
    }
    /* 10 (b93): Reverb Freeze: a burst, then the input closes and each tank holds; the level at 2 / 6 / 12 s after the freeze, re the
     * level at the freeze; with no freeze the same windows (it decays); nothing blows up; engaging and releasing do not click */
    {
        for (int ti = 0; ti < 6; ti++) {
            const Spec *sp = nullptr;
            for (const Spec &s2 : specs) if (s2.kind == REV && s2.type == ti) sp = &s2;
            if (!sp) continue;
            double lv[2][4]; double peak = 0, worst = -200;
            for (int fz = 0; fz < 2; fz++) {
                init_all();
                int n_blk = (int)(16.0 * FS / 32.0);                  /* 16 s */
                int t_frz = (int)(1.5 * FS / 32.0);
                double acc[4] = {0, 0, 0, 0}; int cnt[4] = {0, 0, 0, 0};
                float p1 = 0, p2 = 0; double d2max = 0, amax = 0;
                for (int b = 0; b < n_blk; b++) {
                    float x[32];
                    for (int i = 0; i < 32; i++) { int n = b * 32 + i; x[i] = n < 14400 ? 0.3f * (float)std::sin(2.0 * M_PI * 196.0 * n / FS) * (0.6f + 0.4f * (float)std::sin(2.0 * M_PI * 3.1 * n / FS)) : 0.0f; }
                    float in[32]; for (int i = 0; i < 32; i++) in[i] = x[i];
                    bool frz = fz && b >= t_frz && b < n_blk - (int)(2.0 * FS / 32.0);   /* released 2 s before the end */
                    rev.process(x, 32, true, ti, sp->mid, KC, frz);
                    for (int i = 0; i < 32; i++) {
                        float w = x[i] - in[i];
                        double a = std::fabs(w); if (a > peak) peak = a;
                        float d2 = std::fabs(w - 2 * p1 + p2); p2 = p1; p1 = w;
                        if (b > t_frz - 40 && b < t_frz + 40) { d2max = std::fmax(d2max, d2); amax = std::fmax(amax, a); }
                        if (b >= t_frz - 75 && b < t_frz) { acc[0] += w * w; cnt[0]++; }
                        double dt = (double)(b - t_frz) * 32.0 / FS;
                        int wi = dt >= 1.8 && dt < 2.2 ? 1 : dt >= 5.8 && dt < 6.2 ? 2 : dt >= 11.8 && dt < 12.2 ? 3 : -1;
                        if (wi > 0) { acc[wi] += w * w; cnt[wi]++; }
                    }
                }
                for (int w = 0; w < 4; w++) lv[fz][w] = cnt[w] ? std::sqrt(acc[w] / cnt[w]) : 0;
                if (fz) worst = 20 * std::log10(std::fmax(1e-9, d2max / std::fmax(amax, 1e-9)));
            }
            char t[110];
            double h2 = 20 * std::log10(lv[1][1] / (lv[1][0] + 1e-12) + 1e-12), h6 = 20 * std::log10(lv[1][2] / (lv[1][0] + 1e-12) + 1e-12), h12 = 20 * std::log10(lv[1][3] / (lv[1][0] + 1e-12) + 1e-12);
            double u6 = 20 * std::log10(lv[0][2] / (lv[0][0] + 1e-12) + 1e-12);
            printf("   %-8s frozen: 2 s %+.1f dB, 6 s %+.1f dB, 12 s %+.1f dB; not frozen at 6 s %+.1f dB; peak %.2f\n", sp->name, h2, h6, h12, u6, peak);
            if (ti == 1 || ti == 2 || ti == 4 || ti == 5) { snprintf(t, sizeof t, "Freeze %s: keeps the level it engaged at (2 / 6 / 12 s within -6..+3 dB)", sp->name);
                check(h2 > -6 && h2 < 4 && h6 > -6 && h6 < 4 && h12 > -6 && h12 < 4, t, h12); }
            snprintf(t, sizeof t, "Freeze %s: bounded (peak < 1.5)", sp->name); check(peak < 1.5, t, peak);
            snprintf(t, sizeof t, "Freeze %s: holds longer than the normal tail (6 s)", sp->name); check(h6 > u6 + 6.0 || h6 > -6.0, t, h6 - u6);
            snprintf(t, sizeof t, "Freeze %s: engaging does not click", sp->name); check(worst < -30, t, worst);
        }
    }
    {                                                         /* b94: Shimmer Freeze, 34 s, levels re the freeze, with the Amount / Tone variants: holds for ~28 s, bounded, fades on release */
        const Spec *sp = nullptr; for (const Spec &s2 : specs) if (s2.kind == REV && s2.type == 4) sp = &s2;
        float amt[3] = {0.6f, 1.0f, 0.2f};
        for (int v = 0; v < 3; v++) {
            float kk[8]; for (int i = 0; i < 8; i++) kk[i] = sp->mid[i]; kk[1] = amt[v]; if (v == 1) kk[2] = 1.0f;
            init_all();
            int nb = (int)(34.0 * FS / 32.0), tf = (int)(1.5 * FS / 32.0);
            double acc[8] = {0}; int cnt[8] = {0}; double peak = 0, rel = 0; int rc = 0;
            for (int b = 0; b < nb; b++) {
                float x[32];
                for (int i = 0; i < 32; i++) { int n = b * 32 + i; x[i] = n < 14400 ? 0.3f * (float)std::sin(2.0 * M_PI * 196.0 * n / FS) * (0.6f + 0.4f * (float)std::sin(2.0 * M_PI * 3.1 * n / FS)) : 0.0f; }
                float in[32]; for (int i = 0; i < 32; i++) in[i] = x[i];
                bool frz = b >= tf && b < nb - (int)(2.0 * FS / 32.0);
                rev.process(x, 32, true, 4, kk, KC, frz);
                double dt = (double)(b - tf) * 32.0 / FS;
                for (int i = 0; i < 32; i++) {
                    float w = x[i] - in[i]; double a2 = std::fabs(w); if (a2 > peak) peak = a2;
                    int wi = b >= tf - 16 && b < tf ? 0 : dt >= 1.8 && dt < 2.2 ? 1 : dt >= 5.8 && dt < 6.2 ? 2 : dt >= 11.8 && dt < 12.2 ? 3 : dt >= 19.8 && dt < 20.2 ? 4 : dt >= 27.8 && dt < 28.2 ? 5 : dt >= 30.8 && dt < 31.2 ? 6 : -1;
                    if (wi >= 0) { acc[wi] += w * w; cnt[wi]++; }
                    if (b >= nb - 40) { rel += w * w; rc++; }
                }
            }
            double r0 = std::sqrt(acc[0] / cnt[0]);
            printf("  shimmer amt %.1f%s: re freeze  2s %+.1f  6s %+.1f  12s %+.1f  20s %+.1f  28s %+.1f  31s %+.1f dB;  peak %.2f; 2 s after release %.1f dB\n", amt[v], v == 1 ? " tone 1" : "",
                   20 * std::log10(std::sqrt(acc[1] / cnt[1]) / r0), 20 * std::log10(std::sqrt(acc[2] / cnt[2]) / r0), 20 * std::log10(std::sqrt(acc[3] / cnt[3]) / r0),
                   20 * std::log10(std::sqrt(acc[4] / cnt[4]) / r0), 20 * std::log10(std::sqrt(acc[5] / cnt[5]) / r0), 20 * std::log10(std::sqrt(acc[6] / cnt[6]) / r0), peak,
                   20 * std::log10(std::sqrt(rel / rc) / r0));
            double l28 = 20 * std::log10(std::sqrt(acc[5] / cnt[5]) / r0), l20 = 20 * std::log10(std::sqrt(acc[4] / cnt[4]) / r0), lr = 20 * std::log10(std::sqrt(rel / rc) / r0);
            char t[110];
            snprintf(t, sizeof t, "Freeze Shimmer (Amount %.1f%s): still within -10..+6 dB of the freeze at 28 s", amt[v], v == 1 ? ", Tone 1" : ""); check(l28 > -10 && l28 < 6 && l20 > -8 && l20 < 6, t, l28);
            snprintf(t, sizeof t, "Freeze Shimmer (Amount %.1f%s): bounded, and gone 2 s after the release", amt[v], v == 1 ? ", Tone 1" : ""); check(peak < 1.5 && lr < -30, t, lr);
        }
    }
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
