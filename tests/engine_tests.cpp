/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* HEXENKESSEL's engine tests, without JUCE: every voice (plain and accented, the switches in every position) at three
 * rates - it sounds, it stays in range, it ends; the kicks in tune; the hats' modes; the sequencer - its hits on
 * time, ratchets, odds, directions, scales, the master length, the shuffle, the pattern change at the end, the song
 * with its repeats, a host loop jumping back - the master section, and the same sound at any buffer size. */
#include "Engine.h"
#include "../src/HostClock.h"
#include <string>
#include <algorithm>
#include "Presets.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <memory>

using namespace hk;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FAIL %s:%d: ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static std::vector<float> renderHit(float sr, int inst, Hit h, float seconds, Engine &e, const std::vector<std::pair<int, float>> &set = {})
{
    e.prepare(sr);
    for (auto &s : set)
        e.setParam(s.first, s.second);
    e.reset();
    e.play(inst, h);
    int n = (int)(sr * seconds);
    std::vector<float> out((size_t)n);
    Transport t;
    for (int i = 0; i < n; i += 256)
        e.process(out.data() + i, nullptr, std::min(256, n - i), t);
    return out;
}

static float zcFreq(const std::vector<float> &x, float sr, int from, int to)
{
    int c = 0, first = -1, last = -1;
    for (int i = from + 1; i < to; ++i)
        if (x[(size_t)i - 1] < 0 && x[(size_t)i] >= 0) {
            if (first < 0) first = i;
            last = i;
            ++c;
        }
    return c > 1 ? (c - 1) * sr / (float)(last - first) : 0.0f;
}

struct Stats {
    float peak = 0, tail = 0;
    bool finite = true;
};
static Stats stats(const std::vector<float> &x, float sr)
{
    Stats s;
    for (size_t i = 0; i < x.size(); ++i) {
        if (!std::isfinite(x[i])) s.finite = false;
        s.peak = std::max(s.peak, std::fabs(x[i]));
        if (i > x.size() - (size_t)(sr * 0.2f)) s.tail = std::max(s.tail, std::fabs(x[i]));
    }
    return s;
}

/* a hit counter: the voices' starts, by watching a muted render's events (the engine's stepNow is for the panel);
 * here: count the onsets of a single voice in silence around it */
static int countOnsets(const std::vector<float> &x, float thr, int gap)
{
    int c = 0, quiet = gap;
    for (size_t i = 0; i < x.size(); ++i) {
        float a = std::fabs(x[i]);
        if (a > thr && quiet >= gap) ++c, quiet = 0;
        if (a > thr) quiet = 0; else ++quiet;
    }
    return c;
}

static std::vector<float> renderSeq(Engine &e, double bpm, double beats, int block, float sr = 48000.0f)
{
    int n = (int)(beats * 60.0 / bpm * sr);
    std::vector<float> out((size_t)n);
    Transport t;
    t.playing = true;
    t.bpm = bpm;
    for (int i = 0; i < n; i += block) {
        int m = std::min(block, n - i);
        t.ppq = (double)i * bpm / 60.0 / sr;
        e.process(out.data() + i, nullptr, m, t);
    }
    return out;
}

/* a pattern with one voice only (the rimshot, short: its onsets countable) */
static Pattern onlyRim(const char *txt)
{
    Pattern p;
    p.setTrack(I_RS, txt);
    for (int t = 0; t < NINST; ++t)
        if (t != I_RS) p.t[t].len = 16;
    return p;
}

int main()
{
    auto e = std::make_unique<Engine>();
    const float rates[] = {44100.0f, 48000.0f, 96000.0f};

    /* PAN: a snare panned hard left plays only on the left, hard right only on the right; the defaults keep the
     * stereo picture the machine always had (the snare in the middle) */
    for (float pan : {0.0f, 0.5f, 1.0f}) {
        e->prepare(48000.0f);
        e->setParam(P_PAN0 + I_SD, pan);
        e->reset();
        e->play(I_SD, Hit{});
        const int n = 48000 / 2;
        std::vector<float> L((size_t)n), R((size_t)n);
        Transport t;
        for (int i = 0; i < n; i += 256)
            e->process(L.data() + i, R.data() + i, std::min(256, n - i), t);
        float el = 0.0f, er = 0.0f;
        for (int i = 0; i < n; ++i) {
            el += L[i] * L[i];
            er += R[i] * R[i];
        }
        if (pan == 0.0f)
            CHECK(el > 0.0f && er < el * 1e-4f, "snare panned left: left %g right %g", el, er);
        else if (pan == 1.0f)
            CHECK(er > 0.0f && el < er * 1e-4f, "snare panned right: left %g right %g", el, er);
        else
            CHECK(std::fabs(el - er) < 0.05f * (el + er), "snare in the middle: left %g right %g", el, er);
    }
    CHECK(std::fabs(PARAMS[P_PAN0 + I_SD].def - 0.5f) < 1e-6f && std::fabs(PARAMS[P_PAN0 + I_RD].def - 0.65f) < 1e-6f, "the pans' defaults");

    /* every voice, at every rate, plain and accented: sounds, in range, ends */
    for (float sr : rates)
        for (int i = 0; i < NINST; ++i)
            for (int v = 0; v < 2; ++v) {
                Hit h;
                h.accent = v == 1;
                float secs = (i == I_CR || i == I_RD) ? 7.0f : 4.0f;
                auto x = renderHit(sr, i, h, secs, *e);
                Stats s = stats(x, sr);
                CHECK(s.finite, "%s @%g: not finite", INST_NAME[i], sr);
                CHECK(s.peak > 0.02f, "%s @%g: silent (peak %g)", INST_NAME[i], sr, s.peak);
                CHECK(s.peak <= 1.0f, "%s @%g: too loud (%g)", INST_NAME[i], sr, s.peak);
                CHECK(s.tail < 0.01f, "%s @%g: does not end (%g)", INST_NAME[i], sr, s.tail);
            }

    /* every switch position of every voice sounds and stays in range */
    {
        const int sw[] = {P_BD1_WAVE, P_SD_FMODE, P_SD_RES, P_CP_REV, P_CP_FILT, P_RS_MODE, P_RS_FILT, P_HH_FILT, P_HH_MODE, P_CY_SELECT, P_RD_LOOP};
        const int inst[] = {I_BD1, I_SD, I_SD, I_CP, I_CP, I_RS, I_RS, I_OH, I_OH, I_CR, I_RD};
        for (int k = 0; k < (int)(sizeof(sw) / sizeof(sw[0])); ++k)
            for (int s = 0; s < PARAMS[sw[k]].steps; ++s) {
                auto x = renderHit(48000.0f, inst[k], Hit(), 3.0f, *e, {{sw[k], valueOf(sw[k], s)}});
                Stats st = stats(x, 48000.0f);
                CHECK(st.finite && st.peak > 0.01f && st.peak <= 1.0f, "%s = %d: peak %g", PARAMS[sw[k]].name, s, st.peak);
            }
    }
    /* extremes of every knob: every voice at all knobs 0 and all knobs 1 stays finite and in range */
    for (int ext = 0; ext < 2; ++ext)
        for (int i = 0; i < NINST; ++i) {
            std::vector<std::pair<int, float>> set;
            for (int p = 0; p < P_ACCENT; ++p)
                if (PARAMS[p].kind == K_PCT || PARAMS[p].kind == K_BIPOLAR)
                    set.push_back({p, ext ? 1.0f : 0.0f});
            for (int p : {P_BD1_LEVEL, P_BD2_LEVEL, P_MA_LEVEL, P_SD_LEVEL, P_CP_LEVEL, P_RS_LEVEL, P_OH_LEVEL, P_CH_LEVEL, P_CR_LEVEL, P_RD_LEVEL})
                set.push_back({p, 1.0f});
            set.push_back({P_CO_BLEND, 0.0f});
            set.push_back({P_DRIVE_BLEND, 0.0f});
            Hit h;
            h.accent = true;
            auto x = renderHit(48000.0f, i, h, 2.0f, *e, set);
            Stats st = stats(x, 48000.0f);
            CHECK(st.finite && st.peak <= 1.0f, "%s at all %d: peak %g", INST_NAME[i], ext, st.peak);
        }

    /* the kicks in tune: BD1 (sine, no pitch envelope) and BD2 near their knob's frequency */
    {
        auto x = renderHit(48000.0f, I_BD1, Hit(), 1.0f, *e, {{P_BD1_PAMT, 0.0f}, {P_BD1_CLICK, 0.0f}, {P_BD1_SUB, 0.0f}, {P_BD1_PITCH, 0.5f}, {P_BD1_DECAY, 0.8f}});
        float f = zcFreq(x, 48000.0f, 4800, 30000), want = 25.0f * std::sqrt(160.0f / 25.0f);
        CHECK(std::fabs(f / want - 1.0f) < 0.04f, "BD1 at %g Hz, wants %g", f, want);
        auto y = renderHit(48000.0f, I_BD2, Hit(), 1.0f, *e, {{P_BD2_PITCH, 0.5f}, {P_BD2_DECAY, 0.8f}, {P_BD2_TONE, 0.0f}});
        float f2 = zcFreq(y, 48000.0f, 4800, 30000), want2 = 30.0f * std::sqrt(5.0f);
        CHECK(std::fabs(f2 / want2 - 1.0f) < 0.04f, "BD2 at %g Hz, wants %g", f2, want2);
    }

    /* the hats: EXCLUSIVE - a closed hat cuts the open one; INDEPENDENT - it rings on */
    for (int mode = 0; mode < 3; ++mode) {
        e->prepare(48000.0f);
        e->setParam(P_HH_MODE, valueOf(P_HH_MODE, mode));
        e->setParam(P_HH_DECAY, 1.0f);
        e->setParam(P_CH_LEVEL, 0.0f);
        e->play(I_OH, Hit());
        std::vector<float> x(48000);
        Transport t;
        e->process(x.data(), nullptr, 4800, t);
        e->play(I_CH, Hit());
        e->process(x.data() + 4800, nullptr, 48000 - 4800, t);
        float later = 0;
        for (int i = 14400; i < 19200; ++i) later = std::max(later, std::fabs(x[(size_t)i]));
        if (mode == HHM_INDEP)
            CHECK(later > 0.02f, "INDEPENDENT: the open hat was choked (%g)", later);
        else
            CHECK(later < 0.01f, "mode %d: the open hat rings on (%g)", mode, later);
    }

    /* the sequencer: a rimshot on every step at 120 BPM: 16 hits in a bar, at any block size, sample-exact */
    {
        std::vector<float> ref;
        for (int block : {32, 256, 1000, 4096}) {
            e->prepare(48000.0f);
            e->setParam(P_RS_MDECAY, 0.0f);
            e->patterns[0] = onlyRim("xxxxxxxxxxxxxxxx");
            auto x = renderSeq(*e, 120.0, 4.0, block);
            int c = countOnsets(x, 0.02f, 600);
            CHECK(c == 16, "every step, block %d: %d hits", block, c);
            if (ref.empty())
                ref = x;
            else {
                float d = 0;
                for (size_t i = 0; i < x.size(); ++i) d = std::max(d, std::fabs(x[i] - ref[i]));
                CHECK(d < 1e-5f, "block %d sounds different (%g)", block, d);
            }
        }
    }
    /* ratchets: one step with 4 */
    {
        e->prepare(48000.0f);
        e->setParam(P_RS_PITCH, 0.9f);
        e->patterns[0] = onlyRim("4...............");
        auto x = renderSeq(*e, 60.0, 4.0, 512);
        int c = countOnsets(x, 0.02f, 300);
        CHECK(c == 4, "ratchet 4: %d hits", c);
    }
    /* odds 2/8: of 8 passes, 2 play */
    {
        e->prepare(48000.0f);
        Pattern p = onlyRim("x");
        p.t[I_RS].len = 1;
        p.s[I_RS][0].odds = 2;
        p.master = 1;
        e->patterns[0] = p;
        auto x = renderSeq(*e, 60.0, 0.25 * 8, 512);
        int c = countOnsets(x, 0.02f, 600);
        CHECK(c == 2, "odds 2/8: %d of 8", c);
    }
    /* the scale: 2 - twice as many steps in the same time; 1/2 - half */
    {
        for (int sc : {2, 6}) {
            e->prepare(48000.0f);
            Pattern p = onlyRim("x...");
            p.t[I_RS].scale = (uint8_t)sc;
            e->patterns[0] = p;
            auto x = renderSeq(*e, 120.0, 4.0, 512);
            int c = countOnsets(x, 0.02f, 600), want = sc == 6 ? 8 : 2;
            CHECK(c == want, "scale %s: %d hits, wants %d", SCALE_NAME[sc], c, want);
        }
    }
    /* the master length: 12 sixteenths - a 16-step track starts again after 12, its first step every 3 beats */
    {
        e->prepare(48000.0f);
        Pattern p = onlyRim("x...............");
        p.master = 12;
        e->patterns[0] = p;
        auto x = renderSeq(*e, 120.0, 12.0, 512);
        int c = countOnsets(x, 0.02f, 600);
        CHECK(c == 4, "master 12: %d hits in 12 beats, wants 4", c);
    }
    /* directions: BWD and PP visit the steps in their order (the rim's step 3 alone: where does it come?) */
    {
        Track t;
        t.len = 4;
        t.dir = DIR_BWD;
        CHECK(trackIndex(t, 0, 0, 0) == 3 && trackIndex(t, 3, 0, 0) == 0, "BWD");
        t.dir = DIR_PP;
        int seq[] = {0, 1, 2, 3, 2, 1, 0, 1};
        for (int j = 0; j < 8; ++j) CHECK(trackIndex(t, j, 0, 0) == seq[j], "PP %d", j);
        t.dir = DIR_PP2;
        int seq2[] = {0, 1, 2, 3, 3, 2, 1, 0, 0};
        for (int j = 0; j < 9; ++j) CHECK(trackIndex(t, j, 0, 0) == seq2[j], "PP2 %d", j);
        t.dir = DIR_RND;
        for (int j = 0; j < 50; ++j) { int k = trackIndex(t, j, 3, 2); CHECK(k >= 0 && k < 4, "RND %d", k); }
    }
    /* the pattern change waits for the end of the playing one; the song plays each part its repeats */
    {
        e->prepare(48000.0f);
        e->patterns[0] = onlyRim("x...............");
        e->patterns[1] = onlyRim("x.......x.......");
        e->live.songOn = true;
        e->live.songLen = 2;
        e->live.songPat[0] = 0, e->live.songRep[0] = 2;
        e->live.songPat[1] = 1, e->live.songRep[1] = 1;
        auto x = renderSeq(*e, 120.0, 16.0, 700);
        int c = countOnsets(x, 0.02f, 600);
        CHECK(c == 1 + 1 + 2 + 1, "song: %d hits, wants 5", c);
        e->live = Live();
    }
    /* a host loop: the second bar, from rest, sounds as the first did */
    {
        auto bar = [&](double ppq0) {
            e->prepare(48000.0f);
            loadFactoryPatterns(e->patterns);
            Transport t;
            t.playing = true;
            t.bpm = 128.0;
            std::vector<float> x((size_t)(4.0 * 60.0 / 128.0 * 48000.0));
            for (size_t i = 0; i < x.size(); i += 512) {
                int m = (int)std::min<size_t>(512, x.size() - i);
                t.ppq = ppq0 + (double)i * 128.0 / 60.0 / 48000.0;
                e->process(x.data() + i, nullptr, m, t);
            }
            return x;
        };
        auto a = bar(0.0), b = bar(4.0);
        float d = 0, pk = 0;
        for (size_t i = 0; i < a.size(); ++i) d = std::max(d, std::fabs(a[i] - b[i])), pk = std::max(pk, std::fabs(a[i]));
        CHECK(pk > 0.1f && d < 1e-4f, "the second bar differs (%g, peak %g)", d, pk);
    }
    /* every factory pattern plays, in range, with the master section pushed hard */
    {
        Pattern f[NPATTERN];
        loadFactoryPatterns(f);
        for (int i = 0; i < 16; ++i) {
            e->prepare(48000.0f);
            loadFactoryPatterns(e->patterns);
            e->setParam(P_PATTERN, valueOf(P_PATTERN, i));
            e->setParam(P_CO_BLEND, 1.0f);
            e->setParam(P_CO_GAIN, 0.6f);
            e->setParam(P_CO_THRESH, 0.3f);
            e->setParam(P_DRIVE_BLEND, 1.0f);
            e->setParam(P_DRIVE, 1.0f);
            e->setParam(P_VOLUME, 1.0f);
            auto x = renderSeq(*e, 132.0, 8.0, 333);
            Stats s = stats(x, 48000.0f);
            CHECK(s.finite && s.peak > 0.1f && s.peak <= 1.0f, "pattern %s: peak %g", f[i].name, s.peak);
        }
    }
    /* clicks: every knob jumped while drums ring (each one up and down from its default). Measured as the hiss
       of the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of the loudest window before or after) - a click stands out */
    {
        std::vector<float> cl(8000), cr(8000);
        float worst = 0.0f;
        std::string worstWhat;
        for (int p = 0; p < NPARAM; ++p) {
            if (PARAMS[p].steps != 0)
                continue;
            for (int dir = 0; dir < 2; ++dir) {
                const float def = PARAMS[p].def, to = dir ? (def > 0.5f ? 0.0f : 1.0f) : (def > 0.5f ? 0.2f : 0.8f);
                auto en = std::make_unique<Engine>();
                en->prepare(48000.0f);
                Transport tr;
                int at = 0;
                auto go = [&](int n) { for (int k = 0; k < n; k += 64) { int m = std::min(64, n - k); en->process(cl.data() + at, cr.data() + at, m, tr); at += m; } };
                go(1000);
                at = 0;
                (en->play(0, Hit()), en->play(3, Hit()));
                go(3008);
                at = 0;
                go(1792);
                en->setParam(p, to);
                go(4800);
                const int W = 64;
                auto hf = [&](int w) { double s = 0; for (int i = std::max(2, w * W); i < (w + 1) * W; ++i) { float a = cl[i] - 2 * cl[i - 1] + cl[i - 2], b = cr[i] - 2 * cr[i - 1] + cr[i - 2]; s += a * a + b * b; } return s; };
                std::vector<double> bef, aft;
                for (int q = 0; q < 28; ++q) bef.push_back(hf(q));
                double burst = 0;
                for (int q = 28; q < 40; ++q) burst = std::max(burst, hf(q));
                for (int q = 50; q < 88; ++q) aft.push_back(hf(q));
                std::sort(bef.begin(), bef.end());
                std::sort(aft.begin(), aft.end());
                double usual = std::max({bef[bef.size() / 2], aft[aft.size() / 2], bef.back() / 4, aft.back() / 4}) + 1e-9;
                float ratio = (float)(burst / usual);
                bool finite = true;
                for (int i = 0; i < 6592; ++i) finite = finite && std::isfinite(cl[i]) && std::isfinite(cr[i]);
                CHECK(finite, "click test: %s gives NaN", PARAMS[p].name);
                if (ratio > worst) { worst = ratio; worstWhat = PARAMS[p].name; worstWhat += dir ? " (all the way)" : ""; }
            }
        }
        std::printf("clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat.c_str(), worst);
        CHECK(worst < 25.0f, "a click: %s, %.1f x the sound's usual hiss", worstWhat.c_str(), worst);
    }
    /* OUTS: the snare on its own output - SPLIT: there and not in the main mix; MIX (no own output): in the main mix */
    for (int split = 0; split < 2; ++split) {
        auto x = std::make_unique<Engine>();
        x->prepare(48000.0f);
        for (int p = 0; p < NPARAM; ++p) x->setParam(p, PARAMS[p].def);
        x->reset();
        Hit h;
        h.vel = 1.0f;
        x->play(I_SD, h);
        const int n = 24000;
        std::vector<float> L((size_t)n), R((size_t)n), own((size_t)n);
        Transport t;
        for (int at = 0; at < n; at += 256) {
            int k = std::min(256, n - at);
            x->sep[I_SD] = split ? own.data() : nullptr;
            x->sepOnly = split != 0;
            x->sepAt = at;
            x->process(L.data() + at, R.data() + at, k, t);
        }
        double main = 0, o = 0;
        for (int s = 0; s < n; ++s) { main += (double)L[(size_t)s] * L[(size_t)s]; o += (double)own[(size_t)s] * own[(size_t)s]; }
        if (split) CHECK(o > 1.0 && main < o * 1e-4, "OUTS SPLIT: the snare on its own output %.3f, in the main mix %.6f", o, main);
        else CHECK(main > 1.0 && o == 0.0, "OUTS MIX: the snare in the main mix %.3f, its own output %.6f", main, o);
    }
    /* parameter locks (STUDIO): a step's pitch lock plays the kick higher, its decay lock shorter; the next hit
       without locks sounds as the knob again; every voice's locks stay finite */
    {
        auto e = std::make_unique<Engine>();
        std::vector<std::pair<int, float>> set = {{P_BD1_PAMT, 0.0f}, {P_BD1_CLICK, 0.0f}, {P_BD1_SUB, 0.0f}, {P_BD1_PITCH, 0.3f}, {P_BD1_DECAY, 0.8f}};
        auto plain = renderHit(48000.0f, I_BD1, Hit(), 1.0f, *e, set);
        Hit hp;
        hp.lk[0] = lockByte(0.8f);
        auto high = renderHit(48000.0f, I_BD1, hp, 1.0f, *e, set);
        float f0 = zcFreq(plain, 48000.0f, 4800, 19200), f1 = zcFreq(high, 48000.0f, 4800, 19200);
        CHECK(f1 > f0 * 1.3f, "pitch lock: kick %g Hz, locked %g Hz", f0, f1);
        Hit hd;
        hd.lk[1] = lockByte(0.05f);   /* BD1's DECAY */
        auto shrt = renderHit(48000.0f, I_BD1, hd, 1.0f, *e, set);
        double ep = 0, es = 0;
        for (int i = 24000; i < 48000; ++i) { ep += (double)plain[(size_t)i] * plain[(size_t)i]; es += (double)shrt[(size_t)i] * shrt[(size_t)i]; }
        CHECK(es < ep * 0.05, "decay lock: tail %g, locked %g", ep, es);
        CHECK(std::fabs(e->param(P_BD1_PITCH) - 0.3f) < 1e-6f && std::fabs(e->param(P_BD1_DECAY) - 0.8f) < 1e-6f, "locks leave the knobs alone");
        /* a locked hit, then a plain one: the plain one as the knob */
        e->prepare(48000.0f);
        for (auto &q : set) e->setParam(q.first, q.second);
        e->reset();
        e->play(I_BD1, hp);
        std::vector<float> tmp(24000);
        Transport tt;
        for (int i = 0; i < 24000; i += 256) e->process(tmp.data() + i, nullptr, std::min(256, 24000 - i), tt);
        e->play(I_BD1, Hit());
        std::vector<float> after(48000);
        for (int i = 0; i < 48000; i += 256) e->process(after.data() + i, nullptr, std::min(256, 48000 - i), tt);
        float fa = zcFreq(after, 48000.0f, 4800, 19200);
        CHECK(std::fabs(fa - f0) < f0 * 0.05f, "after a locked hit, a plain one: %g Hz (the knob %g Hz)", fa, f0);
        for (int i = 0; i < NINST; ++i)
            for (float v : {0.0f, 1.0f}) {
                Hit h;
                for (int k = 0; k < NLOCK; ++k) h.lk[k] = LOCK_PARAM[i][k] >= 0 ? lockByte(v) : 0;
                auto x = renderHit(48000.0f, i, h, 0.5f, *e);
                bool fin = true;
                for (float q : x) fin = fin && std::isfinite(q) && std::fabs(q) < 4.0f;
                CHECK(fin, "%s locked at %g: not finite", INST_NAME[i], v);
            }
        /* a lock in a pattern reaches its hit */
        Pattern pat;
        pat.setTrack(I_BD1, "x...");
        pat.s[I_BD1][0].lk[0] = lockByte(0.9f);
        CHECK(!Pattern().empty() == false && !pat.empty(), "a pattern with a lock is not empty");
    }
    CHECK(INST_GM[I_BD1] == 36 && INST_GM[I_SD] == 38 && INST_GM[I_CH] == 42 && INST_GM[I_OH] == 46, "the GM drum map");

    /* THE CLOCK (src/HostClock.h) with the engine: a DAW's position as it is really told - rounded to ticks, jittering -
     * and a one-bar loop going round inside a block: every step once, a song goes on */
    for (int host = 0; host < 3; ++host)
        for (int blk : {64, 441, 1024})
            for (double bpm : {120.0, 133.7})
                for (int mode = 0; mode < 2; ++mode) {
                    auto ep = std::make_unique<Engine>();
                    Engine &e = *ep;
                    e.prepare(48000.0f);
                    for (int p = 0; p < NPARAM; ++p)
                        e.setParam(p, PARAMS[p].def);
                    for (int s = 0; s < 16; s += mode ? 4 : 1)
                        e.patterns[0].s[0][s].f = e.patterns[1].s[1][s].f = S_ON;
                    e.live.songOn = mode == 1, e.live.songLen = 2;
                    e.live.songPat[0] = 0, e.live.songPat[1] = 1, e.live.songRep[0] = e.live.songRep[1] = 1;
                    HostClock clk;
                    std::vector<float> l((size_t)blk), r((size_t)blk);
                    double at = 0.0, all = 0.0;
                    uint32_t rnd = 1;
                    const double len = bpm / 60.0 * blk / 48000.0;
                    while (all < 63.6) {
                        rnd = rnd * 1664525u + 1013904223u;
                        const double told = host == 0 ? std::round(at * 960.0) / 960.0 : host == 1 ? std::max(0.0, at + ((rnd >> 8) / 16777216.0 - 0.5) * 0.002) : at;
                        clk.block(true, told, len, blk / 2400.0);
                        if (clk.jumped)
                            e.rebase(clk.lap);
                        Transport t;
                        t.playing = true, t.bpm = bpm, t.ppq = clk.from, t.end = clk.to;
                        e.process(l.data(), r.data(), blk, t);
                        at += len, all += len;
                        if (host == 2 && at >= 4.0 - 1e-9)
                            at = std::max(0.0, at - 4.0);
                    }
                    const int a = (int)e.fired[0].load(), b = (int)e.fired[1].load(), want = (int)std::ceil(all / (mode ? 1.0 : 0.25) - 1e-9);
                    CHECK(a + b == want, "clock: host %d block %d bpm %.1f mode %d: %d hits for %d", host, blk, bpm, mode, a + b, want);
                    CHECK(!mode || std::abs(a - b) <= 4, "clock: host %d block %d bpm %.1f: the song plays %d of A, %d of B", host, blk, bpm, a, b);
                }
    std::printf(fails ? "%d FAILED\n" : "all good\n", fails);
    return fails ? 1 : 0;
}
