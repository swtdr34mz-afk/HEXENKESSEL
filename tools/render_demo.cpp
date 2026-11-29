/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The demo, without a host: every voice (plain, then accented), then the factory patterns of bank 1, two bars each,
 * then the master section (compressor and drive up), into a WAV file (48 kHz, 24 bit, stereo). Prints where each
 * part starts.
 *   render_demo out.wav [bpm] [voices|patterns|all] */
#include "Engine.h"
#include "Presets.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

using namespace hk;

static void writeWav(const char *path, const std::vector<float> &x, const std::vector<float> &xr, int sr)
{
    FILE *f = std::fopen(path, "wb");
    if (!f) { std::perror(path); std::exit(1); }
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    uint32_t frames = (uint32_t)x.size(), bytes = frames * 2 * 3;
    std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
    u32(16); u16(1); u16(2); u32((uint32_t)sr); u32((uint32_t)sr * 6); u16(6); u16(24);
    std::fwrite("data", 1, 4, f); u32(bytes);
    for (size_t i = 0; i < x.size(); ++i)
        for (float v : {x[i], xr[i]}) {
            float c = v > 0.999f ? 0.999f : (v < -0.999f ? -0.999f : v);
            int32_t s = (int32_t)(c * 8388607.0f);
            unsigned char b[3] = {(unsigned char)(s & 255), (unsigned char)((s >> 8) & 255), (unsigned char)((s >> 16) & 255)};
            std::fwrite(b, 1, 3, f);
        }
    std::fclose(f);
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "demo.wav";
    double bpm = argc > 2 ? std::atof(argv[2]) : 130.0;
    const char *what = argc > 3 ? argv[3] : "all";
    const int sr = 48000;
    auto e = std::make_unique<Engine>();
    e->prepare((float)sr);
    loadFactoryPatterns(e->patterns);
    std::vector<float> L, R;
    auto run = [&](double seconds, Transport t) {
        int n = (int)(seconds * sr);
        size_t at = L.size();
        L.resize(at + (size_t)n);
        R.resize(at + (size_t)n);
        for (int i = 0; i < n; i += 256) {
            int m = std::min(256, n - i);
            e->process(L.data() + at + i, R.data() + at + i, m, t);
            if (t.playing)
                t.ppq += m * t.bpm / 60.0 / sr;
        }
    };
    if (std::strcmp(what, "patterns") != 0) {
        for (int i = 0; i < NINST; ++i)
            for (int a = 0; a < 2; ++a) {
                std::printf("%6.2f s  %s%s\n", (double)L.size() / sr, INST_NAME[i], a ? " (accent)" : "");
                Hit h;
                h.accent = a == 1;
                e->play(i, h);
                run(i >= I_CR ? 2.2 : 0.8, Transport());
            }
    }
    if (std::strcmp(what, "voices") != 0) {
        Transport t;
        t.playing = true;
        t.bpm = bpm;
        for (int p = 0; p < 16; ++p) {
            std::printf("%6.2f s  pattern 1-%02d %s\n", (double)L.size() / sr, p + 1, e->patterns[p].name);
            e->setParam(P_PATTERN, valueOf(P_PATTERN, p));
            e->reset();
            t.ppq = 0.0;
            double beats = e->patterns[p].master * 0.25 * (e->patterns[p].master > 16 ? 1 : 2);
            run(beats * 60.0 / bpm, t);
        }
        std::printf("%6.2f s  the master: compressor and drive\n", (double)L.size() / sr);
        e->setParam(P_PATTERN, 0.0f);
        e->reset();
        e->setParam(P_CO_BLEND, 0.8f);
        e->setParam(P_CO_GAIN, 0.45f);
        e->setParam(P_CO_THRESH, 0.35f);
        e->setParam(P_DRIVE_BLEND, 0.7f);
        e->setParam(P_DRIVE, 0.55f);
        t.ppq = 0.0;
        run(8.0 * 60.0 / bpm, t);
    }
    writeWav(out, L, R, sr);
    std::printf("%s: %.1f s\n", out, (double)L.size() / sr);
    return 0;
}
