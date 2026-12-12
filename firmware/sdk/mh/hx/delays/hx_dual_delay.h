/* Your HX One favorite "1/8d+1/8 Dual" (Dual Delay, a Line 6 original): two independent delays, left and right. The left one
 * a dotted 1/8 (Feedback 0.72, Mix 0.43), the right a plain 1/8 (Feedback 0.65, Mix 0.40), Low Cut 88 Hz and High Cut 4.2 kHz
 * on the repeats. The times follow the tap tempo. Its Spread and Speed / Depth (modulation) are not reproduced: a module has at
 * most 8 knobs. Our own code. Stereo: the input is both sides together; each delay comes out on its side. */
#pragma once
#include "../../delays/dly_common.h"

struct DualDelay : os::Effect<DualDelay> {
    static constexpr os::Info info = os::Info{"Dual Delay", os::Kind::Delay}.id("mh.hx-dual-delay").author("Michael H.").ring_out().stereo();
    static constexpr const char *NT[7] = {"1/2", "Dotted 1/4", "1/4", "Dotted 1/8", "1/8", "1/8 Triplet", "1/16"};
    os::Knob lnote{"Left Time", NT, 7, 3};
    os::Knob rnote{"Right Time", NT, 7, 4};
    os::Knob lfb{"Left Feedback", 0.0f, 0.95f, 0.72f, os::Unit::Percent};
    os::Knob rfb{"Right Feedback", 0.0f, 0.95f, 0.65f, os::Unit::Percent};
    os::Knob lmix{"Left Mix", 0.0f, 1.0f, 0.43f, os::Unit::Percent};
    os::Knob rmix{"Right Mix", 0.0f, 1.0f, 0.40f, os::Unit::Percent};
    os::Knob lowcut{"Low Cut", 20.0f, 1000.0f, 88.0f, os::Unit::Hz, os::Taper::Log};
    os::Knob highcut{"High Cut", 1000.0f, 20000.0f, 4200.0f, os::Unit::Hz, os::Taper::Log};

    os::Ring ll, rl;
    os::LowPass1 hl, hr, ol, orr;
    float dl = -1.0f, dr = -1.0f, tl = 0.0f, tr = 0.0f, g = 0.0f, zl = 0.0f, zr = 0.0f, hc = 0.0f;

    static float ms_of(int i, float bpm)
    {
        static constexpr os::Note N[7] = {os::Note::Half, os::Note::DottedQuarter, os::Note::Quarter, os::Note::DottedEighth,
                                          os::Note::Eighth, os::Note::EighthTriplet, os::Note::Sixteenth};
        return os::note_ms(bpm, N[i < 0 ? 0 : i > 6 ? 6 : i]);
    }
    void init(os::Host &h) { ll.init(h, 1u << 17); rl.init(h, 1u << 17); g = 1.0f / (0.25f * fs()); }
    void block()
    {
        tl = os::clamp(ms_of((int)(lnote.value() + 0.5f), bpm()), 20.0f, 2400.0f) * 0.001f * fs();
        tr = os::clamp(ms_of((int)(rnote.value() + 0.5f), bpm()), 20.0f, 2400.0f) * 0.001f * fs();
        if (dl < 0.0f) { dl = tl; dr = tr; }
        float w = os::two_pi * (float)lowcut / fs(); hc = w / (1.0f + w);
        ol.set_fast((float)highcut, fs()); orr.set_fast((float)highcut, fs());
    }
    void tick(float in, float &l, float &r)
    {
        float fl = ramp(lfb), fr = ramp(rfb), ml = ramp(lmix), mr = ramp(rmix);
        dl += (tl - dl) * g; dr += (tr - dr) * g;
        float a = ol.tick(ll.read(dl) - hc * 0.0f), b = orr.tick(rl.read(dr));
        zl += hc * (a - zl); zr += hc * (b - zr);
        float wl = a - zl, wr = b - zr;
        ll.push(in + fl * wl);
        rl.push(in + fr * wr);
        l = wl * ml; r = wr * mr;
    }
    float sample(float x) { float l, r; tick(x, l, r); return 0.5f * (l + r); }
    void sample(float &l, float &r) { float o, p; tick(0.5f * (l + r), o, p); l = o; r = p; }
};
OS_EFFECT(DualDelay)
