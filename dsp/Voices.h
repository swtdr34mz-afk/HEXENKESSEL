/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The ten voices, after the HexDrums' "mutant" analog circuits: each a small synth voice that the sequencer or a MIDI
 * note starts (with its velocity and the accent) and that reads its knobs live. The hats are one section (a shared
 * metal source, the closed and the open hat each their own envelope; FADE / EXCLUSIVE / INDEPENDENT). Crash and ride
 * play sampled cymbals as the HexDrums does - ten sets, made here from scratch (Cymbals.h) - their pitch the playback
 * rate, drop-sample: crunchy when low. Each voice has its own "component tolerance" (a few tenths of a percent of
 * tune and level, seeded) and a little drift from hit to hit, as analog drums do. */
#pragma once
#include <cstdint>
#include "Dsp.h"
#include "Params.h"

namespace hk
{
using namespace df;

struct Hit {
    float vel = 1.0f;     /* 0..1 */
    bool accent = false;
    uint8_t lk[12] = {};   /* the step's parameter locks (hk::LOCK_PARAM, NLOCK): 0 none, 1..255 the value */
};

struct VoiceBase {
    float sr = 48000.0f;
    Rng rng, wrng;
    /* the component tolerance (fixed for each voice, seeded): tune, level, decay, the warmth of its stages */
    float tol = 1.0f, tolLevel = 1.0f, tolDecay = 1.0f, bias = 0.1f;
    float amp = 0.0f;                    /* this hit's loudness (velocity, accent) */
    float hitTune = 1.0f, hitDecay = 1.0f;   /* no two hits quite alike */
    Wander thermal;                      /* the slow drift of the oscillators as the circuit warms */
    float th = 1.0f;
    int thCount = 0;
    void prepareBase(float s, uint32_t seed)
    {
        sr = s;
        rng = Rng(seed);
        wrng = Rng(seed * 2654435761u + 77u);
        tol = 1.0f + 0.015f * rng.bi();
        tolLevel = 1.0f + 0.05f * rng.bi();
        tolDecay = 1.0f + 0.07f * rng.bi();
        bias = 0.06f + 0.08f * rng.uni();
        thermal.prepare(s, 0.15f + 0.1f * rng.uni(), wrng);
        th = 1.0f;
        thCount = 0;
    }
    float hitAmp(const Hit &h, const float *p)
    {
        float v = 0.45f + 0.55f * h.vel;
        if (h.accent)
            v *= 1.0f + 0.7f * p[P_ACCENT];
        /* each hit: its pitch a few cents off, its length and loudness a hair different */
        hitTune = 1.0f + 0.0045f * rng.bi();
        hitDecay = tolDecay * (1.0f + 0.04f * rng.bi());
        return v * tolLevel * (1.0f + 0.06f * rng.bi());
    }
    float drift() { return hitTune; }
    /* the thermal drift, as a tuning factor (about +-0.35 %), updated every 32 samples */
    float warmTune()
    {
        if (--thCount <= 0) {
            thCount = 32;
            for (int i = 0; i < 32; ++i)
                thermal.tick(wrng);
            th = 1.0f + 0.0035f * thermal.v;
        }
        return th;
    }
    /* the voice's output: the VCA's warmth, and the faint hiss that leaks through it while it plays */
    float outStage(float y, float level)
    {
        return warm(0.6f * y, bias) * (1.04f / 0.6f) + 0.00025f * wrng.bi() * level;
    }
};

/* BASS DRUM 1: a triangle-core VCO (sine or square), its sub an octave down, a pitch envelope, the click */
struct Bd1 : VoiceBase {
    float ph = 0, phSub = 0, f0 = 50;
    Env env, pitch, click;
    BlepSquare sq;
    OnePole sqLp, clickHp, clickLp;
    AdaaTanh sat;
    float accBoost = 1.0f;
    void prepare(float s, uint32_t seed);
    void trigger(const Hit &h, const float *p);
    float tick(const float *p);
};

/* BD 2: the twin-T kick (a damped sine with the 808's little overshoot), its tone the pulse that rings it */
struct Bd2 : VoiceBase {
    float ph = 0;
    Env env, bend, pulse;
    OnePole pulseLp;
    AdaaTanh sat;
    void prepare(float s, uint32_t seed);
    void trigger(const Hit &h, const float *p);
    float tick(const float *p);
};

/* MACHINE: the membrane (two oscillators, detuned, a pitch envelope, the click) and the snappy (filtered noise) */
struct Machine : VoiceBase {
    float ph1 = 0, ph2 = 0;
    Env env, pitch, click, noise;
    Svf nbp;
    OnePole clickHp;
    void prepare(float s, uint32_t seed);
    void trigger(const Hit &h, const float *p);
    float tick(const float *p);
};

/* SNARE DRUM: two bridged-T shells and the snappy noise through a resonant filter */
struct Snare : VoiceBase {
    float ph1 = 0, ph2 = 0;
    Env shell1, shell2, snap, pitch;
    Svf filt;
    OnePole noiseLp, noiseLp2;
    void prepare(float s, uint32_t seed);
    void trigger(const Hit &h, const float *p);
    float tick(const float *p);
};

/* CLAP: noise from a shift register (lower pitch: a slower clock, more 8-bit), the claps, the tail, its reverb */
struct Clap : VoiceBase {
    uint32_t lfsr = 0xACE1u;
    float clk = 0, held = 0, t = 0, gap[3] = {0.009f, 0.009f, 0.009f};
    int burst = 0;
    Env env, tail, rev;
    Svf filt, revBp;
    OnePole revLp, revLp2;
    void prepare(float s, uint32_t seed);
    void trigger(const Hit &h, const float *p);
    float tick(const float *p);
};

/* RIMSHOT / CLAVES: three bridged-T rings, a state variable filter and its modulation envelope */
struct Rimshot : VoiceBase {
    float ph[3] = {}, fr[3] = {}, mix[3] = {}, ringTol[3] = {1.0f, 1.0f, 1.0f};
    Env ring[3], mod;
    Svf filt;
    AdaaTanh sat;
    int mode = 0;
    void prepare(float s, uint32_t seed);
    void trigger(const Hit &h, const float *p);
    float tick(const float *p);
};

/* six square waves at the 808's inharmonic ratios: the hats' metal */
struct Metal {
    BlepSquare sq[6];
    float hz[6] = {}, tolOsc[6] = {1, 1, 1, 1, 1, 1};
    void prepare(float s, const float *hz, float scale, float sr, Rng &r);
    void retune(float scale, float sr);
    float tick();
};

/* HIHATS: one metal source, the closed and the open hat; the choke as the MODE switch says */
struct Hats : VoiceBase {
    Metal metal;
    Env ch, oh;
    Svf bp1, bp2, hp, out;
    float ohCut = 1.0f;          /* the open hat's choke (FADE: a quick fade, EXCLUSIVE: cut) */
    float pitchSet = -1.0f;      /* (the PITCH the metal and its filters are tuned to) */
    float lastC = 0, lastO = 0;  /* (the two hats' share of the last sample, for the meters) */
    void prepare(float s, uint32_t seed);
    void trigger(bool open, const Hit &h, const float *p);
    void tick(const float *p, float &closedOut, float &openOut);
};

/* CRASH and RIDE: a sampled cymbal (one of the ten sets) played back at its pitch, its decay an envelope over it */
struct CymbalVoice : VoiceBase {
    bool ride = false;
    double pos = -1.0;           /* in the sample's frames; < 0 silent */
    int set = 0, repeats = 0;
    Env env;
    float gain = 1.0f;
    void prepare(float s, uint32_t seed, bool isRide);
    void trigger(const Hit &h, const float *p);
    float tick(const float *p);
};
} // namespace hk
