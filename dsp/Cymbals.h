/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The ten cymbal sets (a crash and a ride each), as the HexDrums keeps sampled cymbals: made here once, from
 * scratch (inharmonic partials, ring-modulated metal, a little noise, each set its own size, brightness and wash),
 * stored as 16-bit samples at 44.1 kHz - so the voices play them as a sampler plays samples. No outside recordings. */
#pragma once
#include <vector>

namespace hk
{
struct CymbalSample {
    std::vector<float> data;
    int loopStart = 0, loopEnd = 0;   /* the ride's loop (RIDE LOOP) */
};
constexpr float CYM_RATE = 44100.0f;
/* set 0..9; made the first time asked for (thread-safe), then shared */
const CymbalSample &crashSample(int set);
const CymbalSample &rideSample(int set);
void prepareCymbals();   /* all made now (call off the audio thread) */
} // namespace hk
