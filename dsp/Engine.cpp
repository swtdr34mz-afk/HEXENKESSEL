/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Engine.h"
#include "Cymbals.h"
#include <cstring>

namespace hk
{
/* (the first seven: the STUDIO strip's; the rest under MORE) */
const int LOCK_PARAM[NINST][NLOCK] = {
    {P_BD1_PITCH, P_BD1_DECAY, P_BD1_PAMT, P_BD1_PDECAY, P_BD1_CLICK, P_BD1_SUB, P_BD1_LEVEL, P_BD1_WAVE, -1, -1, -1, -1},
    {P_BD2_PITCH, P_BD2_DECAY, P_BD2_TONE, P_BD2_LEVEL, -1, -1, -1, -1, -1, -1, -1, -1},
    {P_MA_PITCH, P_MA_DECAY, P_MA_NDECAY, P_MA_NLEVEL, P_MA_CLICK, P_MA_PAMT, P_MA_LEVEL, P_MA_DETUNE, P_MA_M1, P_MA_M2, P_MA_PDECAY, P_MA_NPITCH},
    {P_SD_PITCH, P_SD_DECAY, P_SD_CUTOFF, P_SD_TONE, P_SD_BLEND, P_SD_RES, P_SD_LEVEL, P_SD_FMODE, -1, -1, -1, -1},
    {P_CP_PITCH, P_CP_SUSTAIN, P_CP_RDECAY, P_CP_CUTOFF, P_CP_REV, P_CP_FILT, P_CP_LEVEL, -1, -1, -1, -1, -1},
    {P_RS_PITCH, P_RS_MDECAY, P_RS_CUTOFF, P_RS_RES, P_RS_FMOD, P_RS_MODE, P_RS_LEVEL, P_RS_FILT, -1, -1, -1, -1},
    {P_HH_PITCH, P_HH_DECAY, P_HH_CUTOFF, P_HH_FILT, P_CH_LEVEL, -1, -1, -1, -1, -1, -1, -1},
    {P_HH_PITCH, P_HH_DECAY, P_HH_CUTOFF, P_HH_FILT, P_OH_LEVEL, -1, -1, -1, -1, -1, -1, -1},
    {P_CR_PITCH, P_CR_DECAY, P_CY_SELECT, P_CR_LEVEL, -1, -1, -1, -1, -1, -1, -1, -1},
    {P_RD_PITCH, P_RD_DECAY, P_CY_SELECT, P_RD_LOOP, P_RD_LEVEL, -1, -1, -1, -1, -1, -1, -1},
};
const char *const LOCK_SHORT[NINST][NLOCK] = {
    {"TUN", "DEC", "SWD", "SWT", "CLK", "SUB", "LEV", "WAV"},
    {"TUN", "DEC", "TON", "LEV"},
    {"TUN", "DEC", "NDC", "NLV", "CLK", "SWD", "LEV", "DET", "OS1", "OS2", "SWT", "NTN"},
    {"TUN", "DEC", "CUT", "TON", "BLD", "RES", "LEV", "FLT"},
    {"TUN", "SUS", "RVD", "CUT", "REV", "FLT", "LEV"},
    {"TUN", "DEC", "CUT", "RES", "FMD", "MOD", "LEV", "FLT"},
    {"TUN", "DEC", "CUT", "FLT", "LEV"},
    {"TUN", "DEC", "CUT", "FLT", "LEV"},
    {"TUN", "DEC", "SET", "LEV"},
    {"TUN", "DEC", "SET", "LOP", "LEV"},
};
const float SCALE_SPEED[NSCALE] = {0.125f, 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 4.0f};
const char *const SCALE_NAME[NSCALE] = {"1/8", "1/4", "1/2", "3/4", "1", "3/2", "2", "4"};
const char *const DIR_NAME[NDIR] = {"FWD", "BWD", "PP", "PP2", "RND"};
const char *const ODDS_NAME[NODDS] = {"ALL", "1/8", "2/8", "3/8", "4/8", "5/8", "6/8", "7/8",
                                      "10%", "25%", "50%", "75%", "90%"};

void Pattern::setTrack(int track, const char *txt)
{
    for (int i = 0; i < MAXSTEP; ++i)
        s[track][i] = Step();
    int i = 0;
    for (; txt[i] && i < MAXSTEP; ++i) {
        Step &st = s[track][i];
        char c = txt[i];
        if (c == 'x')
            st.f = S_ON;
        else if (c == 'X')
            st.f = S_ON | S_ACC;
        else if (c >= '2' && c <= '8')
            st.f = S_ON, st.rep = (uint8_t)(c - '0');
        else if (c == '?')
            st.f = S_ON, st.odds = 10;
        else if (c == '-')
            st.f = S_ON, st.shift = 25;
        else if (c == '<')
            st.f = S_ON, st.shift = -20;
    }
    t[track].len = (uint8_t)(i > 0 ? i : 16);
}

namespace
{
/* a number from a step's place, its track and a seed: the same each time that step is looked at */
inline float hash01(long long k, int tr, uint32_t seed)
{
    const uint64_t m1 = 0x9E3779B97F4A7C15u, m2 = 0xC2B2AE3D27D4EB4Fu;
    uint64_t x = ((uint64_t)k * m1) ^ ((uint64_t)(tr + 1) * m2) ^ (uint64_t)seed;
    x ^= x >> 31;
    x *= (uint64_t)0xBF58476D1CE4E5B9u;
    x ^= x >> 27;
    x *= (uint64_t)0x94D049BB133111EBu;
    x ^= x >> 31;
    return (float)(x >> 40) * (1.0f / 16777216.0f);
}
template <typename T> inline T hkClamp(T v, T a, T b) { return v < a ? a : (v > b ? b : v); }
inline long long posModL(long long a, long long m)
{
    long long r = a % m;
    return r < 0 ? r + m : r;
}
constexpr double SIXTEENTH = 0.25;       /* the base step, in quarter notes */
} // namespace

int trackIndex(const Track &t, long long j, long long cycle, int track)
{
    const int len = std::max(1, (int)t.len);
    switch (t.dir) {
    case DIR_BWD: return len - 1 - (int)posModL(j, len);
    case DIR_PP: {
        if (len < 2)
            return 0;
        long long P = 2 * len - 2, k = posModL(j, P);
        return (int)(k < len ? k : P - k);
    }
    case DIR_PP2: {
        long long P = 2 * len, k = posModL(j, P);
        return (int)(k < len ? k : P - 1 - k);
    }
    case DIR_RND: return (int)(hash01(j + cycle * 4099, track, 0x7A11u) * (float)len) % len;
    default: return (int)posModL(j, len);
    }
}

Engine::Engine()
{
    for (auto &s : stepNow)
        s.store(-1);
    for (auto &m : meter)
        m.store(0.0f);
    prepareCymbals();
}

void Engine::prepare(float sampleRate)
{
    sr = sampleRate;
    for (int p = 0; p < NPARAM; ++p)
        par[p] = PARAMS[p].def;
    reset();
}

/* every voice silent and as built (the same seeds: the same "components" each time) */
void Engine::reset()
{
    for (auto &v : lockNow)
        for (auto &k : v)
            k = 0;
    bd1 = Bd1();
    bd2 = Bd2();
    mach = Machine();
    sd = Snare();
    cp = Clap();
    rs = Rimshot();
    hats = Hats();
    crash = CymbalVoice();
    ride = CymbalVoice();
    bd1.prepare(sr, 0x1001u);
    bd2.prepare(sr, 0x2002u);
    mach.prepare(sr, 0x3003u);
    sd.prepare(sr, 0x4004u);
    cp.prepare(sr, 0x5005u);
    rs.prepare(sr, 0x6006u);
    hats.prepare(sr, 0x7007u);
    crash.prepare(sr, 0x8008u, false);
    ride.prepare(sr, 0x9009u, true);
    comp.prepare(sr);
    drive.prepare(sr);
    busL.setLp(17000.0f, sr);
    busR.setLp(17000.0f, sr);
    busL.reset();
    busR.reset();
    dcL.set(sr);
    dcR.set(sr);
    dcL.reset();
    dcR.reset();
    wasPlaying = false;
    nev = 0;
    for (auto &l : lvl)
        l = 0.0f;
    gainSm = par[P_VOLUME] * par[P_VOLUME] * 2.0f;
    glide = 1.0f - std::exp(-1.0f / (0.015f * sr));
    for (int i = 0; i < NPARAM; ++i)
        ps[i] = par[i];
}

/* a voice's locks laid over a parameter view (the old values kept in keep[]) and taken off again */
void Engine::lockOn(float *v, int inst, float *keep) const
{
    for (int k = 0; k < NLOCK; ++k) {
        const int p = LOCK_PARAM[inst][k];
        if (p >= 0) {
            keep[k] = v[p];
            if (lockNow[inst][k])
                v[p] = lockValue(lockNow[inst][k]);
        }
    }
}

void Engine::lockOff(float *v, int inst, const float *keep) const
{
    for (int k = NLOCK - 1; k >= 0; --k)
        if (LOCK_PARAM[inst][k] >= 0)
            v[LOCK_PARAM[inst][k]] = keep[k];
}

void Engine::play(int inst, Hit h)
{
    if ((live.mute >> inst) & 1u)
        return;
    /* the hit's locks hold for its voice until the next hit (a hit without any: the knobs again) */
    for (int k = 0; k < NLOCK; ++k)
        lockNow[inst][k] = h.lk[k];
    if (inst == I_CH || inst == I_OH)
        lastHat = inst;
    float keep[NLOCK];
    lockOn(par, inst, keep);
    switch (inst) {
    case I_BD1: bd1.trigger(h, par); break;
    case I_BD2: bd2.trigger(h, par); break;
    case I_MACH: mach.trigger(h, par); break;
    case I_SD: sd.trigger(h, par); break;
    case I_CP: cp.trigger(h, par); break;
    case I_RS: rs.trigger(h, par); break;
    case I_CH: hats.trigger(false, h, par); break;
    case I_OH: hats.trigger(true, h, par); break;
    case I_CR: crash.trigger(h, par); break;
    case I_RD: ride.trigger(h, par); break;
    default: break;
    }
    lockOff(par, inst, keep);
}

/* The events of [from, to) (in beats) from a pattern. The master cycle:
 * every track starts again at each multiple of the master length; inside it, track t's j-th step lasts a sixteenth
 * divided by its scale's speed, and plays the step its direction gives. */
/* (an event belongs to the stretch [from, to) it lies in; a block starts exactly where the last one ended: none twice,
 * none lost at a block's edge) */
static constexpr double EDGE = 1.0e-9;     /* (beats: rounding at an edge) */
static bool lies(double tt, double from, double to) { return tt + EDGE >= from && tt + EDGE < to; }
static int sampleOf(double beat, double ppq0, double spb, int n)
{
    return std::max(0, std::min(n - 1, (int)std::ceil((beat - ppq0) / spb - 1e-6)));
}
void Engine::rebase(double beats)
{
    if (beats > 0.0) {
        lastSwitch -= beats;
        lapped = true;
    } else
        lastSwitch = -1.0e9;
}
void Engine::collect(const Pattern &pat, double from, double to, const Span &b0)
{
    const double Mb = std::max(1, (int)pat.master) * SIXTEENTH;
    const float gSwing = swingOf(par[P_SWING]);
    long long c0 = (long long)std::floor(from / Mb) - 1, c1 = (long long)std::floor(to / Mb) + 1;
    for (int tr = 0; tr < NINST; ++tr) {
        if ((live.roll >> tr) & 1u)
            continue;                  /* (a rolled voice's own steps rest) */
        const Track &tk = pat.t[tr];
        const double d = SIXTEENTH / SCALE_SPEED[hkClamp((int)tk.scale, 0, NSCALE - 1)];
        const long long per = (long long)std::ceil(Mb / d - 1e-9);      /* its steps in a master cycle */
        /* the shuffle: the even steps late - the track's own, or the global swing, whichever is more */
        const double late = std::max((double)tk.shuffle / 7.0 * 0.5, ((double)gSwing - 0.5) * 2.0) * d;
        for (long long c = c0; c <= c1; ++c) {
            const double cs = (double)c * Mb;
            long long j0 = std::max(0LL, (long long)std::floor((from - cs) / d) - 2);
            long long j1 = std::min(per - 1, (long long)std::floor((to - cs) / d) + 1);
            for (long long j = j0; j <= j1; ++j) {
                const int idx = trackIndex(tk, j, c, tr);
                const Step &st = pat.s[tr][idx];
                if (!(st.f & S_ON))
                    continue;
                /* the odds: of the passes through the track (n/8), or a chance */
                if (st.odds >= 1 && st.odds <= 7) {
                    long long pass = (c * per + j) / std::max(1, (int)tk.len);
                    if (posModL(pass, 8) >= st.odds)
                        continue;
                } else if (st.odds >= 8) {
                    static const float CH[5] = {0.10f, 0.25f, 0.50f, 0.75f, 0.90f};
                    if (hash01(c * per + j, tr, 0x0DD5u) >= CH[st.odds - 8])
                        continue;
                }
                double base = cs + (double)j * d;
                if (j & 1)
                    base += late;
                base += st.shift / 100.0 * d;
                /* the global accent: the sixteenth this step starts on */
                long long b = (long long)std::floor((double)j * d / SIXTEENTH + 1e-6);
                bool acc = (st.f & S_ACC) || (b < pat.master && pat.gacc[b]);
                int r = hkClamp((int)st.rep, 1, 8);
                for (int k = 0; k < r; ++k) {
                    double tt = base + (double)k * d / (double)r;
                    if (!lies(tt, from, to) || nev >= MAXEV)
                        continue;
                    const int at = sampleOf(tt + b0.shift, b0.ppq0, b0.spb, b0.n);
                    Ev &e = ev[nev++];
                    e.at = (int)at;
                    e.inst = (uint8_t)tr;
                    e.h.vel = k ? 0.82f : 1.0f;
                    e.h.accent = acc && k == 0;
                    for (int q = 0; q < NLOCK; ++q)
                        e.h.lk[q] = st.lk[q];
                }
            }
        }
    }
}

int leadStep(const Pattern &p, int tr, int at, long long *jOut)
{
    const Track &tk = p.t[tr];
    const int per = std::max(1, (int)std::lround(1.0 / SCALE_SPEED[hkClamp((int)tk.scale, 0, NSCALE - 1)])), u = at % std::max(1, (int)p.master);
    if (u % per != 0)
        return -1;
    const long long j = u / per;
    if (jOut)
        *jOut = j;
    return trackIndex(tk, j, 0, tr);
}

int leadLength(const Pattern &p)
{
    for (int t = 0; t < NINST; ++t) {
        const double per = 1.0 / SCALE_SPEED[hkClamp((int)p.t[t].scale, 0, NSCALE - 1)];
        bool any = false;
        for (auto &x : p.s[t])
            any = any || (x.f & S_ON);
        if (any && (per < 0.999 || std::fabs(per - std::round(per)) > 1e-6 || p.t[t].dir == DIR_RND))
            return 0;
    }
    return swtd::leadRound(16, std::max(1, (int)p.master));
}

/* (the steps are collect()'s, one at a time: what is said there of odds, shuffle and accent holds here) */
bool Engine::hostHit(int tr, int pattern, double beats)
{
    if (tr < 0 || tr >= NINST || pattern < 0 || pattern >= NPATTERN)
        return false;
    const Pattern &pat = patterns[pattern];
    const int all = std::max(16, leadLength(pat));
    const int pos = grid.place(pattern, all, beats, [&](int k) { const int i = leadStep(pat, tr, k); return i >= 0 && (pat.s[tr][i].f & S_ON); });
    if (pos < 0)
        return false;
    active = pattern;
    const Track &tk = pat.t[tr];
    long long j = 0;
    const Step &st = pat.s[tr][leadStep(pat, tr, pos, &j)];
    const long k16 = swtd::LeadGrid::sixteenth(beats);
    const double d = SIXTEENTH / SCALE_SPEED[hkClamp((int)tk.scale, 0, NSCALE - 1)], Mb = std::max(1, (int)pat.master) * SIXTEENTH;
    const long long per = (long long)std::ceil(Mb / d - 1e-9);
    const long long c = (long long)std::floor((double)(k16 - grid.shift[pattern & 15]) * SIXTEENTH / Mb + 1e-9);
    if (st.odds >= 1 && st.odds <= 7) {
        if (posModL((c * per + j) / std::max(1, (int)tk.len), 8) >= st.odds)
            return true;
    } else if (st.odds >= 8) {
        static const float CH[5] = {0.10f, 0.25f, 0.50f, 0.75f, 0.90f};
        if (hash01(c * per + j, tr, 0x0DD5u) >= CH[st.odds - 8])
            return true;
    }
    double base = (double)k16 * SIXTEENTH + std::max(0, (int)st.shift) / 100.0 * d;    /* (early is not possible: the note is the earliest moment) */
    if (j & 1)
        base += std::max((double)tk.shuffle / 7.0 * 0.5, ((double)swingOf(par[P_SWING]) - 0.5) * 2.0) * d;
    const int b = pos % std::max(1, (int)pat.master), r = hkClamp((int)st.rep, 1, 8);
    const bool acc = (st.f & S_ACC) || pat.gacc[b];
    for (int k = 0; k < r; ++k) {
        Hit h;
        h.vel = k ? 0.82f : 1.0f;
        h.accent = acc && k == 0;
        for (int q = 0; q < NLOCK; ++q)
            h.lk[q] = st.lk[q];
        due.push(base + (double)k * d / (double)r, tr, h);
    }
    return true;
}

/* a stretch of the block: the pattern playing, and at its master end the next one (the one chosen, the song's next) */
void Engine::sequence(double from, double to, const Span &b)
{
    const Pattern &cur = patterns[active];
    const double mb = std::max(1, (int)cur.master) * SIXTEENTH;
    const double B = std::ceil((from - EDGE) / mb) * mb;      /* the pattern's next end */
    const bool song = live.songOn && live.songLen > 0;
    int want = song ? -1 : stepOf(P_PATTERN, par[P_PATTERN]);
    bool boundary = lies(B, from, to) && std::fabs(B - lastSwitch) > 1e-6 && (B > 0.0 || lapped);
    if (boundary && song) {
        lastSwitch = B;
        collect(cur, from, B, b);
        if (++songCount >= hkClamp(live.songRep[songPos], 1, 9)) {
            songCount = 0;
            if (songPos + 1 >= live.songLen && live.songStop)
                songEnded.store(true);
            songPos = (songPos + 1) % live.songLen;
            active = hkClamp(live.songPat[songPos], 0, NPATTERN - 1);
        }
        collect(patterns[active], B, to, b);
    } else if (boundary && want != active) {
        lastSwitch = B;
        collect(cur, from, B, b);
        active = want;
        collect(patterns[active], B, to, b);
    } else {
        if (boundary)
            lastSwitch = B;
        collect(cur, from, to, b);
    }
}

bool Engine::record(int inst, const Hit &h, double ppq, bool quantize)
{
    if (!running || inst < 0 || inst >= NINST)
        return false;
    Pattern &pat = patterns[active];
    const Track &tk = pat.t[inst];
    const double Mb = std::max(1, (int)pat.master) * SIXTEENTH;
    const double d = SIXTEENTH / SCALE_SPEED[hkClamp((int)tk.scale, 0, NSCALE - 1)];
    const long long c = (long long)std::floor(ppq / Mb);
    const double x = (ppq - (double)c * Mb) / d;
    long long j = (long long)std::floor(x + 0.5);
    const long long per = (long long)std::ceil(Mb / d - 1e-9);
    long long jj = j >= per ? 0 : j;
    Step &st = pat.s[inst][trackIndex(tk, jj, j >= per ? c + 1 : c, inst)];
    st.f = (uint8_t)(S_ON | (h.accent ? S_ACC : 0));
    st.rep = 1;
    st.odds = 0;
    st.shift = quantize ? 0 : (int8_t)hkClamp((int)std::lround((x - (double)j) * 100.0), -50, 50);
    return true;
}

namespace
{
const int GLIDED[] = {P_BD1_LEVEL, P_BD2_LEVEL, P_MA_LEVEL, P_MA_NLEVEL, P_SD_LEVEL, P_CP_LEVEL, P_RS_LEVEL, P_CH_LEVEL,
                      P_OH_LEVEL, P_CR_LEVEL, P_RD_LEVEL, P_DRIVE, P_DRIVE_BLEND, P_CO_GAIN, P_CO_BLEND};
bool glided(int p)
{
    for (int g : GLIDED)
        if (g == p)
            return true;
    return false;
}
} // namespace

void Engine::renderOne(float &outL, float &outR)
{
    for (int g : GLIDED)
        ps[g] += (par[g] - ps[g]) * glide;
    const float *par = ps;   /* (from here on: the glided view) */
    float y[NINST];
    /* each voice hears the knobs with its last hit's locks over them */
    float keep[NLOCK];
#define HK_LOCKED(inst, expr) \
    if (anyLock(inst)) { lockOn(ps, inst, keep); expr; lockOff(ps, inst, keep); } else { expr; }
    HK_LOCKED(I_BD1, y[I_BD1] = bd1.tick(par))
    HK_LOCKED(I_BD2, y[I_BD2] = bd2.tick(par))
    HK_LOCKED(I_MACH, y[I_MACH] = mach.tick(par))
    HK_LOCKED(I_SD, y[I_SD] = sd.tick(par))
    HK_LOCKED(I_CP, y[I_CP] = cp.tick(par))
    HK_LOCKED(I_RS, y[I_RS] = rs.tick(par))
    HK_LOCKED(lastHat, hats.tick(par, y[I_CH], y[I_OH]))
    HK_LOCKED(I_CR, y[I_CR] = crash.tick(par))
    HK_LOCKED(I_RD, y[I_RD] = ride.tick(par))
#undef HK_LOCKED
    /* the stereo picture: each voice's PAN (by default the drums in the middle, the metal a little apart) */
    float PAN[NINST];
    for (int i = 0; i < NINST; ++i)
        PAN[i] = par[P_PAN0 + i] * 2.0f - 1.0f;
    float l = 0.0f, r = 0.0f;
    for (int i = 0; i < NINST; ++i) {
        float v = y[i] * 0.6f;         /* the mix's headroom */
        if (sep[i] != nullptr) {       /* (OUTS: the drum on its own output, dry, VOLUME with it; SPLIT: only there) */
            float a = std::fabs(v * gainSm);
            sep[i][sepPos] = a > 0.7f ? std::copysign(0.7f + 0.3f * std::tanh((a - 0.7f) / 0.3f), v) : v * gainSm;
            if (sepOnly) {
                float m = std::fabs(v);
                lvl[i] = m > lvl[i] ? m : lvl[i] * 0.9997f;
                continue;
            }
        }
        l += v * (1.0f - PAN[i]);
        r += v * (1.0f + PAN[i]);
        float a = std::fabs(v);
        lvl[i] = a > lvl[i] ? a : lvl[i] * 0.9997f;
    }
    /* the analog summing bus: a little saturation of its own (the left and right op-amps never quite the same) and
     * its top end rolled off softly */
    l = busL.lp(warm(l * 0.7f, 0.04f) * (1.0f / 0.7f));
    r = busR.lp(warm(r * 0.7f, 0.05f) * (1.0f / 0.7f));
    comp.set(par[P_CO_THRESH], par[P_CO_RATIO], stepOf(P_CO_RESP, par[P_CO_RESP]), par[P_CO_GAIN], par[P_CO_BLEND]);
    comp.tick(l, r);
    drive.set(par[P_DRIVE], par[P_DRIVE_BLEND]);
    drive.tick(l, r);
    /* the DJ filter: a resonant low pass sweeping down from the top as it turns left, a high pass sweeping up from
     * the bottom as it turns right; around the middle, untouched */
    djSm += (par[P_DJ_FILTER] - djSm) * 0.0015f;
    {
        const float d = (djSm - 0.5f) * 2.0f;                       /* -1 .. +1 */
        const float a = std::fabs(d);
        if (a > 0.015f) {
            const float t = std::min(1.0f, (a - 0.015f) / 0.985f);
            const bool lowPass = d < 0.0f;
            const float fc = lowPass ? 20000.0f * std::pow(70.0f / 20000.0f, t) : 18.0f * std::pow(7000.0f / 18.0f, t);
            const float q = 0.8f + 0.9f * std::sqrt(t);
            djL.set(fc, q, sr);
            djR.set(fc, q, sr);
            djL.tick(l);
            djR.tick(r);
            const float fl = lowPass ? djL.lp : djL.hp, fr = lowPass ? djR.lp : djR.hp;
            const float mix = std::min(1.0f, (a - 0.015f) / 0.05f);   /* (eased in: no jump at the middle) */
            l += (fl - l) * mix;
            r += (fr - r) * mix;
        } else {
            djL.tick(l);
            djR.tick(r);
        }
    }
    l = dcL.tick(l);
    r = dcR.tick(r);
    float gt = par[P_VOLUME] * par[P_VOLUME] * 2.0f;
    gainSm += (gt - gainSm) * 0.002f;
    /* the output stage: clean up to 0.7, then a soft knee to 1.0 (never a hard clip) */
    auto stage = [](float v) {
        float a = std::fabs(v);
        return a > 0.7f ? std::copysign(0.7f + 0.3f * std::tanh((a - 0.7f) / 0.3f), v) : v;
    };
    outL = stage(l * gainSm);
    outR = stage(r * gainSm);
}

void Engine::process(float *L, float *R, int n, const Transport &t)
{
    for (int i = 0; i < NPARAM; ++i)   /* (the rest as they are; the glided ones move in renderOne) */
        if (!glided(i))
            ps[i] = par[i];
    nev = 0;
    running = t.playing && t.bpm > 1.0;
    if (running) {
        const double ppq0 = t.ppq, end = std::isnan(t.end) ? ppq0 + t.bpm / 60.0 / sr * n : t.end;
        const double spb = std::max(1.0e-12, (end - ppq0) / std::max(1, n));      /* quarter notes per sample */
        const bool song = live.songOn && live.songLen > 0;
        if (!wasPlaying) {
            /* the start: the chosen pattern (the song's first part), at once */
            songPos = 0;
            songCount = 0;
            lapped = false;
            songEnded.store(false);
            if (!led)                /* (led: the first note has said which) */
                active = song ? hkClamp(live.songPat[0], 0, NPATTERN - 1) : stepOf(P_PATTERN, par[P_PATTERN]);
            lastSwitch = std::floor(ppq0 / SIXTEENTH + 1e-9) * SIXTEENTH;
        }
        if (led)
            due.take(end, [&](double at, int inst, const Hit &h) {
                if (nev < MAXEV && !((live.roll >> inst) & 1u))
                    ev[nev++] = {sampleOf(std::max(at, ppq0), ppq0, spb, n), (uint8_t)inst, h};
            }, 7.0);                 /* (a step at 1/8 speed lasts two beats) */
        else
            sequence(ppq0, end, {ppq0, spb, 0.0, n});
        /* ROLL: the rolled voices on its grid */
        if (live.roll) {
            const double rb = live.rollBeats;
            long long q0 = (long long)std::floor(ppq0 / rb) - 1, q1 = (long long)std::floor(end / rb) + 1;
            for (long long q = q0; q <= q1; ++q) {
                if (!lies((double)q * rb, ppq0, end))
                    continue;
                const int at = sampleOf((double)q * rb, ppq0, spb, n);
                for (int i = 0; i < NINST && nev < MAXEV; ++i)
                    if ((live.roll >> i) & 1u) {
                        Ev &e1 = ev[nev++];
                        e1.at = (int)at;
                        e1.inst = (uint8_t)i;
                        e1.h = Hit();
                        e1.h.vel = 0.85f;
                        if (live.rec && rb >= SIXTEENTH - 1e-9)
                            record(i, e1.h, (double)q * rb, true);
                    }
            }
        }
        posNow = ppq0;
        const Pattern &pat = patterns[active];
        const double Mb = std::max(1, (int)pat.master) * SIXTEENTH;
        const double here = led ? ppq0 - grid.shift[active & 15] * SIXTEENTH : ppq0;      /* (the host's clip may have been moved) */
        const long long c = (long long)std::floor(here / Mb + 1e-9);
        const double u = here - (double)c * Mb;
        masterNow.store((int)std::floor(u / SIXTEENTH + 1e-9));
        for (int tr = 0; tr < NINST; ++tr) {
            const double d = SIXTEENTH / SCALE_SPEED[hkClamp((int)pat.t[tr].scale, 0, NSCALE - 1)];
            stepNow[tr].store(trackIndex(pat.t[tr], (long long)std::floor(u / d + 1e-9), c, tr));
        }
    } else {
        for (auto &s : stepNow)
            s.store(-1);
        masterNow.store(-1);
        /* ROLL with the sequencer stopped: on its own clock, at the tempo */
        if (live.roll && t.bpm > 1.0) {
            if (!lastRoll)
                rollCtr = 0.0;
            const double every = live.rollBeats * 60.0 / t.bpm * sr;
            for (int s = 0; s < n; ++s) {
                if (rollCtr <= 0.0) {
                    for (int i = 0; i < NINST && nev < MAXEV; ++i)
                        if ((live.roll >> i) & 1u) {
                            Ev &e1 = ev[nev++];
                            e1.at = s;
                            e1.inst = (uint8_t)i;
                            e1.h = Hit();
                            e1.h.vel = 0.85f;
                        }
                    rollCtr += every;
                }
                rollCtr -= 1.0;
            }
        }
    }
    lastRoll = live.roll;
    if (!t.playing || !led)
        due.clear();
    wasPlaying = t.playing;

    /* the events in time order (an insertion sort: few) */
    for (int i = 1; i < nev; ++i) {
        Ev e = ev[i];
        int j = i - 1;
        while (j >= 0 && ev[j].at > e.at) {
            ev[j + 1] = ev[j];
            --j;
        }
        ev[j + 1] = e;
    }
    int e = 0;
    for (int s = 0; s < n; ++s) {
        while (e < nev && ev[e].at <= s) {
            play(ev[e].inst, ev[e].h);
            fired[ev[e].inst].fetch_add(1);
            if (log)
                log->push_back({logPos + s, ev[e].inst, ev[e].h});
            ++e;
        }
        float l, r;
        sepPos = sepAt + s;
        renderOne(l, r);
        if (R) {
            L[s] = l;
            R[s] = r;
        } else
            L[s] = 0.5f * (l + r);
    }
    for (int i = 0; i < NINST; ++i)
        meter[i].store(lvl[i]);
    reduction.store(comp.reductionDb());
    logPos += n;
}
} // namespace hk
