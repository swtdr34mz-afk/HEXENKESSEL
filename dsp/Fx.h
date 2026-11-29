/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The master section, as on the HexDrums: the stereo compressor (soft knee; THRESHOLD, RATIO, RESPONSE fast /
 * medium / slow, GAIN - make-up up to +40 dB - and BLEND, from dry to fully compressed: parallel compression), then
 * the master drive (its amount and its own BLEND; fully left: dry). Both linked in stereo. */
#pragma once
#include "Dsp.h"

namespace hk
{
using namespace df;

class Compressor
{
public:
    void prepare(float sampleRate);
    void reset();
    /* the knobs, 0..1 (response 0..2) */
    void set(float threshold, float ratio, int response, float gain, float blend);
    void tick(float &l, float &r);
    float reductionDb() const { return grDb; }   /* for the LED: how much it takes off now */

private:
    float sr = 48000.0f, env = 0.0f, grDb = 0.0f;
    float thr = -20.0f, ratio = 4.0f, att = 0.0f, rel = 0.0f, makeup = 1.0f, blend = 0.0f, blendSm = 0.0f, makeSm = 1.0f;
    int resp = -1;
};

class Drive
{
public:
    void prepare(float sampleRate);
    void reset();
    void set(float amount, float blend) { amt = amount, bl = blend; }
    void tick(float &l, float &r);

private:
    float sr = 48000.0f, amt = 0.0f, bl = 0.0f, blSm = 0.0f, gSm = 1.0f;
    AdaaTanh shL, shR;
    OnePole toneL, toneR, preL, preR;
};
} // namespace hk
