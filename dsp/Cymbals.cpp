/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Cymbals.h"
#include "Dsp.h"
#include <cmath>
#include <mutex>

namespace hk
{
using namespace df;
namespace
{
struct Bank {
    CymbalSample crash[10], ride[10];
};

/* a set's character: its partials' base, its brightness, how much wash, how long */
struct SetDef {
    float base, bright, wash, crashLen, rideLen, bell;
};
const SetDef SETS[10] = {
    {410.0f, 0.55f, 0.45f, 2.4f, 3.2f, 0.55f},   /* 1: a medium 16" / 20", the default */
    {520.0f, 0.75f, 0.55f, 1.6f, 2.6f, 0.35f},   /* 2: thin and fast */
    {330.0f, 0.40f, 0.35f, 3.0f, 3.8f, 0.75f},   /* 3: dark, large, a big bell */
    {610.0f, 0.85f, 0.70f, 1.2f, 2.2f, 0.25f},   /* 4: splashy, bright */
    {280.0f, 0.30f, 0.60f, 3.4f, 4.2f, 0.45f},   /* 5: trashy China-like */
    {455.0f, 0.62f, 0.30f, 2.0f, 3.0f, 0.90f},   /* 6: ping ride, bell forward */
    {380.0f, 0.50f, 0.80f, 2.8f, 3.6f, 0.30f},   /* 7: washy */
    {700.0f, 0.95f, 0.50f, 0.9f, 1.8f, 0.40f},   /* 8: tiny, tinny (an 8-bit flavour) */
    {300.0f, 0.45f, 0.40f, 3.6f, 4.5f, 0.60f},   /* 9: jazz, dry and long */
    {490.0f, 0.70f, 0.65f, 2.2f, 2.9f, 0.50f},   /* 10: hammered, uneven */
};

/* inharmonic ratios of a struck plate */
const float RATIOS[12] = {1.0f, 1.483f, 1.932f, 2.546f, 2.630f, 3.137f, 3.811f, 4.352f, 5.017f, 5.429f, 6.213f, 7.104f};

void make(CymbalSample &out, const SetDef &d, bool ride, uint32_t seed)
{
    const float sr = CYM_RATE;
    const float len = ride ? d.rideLen : d.crashLen;
    const int n = (int)(len * sr);
    out.data.assign((size_t)n, 0.0f);
    Rng rng(seed);
    /* the metal: square-ish partials ring-modulated in pairs (as cymbal circuits do it), each its own decay */
    float hz[12], ph[12], dec[12], amp[12];
    for (int i = 0; i < 12; ++i) {
        hz[i] = d.base * RATIOS[i] * (1.0f + 0.02f * rng.bi()) * (ride ? 1.35f : 1.0f);
        ph[i] = rng.uni();
        dec[i] = decayCoef(len * (0.25f + 0.5f * rng.uni()) * (i < 4 && ride ? 1.6f : 1.0f), sr);
        amp[i] = 0.6f + 0.4f * rng.uni();
    }
    Svf hp1, hp2, bp, bell;
    hp1.set(ride ? 2200.0f : 1800.0f, 0.7f, sr);
    hp2.set(ride ? 2200.0f : 1800.0f, 0.7f, sr);
    bp.set(3500.0f + 6000.0f * d.bright, 0.6f, sr);
    bell.set(d.base * 5.1f, 6.0f, sr);
    float washEnv = 1.0f, washC = decayCoef(len * (ride ? 0.35f : 0.5f), sr);
    float attackEnv = 1.0f, attackC = decayCoef(ride ? 0.05f : 0.12f, sr);
    float bellEnv = 1.0f, bellC = decayCoef(len * 0.45f, sr);
    float bellPh[3] = {0, 0, 0};
    const float bellHz[3] = {d.base * 2.0f * 1.35f, d.base * 2.0f * 2.74f * 1.35f, d.base * 2.0f * 4.1f * 1.35f};
    float wobble = 0.0f;
    float peak = 1e-6f;
    std::vector<float> &x = out.data;
    for (int s = 0; s < n; ++s) {
        float metal = 0.0f;
        for (int i = 0; i < 12; i += 2) {
            float a = ph[i] < 0.5f ? 1.0f : -1.0f, b = ph[i + 1] < 0.5f ? 1.0f : -1.0f;
            metal += a * b * amp[i] * amp[i + 1];
            amp[i] *= dec[i];
            amp[i + 1] *= dec[i + 1];
        }
        for (int i = 0; i < 12; ++i) {
            ph[i] += hz[i] * (1.0f + 0.003f * std::sin(wobble * (1.0f + 0.3f * (float)i))) / sr;
            ph[i] -= std::floor(ph[i]);
        }
        wobble += TAU * 3.0f / sr;
        float noise = rng.bi() * d.wash * washEnv;
        float v = metal * 0.22f + noise;
        bp.tick(v);
        hp1.tick(bp.bp * (0.6f + 0.6f * d.bright) + v * 0.4f);
        hp2.tick(hp1.hp);
        float y = hp2.hp * (0.5f + 1.2f * attackEnv);
        if (ride) {
            /* the ride's bell and its ping: a few clear partials over the metal */
            float bl = 0.0f;
            for (int k = 0; k < 3; ++k) {
                bellPh[k] += bellHz[k] / sr;
                bellPh[k] -= std::floor(bellPh[k]);
                bl += std::sin(TAU * bellPh[k]) / (float)(k + 1);
            }
            bell.tick(metal);
            y = y * 0.7f + (bl * 0.35f + bell.bp * 0.4f) * d.bell * bellEnv;
        }
        /* the attack: a few ms of fade in (a stick on metal is quick, not a click) */
        float att = std::min(1.0f, (float)s / (sr * 0.0008f));
        x[(size_t)s] = y * att;
        peak = std::max(peak, std::fabs(y));
        washEnv *= washC;
        attackEnv *= attackC;
        bellEnv *= bellC;
    }
    /* normalised, a soft tail at the end, then 16 bit as a sample would be */
    const float g = 0.9f / peak;
    const int fade = (int)(0.15f * sr);
    for (int s = 0; s < n; ++s) {
        float v = x[(size_t)s] * g;
        if (s > n - fade)
            v *= (float)(n - s) / (float)fade;
        x[(size_t)s] = std::round(v * 32767.0f) / 32767.0f;
    }
    out.loopStart = (int)(0.12f * (float)n);
    out.loopEnd = (int)(0.42f * (float)n);
}

Bank &bank()
{
    static Bank b;
    static std::once_flag once;
    std::call_once(once, [] {
        for (int i = 0; i < 10; ++i) {
            make(b.crash[i], SETS[i], false, 0xC0A5u + (uint32_t)i * 977u);
            make(b.ride[i], SETS[i], true, 0x51DEu + (uint32_t)i * 1213u);
        }
    });
    return b;
}
} // namespace

const CymbalSample &crashSample(int set) { return bank().crash[set < 0 ? 0 : (set > 9 ? 9 : set)]; }
const CymbalSample &rideSample(int set) { return bank().ride[set < 0 ? 0 : (set > 9 ? 9 : set)]; }
void prepareCymbals() { (void)bank(); }
} // namespace hk
