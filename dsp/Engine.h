/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* HEXENKESSEL's engine, without JUCE: the ten voices, the master section (compressor, drive, volume), and the
 * sequencer, which plays the current pattern on the host's clock (its position in quarter notes, its tempo) - so it
 * follows the host's loops and jumps, sample-accurately. A new pattern starts at the end of the one playing (its
 * master length); the song plays its parts, each as many times as it says. */
#pragma once
#include <atomic>
#include <cmath>
#include <vector>
#include "Voices.h"
#include "Pattern.h"
#include "../common/SwtdLead.h"
#include "Fx.h"

namespace hk
{
/* what the panel does to the sequencer live (set before each block) */
struct Live {
    uint32_t mute = 0;          /* voices silenced (muted, or all outside the solo) */
    uint32_t roll = 0;          /* voices rolled (ROLL held): their own steps rest */
    float rollBeats = 0.25f;    /* the roll's rate, in quarter notes (1/8, 1/16, 1/32) */
    bool songOn = false;        /* SONG: its parts, one after the other */
    int songPat[16] = {};
    int songRep[16] = {};
    int songLen = 0;
    bool songStop = false;      /* at the song's end: stop (else it loops) */
    bool rec = false;           /* recording: the rolls go into the pattern too */
};

struct Transport {
    bool playing = false;
    double ppq = 0.0;       /* the position, in quarter notes, at the block's first sample */
    double bpm = 120.0;
    double end = std::nan("");   /* where the block ends (NaN: from the tempo): the next one starts exactly there */
};

class Engine
{
public:
    Engine();
    void prepare(float sampleRate);
    void reset();
    void setParam(int p, float v) { par[p] = v; }
    float param(int p) const { return par[p]; }

    /* a voice played now (MIDI, a key) */
    void play(int inst, Hit h);
    /* the DAW went back a loop of so many beats (0: it jumped elsewhere): the song and a pattern change go on */
    void rebase(double beats);
    /* render n samples (stereo, or mono into L) with the clock at t */
    void process(float *L, float *R, int n, const Transport &t);
    /* A HOST LEADS (D4WN's BEAT, SWTD Link): it says with a note when a step of a pattern plays; the ratchets, odds, locks,
       accents, shift and shuffle come from here. beats: the note's place in the song. false: no hit there */
    bool led = false;
    bool hostHit(int inst, int pattern, double beats);
    /* OUTS: a drum's own output (mono, after VOLUME), or null; sepOnly: those drums leave the main mix (SPLIT);
       sepAt: where in sep[] this process call starts */
    float *sep[NINST] = {};
    bool sepOnly = false;
    int sepAt = 0;

    Pattern patterns[NPATTERN];
    /* where each track is (for the panel), -1 stopped; the master step; what each voice sounds (0..1) */
    std::atomic<int> stepNow[NINST];
    std::atomic<int> masterNow{-1};
    std::atomic<float> meter[NINST];
    std::atomic<float> reduction{0.0f};         /* the compressor's gain reduction, dB */
    std::atomic<bool> songEnded{false};
    std::atomic<uint32_t> fired[NINST] = {};   /* the sequencer's hits on each instrument so far (for the clock's test) */
    int activePattern() const { return active; }
    int songPart() const { return songPos; }
    Live live;
    /* a hit recorded into the playing pattern at ppq (quantized to its track's step, or its timing kept as the
     * step's microtiming); false if the sequencer is not running */
    bool record(int inst, const Hit &h, double ppq, bool quantize);
    double positionNow() const { return posNow; }
    /* the sequencer's hits, written down (for the pattern dragged out as MIDI): when (samples since the log was
     * set), which voice, how. Null: nothing written. */
    struct Logged {
        long long at;
        int inst;
        Hit h;
    };
    std::vector<Logged> *log = nullptr;
    long long logPos = 0;

private:
    float sr = 48000.0f;
    float par[NPARAM] = {};
    /* what the voices hear: par, with the levels and the master's amounts glided over ~15 ms (a knob turned by
     * mouse, MIDI or the phone never steps the sound - no crackle) */
    float ps[NPARAM] = {};
    float glide = 0.001f;
    /* the parameter locks each voice's last hit brought (STUDIO), and which hat was hit last (they share a circuit) */
    uint8_t lockNow[NINST][NLOCK] = {};
    int lastHat = I_CH;
    bool anyLock(int i) const
    {
        for (uint8_t v : lockNow[i])
            if (v)
                return true;
        return false;
    }
    void lockOn(float *v, int inst, float *keep) const;
    void lockOff(float *v, int inst, const float *keep) const;
    Bd1 bd1;
    Bd2 bd2;
    Machine mach;
    Snare sd;
    Clap cp;
    Rimshot rs;
    Hats hats;
    CymbalVoice crash, ride;
    Compressor comp;
    Drive drive;
    DcBlock dcL, dcR;
    OnePole busL, busR;
    Svf djL, djR;           /* the DJ filter (low pass left of the middle, high pass right of it) */
    float djSm = 0.5f;     /* (the summing bus: its top end rolls off softly, as an analog mixer's does) */
    float gainSm = 0.0f;
    float lvl[NINST] = {};
    int sepPos = 0;

    struct Ev {
        int at;
        uint8_t inst;
        Hit h;
    };
    static constexpr int MAXEV = 1024;
    Ev ev[MAXEV];
    int nev = 0;
    swtd::LeadGrid grid;
    swtd::LeadQueue<Hit> due;
    int active = 0;
    bool wasPlaying = false, running = false;
    double lastSwitch = -1.0, posNow = 0.0, rollCtr = 0.0;
    uint32_t lastRoll = 0;
    int songPos = 0, songCount = 0;
    bool lapped = false;    /* (the DAW went round a loop: beat 0 can be a pattern's end) */

    /* the block: its first beat, beats a sample, samples; shift: the real clock minus the pattern's (the looper) */
    struct Span {
        double ppq0, spb, shift;
        int n;
    };
    void collect(const Pattern &pat, double from, double to, const Span &b);
    void sequence(double from, double to, const Span &b);
    void renderOne(float &l, float &r);
};

/* a track's step index at its j-th step since the master cycle began (its direction; RND: from the seed) */
int trackIndex(const Track &t, long long j, long long cycle, int track);
/* for a host that shows a pattern as a grid of sixteenths: how many until everything is round, in whole bars (0: longer than
 * 64, or a track that no grid can show - its speed, its direction random), and the step a track is on at one of them (-1:
 * between two steps). j: the track's own count since its last start */
int leadLength(const Pattern &p);
int leadStep(const Pattern &p, int track, int at, long long *j = nullptr);
} // namespace hk
