/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Fx.h"

namespace hk
{
void Compressor::prepare(float sampleRate)
{
    sr = sampleRate;
    reset();
}

void Compressor::reset()
{
    env = 0.0f;
    grDb = 0.0f;
    resp = -1;
}

void Compressor::set(float threshold, float r, int response, float gain, float b)
{
    thr = -40.0f + 40.0f * threshold;                 /* -40 .. 0 dB */
    ratio = 1.0f + 19.0f * r * r;                     /* 1 .. 20 */
    if (response != resp) {
        static const float A[3] = {0.0008f, 0.005f, 0.02f}, R[3] = {0.06f, 0.15f, 0.45f};
        resp = response < 0 ? 0 : (response > 2 ? 2 : response);
        att = decayCoef(A[resp], sr);
        rel = decayCoef(R[resp], sr);
    }
    makeup = std::pow(10.0f, 40.0f * gain * gain / 20.0f);   /* 0 .. +40 dB (finer at the bottom) */
    blend = b;
}

void Compressor::tick(float &l, float &r)
{
    /* the level: the louder channel, in dB, its envelope attack/release */
    float lev = std::max(std::fabs(l), std::fabs(r));
    float db = 20.0f * std::log10(lev + 1e-9f);
    float c = db > env ? att : rel;
    env = db + (env - db) * c;
    /* the soft knee: 6 dB wide */
    const float knee = 6.0f;
    float over = env - thr, gr = 0.0f;
    if (over > knee * 0.5f)
        gr = over * (1.0f - 1.0f / ratio);
    else if (over > -knee * 0.5f) {
        float x = over + knee * 0.5f;
        gr = (1.0f - 1.0f / ratio) * x * x / (2.0f * knee);
    }
    grDb = gr;
    blendSm += (blend - blendSm) * 0.002f;
    makeSm += (makeup - makeSm) * 0.002f;
    if (blendSm < 1e-4f && blend == 0.0f)
        return;                                       /* (fully dry: untouched) */
    float g = std::pow(10.0f, -gr / 20.0f) * makeSm;
    l += (l * g - l) * blendSm;
    r += (r * g - r) * blendSm;
}

void Drive::prepare(float sampleRate)
{
    sr = sampleRate;
    reset();
}

void Drive::reset()
{
    shL.reset();
    shR.reset();
    toneL.setLp(11000.0f, sr);
    toneR.setLp(11000.0f, sr);
    preL.setLp(90.0f, sr);
    preR.setLp(90.0f, sr);
    toneL.reset();
    toneR.reset();
    preL.reset();
    preR.reset();
    blSm = 0.0f;
}

/* A soft clipper with a little bias (even harmonics), the lows partly kept out of its input (the kick stays round),
 * its harshest fizz taken off; its output level held about where the input was. */
void Drive::tick(float &l, float &r)
{
    blSm += (bl - blSm) * 0.002f;
    float g = expMap(amt, 1.0f, 40.0f);
    gSm += (g - gSm) * 0.002f;
    if (blSm < 1e-4f && bl == 0.0f)
        return;
    float comp = 1.0f / (0.55f + 0.45f * std::sqrt(gSm));
    auto one = [&](float x, AdaaTanh &sh, OnePole &tone, OnePole &pre) {
        float low = pre.lp(x);
        float d = sh.tick((x - 0.3f * low) * gSm + 0.1f) - 0.0997f;
        return tone.lp(d) * comp + 0.3f * low;
    };
    float dl = one(l, shL, toneL, preL), dr = one(r, shR, toneR, preR);
    l += (dl - l) * blSm;
    r += (dr - r) * blSm;
}
} // namespace hk
