/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Voices.h"
#include "Cymbals.h"

namespace hk
{
namespace
{
/* a level knob: an audio taper */
inline float levelOf(float v) { return v * v; }
/* a sine with its peaks rounded a little, as a bridged-T oscillator's */
inline float roundSine(float ph, float k)
{
    float s = std::sin(TAU * ph);
    return std::tanh(k * s) / std::tanh(k);
}
/* a triangle core shaped towards a sine (the VCO's sine is never quite one) */
inline float triSine(float ph)
{
    float t = 4.0f * std::fabs(ph - 0.5f) - 1.0f;          /* triangle, -1..1 */
    return std::sin(1.45f * t) / std::sin(1.45f);
}
/* an accent lengthens the sound a little too */
inline float accLen(const Hit &h, const float *p) { return h.accent ? 1.0f + 0.25f * p[P_ACCENT] : 1.0f; }
inline void adv(float &ph, float hz, float sr)
{
    ph += hz / sr;
    ph -= std::floor(ph);
}
/* a knob's decay that turns into a drone at the top: the last tenth of its turn goes on and on */
inline float droneDecay(float v, float lo, float hi)
{
    if (v < 0.9f)
        return expMap(v / 0.9f, lo, hi);
    float t = (v - 0.9f) / 0.1f;
    return hi * std::pow(40.0f, t * t);
}
} // namespace

/* ---------------------------------------------------------------- BASS DRUM 1
 * The VCO kick: a triangle core, as a sine or a square (with its edges band limited and softened), its sub an octave
 * down; the pitch envelope (PITCH DECAY its time, DECAY AMT its depth, up to four octaves); the click (a few ms of
 * pulse and noise). PITCH 25..160 Hz, DECAY 40 ms .. 3 s - from a disco tom to a gabber kick. */
void Bd1::prepare(float s, uint32_t seed)
{
    prepareBase(s, seed);
    sqLp.setLp(2400.0f, s);
    clickHp.setLp(900.0f, s);
    clickLp.setLp(9000.0f, s);
}

void Bd1::trigger(const Hit &h, const float *p)
{
    amp = hitAmp(h, p);
    accBoost = h.accent ? 1.0f + 0.4f * p[P_ACCENT] : 1.0f;
    ph = 0.25f + 0.004f * rng.bi();                    /* (about the triangle's zero: hardly a click of its own) */
    phSub = 0.0f;
    sq.ph = 0.0f;
    f0 = expMap(p[P_BD1_PITCH], 25.0f, 160.0f) * tol * drift();
    env.trigger(expMap(p[P_BD1_DECAY], 0.04f, 3.0f) * accLen(h, p) * hitDecay, sr, 1.0f, 0.0004f);
    pitch.trigger(expMap(p[P_BD1_PDECAY], 0.002f, 0.25f) * hitDecay, sr, 1.0f, 0.00002f);
    click.trigger(0.0018f, sr, 1.0f, 0.00003f);
    sat.reset();
}

float Bd1::tick(const float *p)
{
    if (env.done())
        return 0.0f;
    float pe = pitch.tick();
    float oct = 4.0f * p[P_BD1_PAMT] * p[P_BD1_PAMT] * accBoost;
    float f = f0 * std::exp2(oct * pe) * warmTune();
    adv(ph, f, sr);
    adv(phSub, f * 0.5f, sr);
    float y;
    if (stepOf(P_BD1_WAVE, p[P_BD1_WAVE]) == W_SQUARE) {
        sq.set(f, sr);
        y = sqLp.lp(sq.tick()) * 0.9f;
    } else
        y = triSine(ph);
    float sub = std::sin(TAU * phSub);
    y += sub * 1.1f * levelOf(p[P_BD1_SUB]);
    float c = click.tick();
    y += c * levelOf(p[P_BD1_CLICK]) * 2.2f * clickLp.lp(clickHp.hp(0.6f + 0.6f * rng.bi()));
    y *= env.tick();
    /* the VCA's soft limit: the long, loud settings get the gabber edge */
    y = sat.tick(1.6f * y) * 0.8f;
    return outStage(y * amp * levelOf(p[P_BD1_LEVEL]) * 1.15f, env.v);
}

/* ---------------------------------------------------------------- BD 2
 * The twin-T kick: a ringing sine (its first cycles a little sharp, as the 808's are) and the pulse that rings it,
 * its brightness the TONE. PITCH 30..150 Hz (a tom too), DECAY 50 ms .. 1.6 s. */
void Bd2::prepare(float s, uint32_t seed) { prepareBase(s, seed); }

void Bd2::trigger(const Hit &h, const float *p)
{
    amp = hitAmp(h, p);
    ph = 0.0f;
    env.trigger(expMap(p[P_BD2_DECAY], 0.05f, 1.6f) * accLen(h, p) * hitDecay, sr, 1.0f, 0.0005f);
    bend.trigger(0.012f, sr);
    pulse.trigger(0.0012f, sr, 1.0f, 0.00002f);
    pulseLp.setLp(expMap(p[P_BD2_TONE], 250.0f, 9000.0f), sr);
    pulseLp.reset();
    sat.reset();
}

float Bd2::tick(const float *p)
{
    if (env.done())
        return 0.0f;
    float f = expMap(p[P_BD2_PITCH], 30.0f, 150.0f) * tol * hitTune * warmTune() * (1.0f + 0.35f * bend.tick());
    adv(ph, f, sr);
    float y = roundSine(ph, 1.2f) * env.tick();
    float pl = pulse.tick();
    y += pulseLp.lp(pl * (0.8f + 0.2f * rng.bi())) * (0.15f + 0.9f * p[P_BD2_TONE]);
    y = sat.tick(1.25f * y) * 0.9f;
    return outStage(y * amp * levelOf(p[P_BD2_LEVEL]) * 1.1f, env.v);
}

/* ---------------------------------------------------------------- MACHINE
 * The membrane: two oscillators (MEMBRANE 2 above MEMBRANE 1 by DETUNE, up to 2.5 times), a pitch envelope, the
 * click; MEMBRANE DECAY 15 ms .. 2.5 s, and past that a drone. The snappy: noise through a band pass (NOISE PITCH
 * 200 Hz .. 12 kHz) with its own decay. Snares, toms, zaps, bass tones, noise blasts. */
void Machine::prepare(float s, uint32_t seed)
{
    prepareBase(s, seed);
    clickHp.setLp(1200.0f, s);
}

void Machine::trigger(const Hit &h, const float *p)
{
    amp = hitAmp(h, p);
    ph1 = 0.25f + 0.004f * rng.bi();
    /* (the second oscillator runs free, as a VCO does: it meets each hit at another phase) */
    env.trigger(droneDecay(p[P_MA_DECAY], 0.015f, 2.5f) * accLen(h, p) * hitDecay, sr, 1.0f, 0.0004f);
    pitch.trigger(expMap(p[P_MA_PDECAY], 0.002f, 0.4f), sr, 1.0f, 0.00002f);
    click.trigger(0.0012f, sr, 1.0f, 0.00002f);
    noise.trigger(droneDecay(p[P_MA_NDECAY], 0.01f, 1.5f) * accLen(h, p) * hitDecay, sr, 1.0f, 0.0003f);
}

float Machine::tick(const float *p)
{
    if (env.done() && noise.done())
        return 0.0f;
    float pe = pitch.tick();
    float f1 = expMap(p[P_MA_PITCH], 35.0f, 900.0f) * tol * hitTune * warmTune() * std::exp2(3.0f * p[P_MA_PAMT] * p[P_MA_PAMT] * pe);
    float f2 = f1 * (1.0f + 1.5f * p[P_MA_DETUNE]) * (2.0f - tol);   /* (the second VCO's own tolerance) */
    adv(ph1, f1, sr);
    adv(ph2, f2, sr);
    float e = env.tick();
    float y = (triSine(ph1) * levelOf(p[P_MA_M1]) + triSine(ph2) * levelOf(p[P_MA_M2])) * e;
    y += click.tick() * levelOf(p[P_MA_CLICK]) * 1.8f * clickHp.hp(0.5f + 0.5f * rng.bi());
    nbp.nl = 0.15f;
    nbp.set(expMap(p[P_MA_NPITCH], 200.0f, 12000.0f) * tol, 0.9f, sr);
    nbp.tick(rng.bi());
    y += nbp.bp * 1.6f * levelOf(p[P_MA_NLEVEL]) * noise.tick();
    return outStage(std::tanh(y) * amp * levelOf(p[P_MA_LEVEL]) * 1.05f, std::max(env.v, noise.v));
}

/* ---------------------------------------------------------------- SNARE DRUM
 * Two bridged-T shells (SHELL PITCH 120..420 Hz, the second 1.6 times up; TONE from the low to the high one) and the
 * snappy (noise through the filter: HP or BP, CUTOFF 400 Hz .. 12 kHz, RESONANCE in three steps), DECAY the snappy's
 * length. SHELL / SNAPPY: the mix. */
void Snare::prepare(float s, uint32_t seed)
{
    prepareBase(s, seed);
    noiseLp.setLp(6500.0f, s);
    noiseLp2.setLp(1800.0f, s);
}

void Snare::trigger(const Hit &h, const float *p)
{
    amp = hitAmp(h, p);
    ph1 = ph2 = 0.0f;
    float tone = p[P_SD_TONE];
    shell1.trigger((0.05f + 0.05f * (1.0f - tone)) * hitDecay, sr);
    shell2.trigger((0.03f + 0.03f * tone) * hitDecay, sr);
    pitch.trigger(0.008f, sr);
    snap.trigger(expMap(p[P_SD_DECAY], 0.04f, 0.6f) * accLen(h, p) * hitDecay, sr, 1.0f, 0.0005f);
}

float Snare::tick(const float *p)
{
    if (shell1.done() && shell2.done() && snap.done())
        return 0.0f;
    float pe = pitch.tick();
    float f1 = expMap(p[P_SD_PITCH], 120.0f, 420.0f) * tol * hitTune * warmTune() * (1.0f + 0.25f * pe);
    adv(ph1, f1, sr);
    adv(ph2, f1 * 1.6f * (2.0f - tol), sr);
    float tone = p[P_SD_TONE];
    float shell = roundSine(ph1, 1.3f) * shell1.tick() * (1.1f - 0.6f * tone) + roundSine(ph2, 1.3f) * shell2.tick() * (0.4f + 0.7f * tone);
    static const float Q[3] = {0.7f, 2.2f, 5.5f};
    float q = Q[stepOf(P_SD_RES, p[P_SD_RES])];
    filt.nl = 0.12f;
    filt.set(expMap(p[P_SD_CUTOFF], 400.0f, 12000.0f) * tol, q, sr);
    filt.tick(noiseLp.lp(rng.bi()));
    float n = stepOf(P_SD_FMODE, p[P_SD_FMODE]) == SDF_BP ? filt.bp * (1.2f + 0.15f * q) : filt.hp;
    n = n * 0.7f + noiseLp2.lp(n) * 0.6f;                 /* (the snappy's body: the wires buzz low too) */
    n *= snap.tick();
    float b = p[P_SD_BLEND];
    float y = shell * (1.0f - b) * 2.2f + n * b * 1.3f;
    return outStage(std::tanh(y * 1.1f) * amp * levelOf(p[P_SD_LEVEL]), std::max(shell1.v, snap.v));
}

/* ---------------------------------------------------------------- CLAP
 * The noise from a 16-bit shift register, clocked by PITCH (2..60 kHz: low, it turns grainy, 8-bit); the claps (four
 * quick bursts), the tail (SUSTAIN 30 ms .. 1 s), through the filter (BP or HP, CUTOFF 400 Hz .. 9 kHz). The reverb:
 * a longer, softer wash after it (REVERB DECAY 0.1 .. 2.5 s), from the filtered noise (TOP) or from its lows - the
 * body (BOTTOM); OFF: none. */
void Clap::prepare(float s, uint32_t seed)
{
    prepareBase(s, seed);
    lfsr = 0xACE1u ^ seed;
    if (!lfsr)
        lfsr = 1;
    revLp.setLp(700.0f, s);
    revLp2.setLp(500.0f, s);
}

void Clap::trigger(const Hit &h, const float *p)
{
    amp = hitAmp(h, p);
    t = 0.0f;
    burst = 0;
    env.trigger(0.0045f, sr, 1.0f, 0.0002f);
    tail.trigger(expMap(p[P_CP_SUSTAIN], 0.03f, 1.0f) * accLen(h, p) * hitDecay, sr, 0.0f, 0.0005f);
    rev.trigger(expMap(p[P_CP_RDECAY], 0.1f, 2.5f) * hitDecay, sr, 0.0f, 0.02f);
    /* the claps' spacing: never the same twice (the hands of a crowd) */
    for (float &g : gap)
        g = 0.009f * (1.0f + 0.12f * rng.bi());
}

float Clap::tick(const float *p)
{
    if (burst > 3 && env.done() && tail.done() && rev.done())
        return 0.0f;
    /* the clock of the shift register */
    clk += expMap(p[P_CP_PITCH], 2000.0f, 60000.0f) * tol * hitTune * warmTune() / sr;
    while (clk >= 1.0f) {
        clk -= 1.0f;
        uint32_t bit = ((lfsr >> 0) ^ (lfsr >> 2) ^ (lfsr >> 3) ^ (lfsr >> 5)) & 1u;
        lfsr = (lfsr >> 1) | (bit << 15);
        held = (lfsr & 1u) ? 1.0f : -1.0f;
    }
    /* the bursts: every 9 ms, the fourth goes on into the tail */
    t += 1.0f / sr;
    if (burst < 3 && t > gap[0] + (burst > 0 ? gap[1] : 0.0f) + (burst > 1 ? gap[2] : 0.0f)) {
        ++burst;
        env.trigger(burst == 3 ? 0.006f : 0.0045f, sr, 1.0f, 0.0002f);
        if (burst == 3) {
            tail.v = 0.75f;
            tail.att = 1.0f;
            rev.v = 1.0f;
        }
    }
    float e = env.tick() + tail.tick();
    filt.nl = 0.12f;
    filt.set(expMap(p[P_CP_CUTOFF], 400.0f, 9000.0f) * tol, 1.6f, sr);
    filt.tick(held);
    float n = stepOf(P_CP_FILT, p[P_CP_FILT]) == CPF_HP ? filt.hp : filt.bp * 1.6f;
    float y = n * e;
    int rv = stepOf(P_CP_REV, p[P_CP_REV]);
    float r = rev.tick();
    if (rv == CPR_TOP) {
        revBp.set(expMap(p[P_CP_CUTOFF], 600.0f, 7000.0f), 0.8f, sr);
        revBp.tick(rng.bi());
        y += revBp.bp * r * 0.45f;
    } else if (rv == CPR_BOTTOM)
        y += revLp2.lp(revLp.lp(rng.bi())) * r * 3.2f;
    return outStage(std::tanh(y * 1.2f) * amp * levelOf(p[P_CP_LEVEL]), std::max(env.v, std::max(tail.v, rev.v)));
}

/* ---------------------------------------------------------------- RIMSHOT / CLAVES
 * Three bridged-T rings: HI the rimshot (1 : 3.66 : 5.4), LOW the same an octave down and longer, CLV one clear
 * ring (the claves). PITCH 60 Hz .. 3 kHz: a kick, a tom, a rim, a blip. The state variable filter after them (LP /
 * HP / BP, CUTOFF 80 Hz .. 16 kHz, RESONANCE), its cutoff swept by the modulation envelope (MOD DECAY 3 ms ..
 * 0.8 s), up or down by FILTER MOD - zaps. */
void Rimshot::prepare(float s, uint32_t seed)
{
    prepareBase(s, seed);
    for (int i = 1; i < 3; ++i)
        ringTol[i] = 1.0f + 0.012f * rng.bi();        /* (the three rings' parts: each a little off) */
}

void Rimshot::trigger(const Hit &h, const float *p)
{
    amp = hitAmp(h, p);
    mode = stepOf(P_RS_MODE, p[P_RS_MODE]);
    static const float R[3][3] = {{1.0f, 3.66f, 5.4f}, {0.5f, 1.83f, 2.7f}, {2.0f, 0.0f, 0.0f}};
    static const float D[3][3] = {{0.022f, 0.012f, 0.008f}, {0.06f, 0.03f, 0.015f}, {0.07f, 0.0f, 0.0f}};
    static const float M[3][3] = {{0.6f, 0.8f, 0.4f}, {0.9f, 0.6f, 0.3f}, {1.4f, 0.0f, 0.0f}};
    float base = expMap(p[P_RS_PITCH], 60.0f, 3000.0f) * tol * drift();
    for (int i = 0; i < 3; ++i) {
        fr[i] = base * R[mode][i] * ringTol[i];
        mix[i] = M[mode][i];
        ph[i] = 0.0f;
        if (D[mode][i] > 0.0f)
            ring[i].trigger(D[mode][i] * accLen(h, p) * hitDecay * (mode == RSM_CLV ? 1.0f : 120.0f / std::max(120.0f, base * 0.25f)), sr, 1.0f, 0.00005f);
        else
            ring[i].v = 0.0f;
    }
    mod.trigger(expMap(p[P_RS_MDECAY], 0.003f, 0.8f), sr, 1.0f, 0.00002f);
    sat.reset();
}

float Rimshot::tick(const float *p)
{
    if (ring[0].done() && ring[1].done() && ring[2].done())
        return 0.0f;
    float y = 0.0f;
    const float wt = warmTune();
    for (int i = 0; i < 3; ++i) {
        if (mix[i] == 0.0f)
            continue;
        adv(ph[i], std::min(fr[i] * wt, sr * 0.45f), sr);
        y += std::sin(TAU * ph[i]) * ring[i].tick() * mix[i];
    }
    /* the rimshot's edge: its rings driven a little into each other */
    if (mode != RSM_CLV)
        y = sat.tick(2.2f * y) * 0.75f;
    float fm = (p[P_RS_FMOD] - 0.5f) * 2.0f;                 /* -1..+1: down or up, five octaves */
    float cut = expMap(p[P_RS_CUTOFF], 80.0f, 16000.0f) * std::exp2(5.0f * fm * mod.tick());
    filt.nl = 0.1f;
    filt.set(cut * tol, 0.6f + 9.0f * p[P_RS_RES] * p[P_RS_RES], sr);
    filt.tick(y);
    int ft = stepOf(P_RS_FILT, p[P_RS_FILT]);
    float o = ft == RSF_LP ? filt.lp : (ft == RSF_HP ? filt.hp : filt.bp * 1.4f);
    return outStage(std::tanh(o * 1.1f) * amp * levelOf(p[P_RS_LEVEL]) * 1.1f, ring[0].v);
}

/* ---------------------------------------------------------------- HIHATS */
void Metal::prepare(float s, const float *f, float scale, float sr, Rng &r)
{
    (void)s;
    for (int i = 0; i < 6; ++i) {
        hz[i] = f[i];
        tolOsc[i] = 1.0f + 0.008f * r.bi();            /* six oscillators, six sets of parts */
        sq[i].duty = 0.5f + 0.035f * r.bi();          /* none of them a perfect square */
        sq[i].set(hz[i] * tolOsc[i] * scale, sr);
        sq[i].ph = r.uni();
    }
}

void Metal::retune(float scale, float sr)
{
    for (int i = 0; i < 6; ++i)
        sq[i].set(hz[i] * tolOsc[i] * scale, sr);
}

float Metal::tick()
{
    float y = 0.0f;
    for (auto &q : sq)
        y += q.tick();
    return y * (1.0f / 6.0f);
}

static const float METAL_HZ[6] = {205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f};

/* The 808's metal (six squares) through two band passes and a high pass; the closed hat 30 ms, the open hat DECAY
 * 60 ms .. 1.6 s. FILTER on: a band pass after it all (CUTOFF 500 Hz .. 16 kHz - low, the hats almost vanish).
 * MODE: FADE - a closed hat fades the open one quickly; EXCLUSIVE - each cuts the other; INDEPENDENT - both ring. */
void Hats::prepare(float s, uint32_t seed)
{
    prepareBase(s, seed);
    metal.prepare(s, METAL_HZ, 1.08f * tol, s, rng);
    bp1.set(3440.0f * tol, 1.6f, s);
    bp2.set(7100.0f * (2.0f - tol), 1.6f, s);
    hp.set(6200.0f, 0.75f, s);
}

void Hats::trigger(bool open, const Hit &h, const float *p)
{
    float a = hitAmp(h, p);
    int mode = stepOf(P_HH_MODE, p[P_HH_MODE]);
    if (open) {
        oh.trigger(expMap(p[P_HH_DECAY], 0.06f, 1.6f) * accLen(h, p) * hitDecay, sr, a, 0.0003f);
        ohCut = 1.0f;
        if (mode == HHM_EXCL)
            ch.v *= 0.0f;
    } else {
        ch.trigger(0.03f * accLen(h, p) * hitDecay, sr, a, 0.0003f);
        if (mode == HHM_FADE)
            oh.setTau(0.012f, sr);
        else if (mode == HHM_EXCL)
            oh.v = 0.0f;
    }
}

void Hats::tick(const float *p, float &closedOut, float &openOut)
{
    closedOut = openOut = 0.0f;
    if (ch.done() && oh.done())
        return;
    /* PITCH: the metal an octave down or up, its band passes following part of the way (the sizzle stays) */
    const float pk = std::exp2((p[P_HH_PITCH] - 0.5f) * 2.0f);
    if (p[P_HH_PITCH] != pitchSet) {
        pitchSet = p[P_HH_PITCH];
        const float fk = std::pow(pk, 0.6f);
        bp1.set(3440.0f * tol * fk, 1.6f, sr);
        bp2.set(7100.0f * (2.0f - tol) * fk, 1.6f, sr);
        hp.set(6200.0f * std::pow(pk, 0.4f), 0.75f, sr);
        metal.retune(1.08f * tol * th * pk, sr);
    }
    /* (the oscillators drift with the warmth; they run on whether the hats sound or not) */
    if (thCount <= 1)
        metal.retune(1.08f * tol * th * pk, sr);
    warmTune();
    float m = metal.tick() * 0.9f + 0.18f * rng.bi();
    bp1.tick(m);
    bp2.tick(m);
    hp.tick(bp1.bp + bp2.bp);
    float y = hp.hp;
    if (stepOf(P_HH_FILT, p[P_HH_FILT]) == 1) {
        out.set(expMap(p[P_HH_CUTOFF], 500.0f, 16000.0f), 1.1f, sr);
        out.tick(y);
        y = out.bp * 1.7f;
    }
    closedOut = outStage(y * ch.tick() * levelOf(p[P_CH_LEVEL]) * 2.6f, ch.v);
    openOut = outStage(y * oh.tick() * levelOf(p[P_OH_LEVEL]) * 2.6f, oh.v);
}

/* ---------------------------------------------------------------- CRASH / RIDE
 * The set's sample played from its start at PITCH (half to double speed, drop-sample: crunchy and aliased low, as
 * a sampler's), its DECAY an envelope over it (0.08 s .. the sample's own length). RIDE LOOP: the ride's body loops
 * after its first pass, each time a little softer - a longer cymbal, or a fake echo. */
void CymbalVoice::prepare(float s, uint32_t seed, bool isRide)
{
    prepareBase(s, seed);
    ride = isRide;
    pos = -1.0;
}

void CymbalVoice::trigger(const Hit &h, const float *p)
{
    amp = hitAmp(h, p);
    set = stepOf(P_CY_SELECT, p[P_CY_SELECT]);
    pos = 0.0;
    repeats = 0;
    gain = 1.0f;
    float d = p[ride ? P_RD_DECAY : P_CR_DECAY];
    env.trigger(d > 0.97f ? 1e4f : expMap(d / 0.97f, 0.08f, 6.0f) * accLen(h, p) * hitDecay, sr, 1.0f, 0.0002f);
}

float CymbalVoice::tick(const float *p)
{
    if (pos < 0.0)
        return 0.0f;
    const CymbalSample &cs = ride ? rideSample(set) : crashSample(set);
    const int n = (int)cs.data.size();
    float pv = (p[ride ? P_RD_PITCH : P_CR_PITCH] - 0.5f) * 2.0f;
    double step = (double)(CYM_RATE / sr) * std::exp2(pv) * tol * hitTune * warmTune();
    int i = (int)pos;
    if (i >= n) {
        pos = -1.0;
        return 0.0f;
    }
    float y = cs.data[(size_t)i] * gain;
    pos += step;
    if (ride && p[P_RD_LOOP] >= 0.5f && pos >= (double)cs.loopEnd && repeats < 64) {
        /* (the jump lands where the wash is as loud: no click worth hearing) */
        pos -= (double)(cs.loopEnd - cs.loopStart);
        gain *= 0.78f;
        ++repeats;
    }
    float e = env.tick();
    if (env.done() || gain < 0.01f)
        pos = -1.0;
    return outStage(y * e * amp * levelOf(p[ride ? P_RD_LEVEL : P_CR_LEVEL]) * 1.3f, e);
}
} // namespace hk
