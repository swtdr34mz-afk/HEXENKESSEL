/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The demo, filmed by the plugin itself: 32 bars at 140 BPM, the panel played as a player would - every voice shown
 * and its knobs turned, ratchets, odds, polymeter, the roll, the compressor pumping, the drive torn open, the kits
 * flipped - every frame of the panel drawn as the plugin draws it, and its sound. For the YouTube film
 * (tools/edit_film.py cuts it).
 *   HexenkesselFilm OUTDIR [scale]     -> OUTDIR/f00000.jpg ..., OUTDIR/audio.wav, OUTDIR/meters.csv */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace hk;

namespace
{
constexpr double BPM = 140.0, FPS = 30.0, SR = 48000.0;
constexpr int BARS = 32;
constexpr int SPF = (int)(SR / FPS);                    /* samples a frame */

Pattern make(std::initializer_list<std::pair<int, const char *>> tracks, const char *gacc = nullptr)
{
    Pattern p;
    for (auto &t : tracks)
        p.setTrack(t.first, t.second);
    if (gacc)
        for (int s = 0; gacc[s] && s < MAXSTEP; ++s)
            p.gacc[s] = gacc[s] == 'X';
    return p;
}
float smoothstep(float a, float b, float x)
{
    float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
/* there and back within a span: up to the peak at 60 %, back by its end */
float swell(float t, float from, float to)
{
    float u = t < 0.6f ? smoothstep(0.0f, 0.6f, t) : 1.0f - smoothstep(0.6f, 1.0f, t);
    return from + (to - from) * u;
}
void writeWav(const juce::File &f, const juce::AudioBuffer<float> &b)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os(new juce::FileOutputStream(f));
    auto opts = juce::AudioFormatWriterOptions{}.withSampleRate(SR).withNumChannels(2).withBitsPerSample(24);
    auto w = wav.createWriterFor(os, opts);
    w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
}
} // namespace

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "film");
    const float scale = argc > 2 ? (float)std::atof(argv[2]) : 2.5f;
    out.createDirectory();

    HexenkesselProcessor proc;
    proc.setPlayConfigDetails(0, 2, SR, SPF);
    proc.prepareToPlay(SR, SPF);
    auto set = [&](int p, float v) { proc.param(p)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v)); };
    auto setStep = [&](int p, int s) { set(p, valueOf(p, s)); };

    /* ---- the patterns (bank 3, out of the way of the factory ones) */
    const char *K = "X...X...X...X...", *CP = "....X.......X...", *CH = "x.x.x.x.x.x.x.x.", *OH = "..x...x...x...x.";
    enum { P_OPEN, P_OPEN2, P_MAIN, P_BD2, P_MACH, P_SD, P_CP, P_RS, P_HH, P_CY, P_RAT, P_ODD, P_POLY, P_ROLL, P_COMP,
           P_BREAK, P_DROP, P_DROP2, P_END, P_SILENT, NP };
    const int B = 32;
    auto put = [&](int i, const Pattern &p) { proc.setPattern(B + i, p); };
    put(P_OPEN, make({{I_BD1, "X...X...X...X..."}}));
    put(P_OPEN2, make({{I_BD1, "X...X...X...X.XX"}, {I_CR, "X..............."}, {I_MACH, "............x.x."}}));
    put(P_MAIN, make({{I_BD1, K}, {I_CP, CP}, {I_CH, CH}, {I_OH, OH}, {I_RD, "x.x.x.x.x.x.x.x."}}, "X...X...X...X..."));
    put(P_BD2, make({{I_BD1, K}, {I_BD2, "..x...x...x..x.x"}, {I_CP, CP}, {I_CH, CH}}));
    put(P_MACH, make({{I_BD1, K}, {I_MACH, "x.xx.x.xx.x.xx.x"}, {I_CH, CH}}));
    put(P_SD, make({{I_BD1, K}, {I_SD, "....X..x.x..X.xx"}, {I_CH, CH}, {I_OH, OH}}));
    put(P_CP, make({{I_BD1, K}, {I_CP, "....X...4...X..2"}, {I_CH, CH}}));
    put(P_RS, make({{I_BD1, K}, {I_RS, "x..x..x.x.x..x.x"}, {I_CP, CP}, {I_CH, CH}}));
    put(P_HH, make({{I_BD1, K}, {I_CP, CP}, {I_CH, "xxxxXxxx3xxxXxx4"}, {I_OH, "..x...X...x...X."}}));
    put(P_CY, make({{I_BD1, K}, {I_CP, CP}, {I_CR, "X.......X......."}, {I_RD, "x.xxx.xxx.xxx.xx"}}));
    put(P_RAT, make({{I_BD1, K}, {I_SD, "....X..4....X.88"}, {I_CH, "x.2.x.3.x.4.x.8."}, {I_RS, "......2.....6..."}, {I_CP, CP}}));
    put(P_ODD, make({{I_BD1, K}, {I_CP, CP}, {I_CH, "x?x?x?x?x?x?x?x?"}, {I_RS, "?.??.?.??.?.??.?"}, {I_MACH, "x..?..x..?..x..?"}}));
    {
        Pattern p = make({{I_BD1, K}, {I_CP, CP}, {I_CH, "xxxx"}, {I_MACH, "x.x..x."}, {I_RS, "x..x."}, {I_RD, "x.x."}});
        p.t[I_CH].scale = 5;      /* 3/2 */
        p.t[I_MACH].scale = 6;    /* 2 */
        p.t[I_MACH].dir = DIR_PP;
        p.t[I_RS].dir = DIR_RND;
        p.t[I_RD].scale = 2;      /* 1/2 */
        put(P_POLY, p);
    }
    put(P_ROLL, make({{I_BD1, K}, {I_SD, "....X.......X..."}, {I_CH, CH}, {I_OH, OH}}));
    put(P_COMP, make({{I_BD1, K}, {I_BD2, "..x...x...x...x."}, {I_CP, CP}, {I_CH, "xxXxxxXxxxXxxxXx"}, {I_OH, OH}, {I_RD, "x.x.x.x.x.x.x.x."}}, "X...X...X...X..."));
    put(P_BREAK, make({{I_MACH, "X..............."}, {I_CP, "....X.......X..."}, {I_RD, "X..............."}, {I_RS, "..x...x...x..x.x"}}));
    put(P_DROP, make({{I_BD1, "X...X...X...X.XX"}, {I_BD2, "X...X...X...X..."}, {I_CP, "....X.......X..X"}, {I_CH, "xxXxxxXxxxXxxxXx"},
                      {I_OH, OH}, {I_MACH, "..x..x..x..x..x."}, {I_CR, "X..............."}}, "X...X...X...X..."));
    put(P_DROP2, make({{I_BD1, "X..XX..XX..XX.XX"}, {I_BD2, "X...X...X...X..."}, {I_SD, "....X..2....X.88"}, {I_CH, "x2x3x2x4x2x3x2x8"},
                       {I_MACH, "x.x.x.x.x.x.x.x."}, {I_RS, "..x...x...x...x."}, {I_CR, "X.......X......."}}, "XXXXXXXXXXXXXXXX"));
    put(P_END, make({{I_BD1, "X..............."}, {I_CR, "X..............."}, {I_MACH, "X..............."}}));
    put(P_SILENT, Pattern());

    const int PAT[BARS] = {P_OPEN, P_OPEN2, P_MAIN, P_MAIN, P_MAIN, P_BD2, P_MACH, P_SD, P_CP, P_RS, P_HH, P_CY,
                           P_RAT, P_RAT, P_ODD, P_ODD, P_POLY, P_POLY, P_ROLL, P_ROLL, P_COMP, P_COMP,
                           P_BREAK, P_BREAK, P_DROP, P_DROP, P_DROP2, P_DROP2, P_DROP, P_DROP2, P_END, P_SILENT};
    const int SEL[BARS] = {I_BD1, I_BD1, I_BD1, I_CP, I_BD1, I_BD2, I_MACH, I_SD, I_CP, I_RS, I_CH, I_RD,
                           I_SD, I_CH, I_CH, I_RS, I_CH, I_MACH, I_SD, I_SD, I_BD1, I_CH,
                           I_MACH, I_RS, I_BD1, I_CH, I_SD, I_CH, I_BD1, I_SD, I_BD1, I_BD1};

    /* the starting sound: punchy, a little dirty */
    proc.setCurrentProgram(1);       /* BLACK FOREST TECHNO */
    set(P_TEMPO, bpmToValue((float)BPM));
    set(P_PATTERN, valueOf(P_PATTERN, B + PAT[0]));
    set(P_VOLUME, 0.72f);
    set(P_BD1_DECAY, 0.55f);
    set(P_BD1_PAMT, 0.7f);
    set(P_DRIVE, 0.2f);
    set(P_DRIVE_BLEND, 0.0f);
    set(P_CO_BLEND, 0.35f);
    proc.uiScaleSet = true;
    proc.bank = 2;

    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    auto &panel = dynamic_cast<HexenkesselEditor *>(ed.get())->getPanel();
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    auto press = [&](float x, float y) {
        auto *c = panel.getComponentAt((int)x, (int)y);
        if (c == nullptr)
            return;
        auto pos = c->getLocalPoint(&panel, juce::Point<float>(x, y));
        auto t = juce::Time::getCurrentTime();
        juce::ModifierKeys down(juce::ModifierKeys::leftButtonModifier);
        c->mouseDown(juce::MouseEvent(src, pos, down, 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, false));
        c->mouseUp(juce::MouseEvent(src, pos, juce::ModifierKeys(), 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, false));
    };
    /* the function buttons (panel units) */
    const juce::Point<float> RATCHET(846, 400), ODDS(892, 400), SCALE(154, 374), ROLL(200, 414), PATTERN(586, 400);
    int fnLit = -1;                                    /* which button is lit now (pressed again to let go) */
    auto fn = [&](int want, juce::Point<float> where) {
        static juce::Point<float> litAt;
        if (fnLit == want)
            return;
        if (fnLit >= 0)
            press(litAt.x, litAt.y);                   /* the lit one off */
        if (want >= 0)
            press(where.x, where.y);
        fnLit = want;
        litAt = where;
    };

    const int frames = (int)std::lround(BARS * 4.0 * 60.0 / BPM * FPS);
    juce::AudioBuffer<float> all(2, frames * SPF), blk(2, SPF);
    juce::FileOutputStream meters(out.getChildFile("meters.csv"));
    meters.setPosition(0);
    meters.truncate();
    meters << "frame,beat";
    for (int i = 0; i < NINST; i++)
        meters << "," << INST_SHORT[i];
    meters << ",GR\n";
    juce::JPEGImageFormat jpg;
    jpg.setQuality(0.92f);
    const int IW = (int)std::lround(hkui::Panel::W * scale), IH = (int)std::lround(hkui::Panel::H * scale);
    int lastKitBeat = -1;

    proc.setInternalPlay(true);
    for (int f = 0; f < frames; f++) {
        const double beat = f * BPM / 60.0 / FPS;
        const int bar = juce::jlimit(0, BARS - 1, (int)(beat / 4.0));
        const float t = (float)(beat / 4.0 - bar);
        set(P_PATTERN, valueOf(P_PATTERN, B + (t > 0.1f ? PAT[juce::jmin(BARS - 1, bar + 1)] : PAT[bar])));
        proc.selInst = SEL[bar];

        switch (bar) {
        case 0: set(P_DRIVE_BLEND, smoothstep(0.0f, 1.0f, t) * 0.6f); set(P_DRIVE, 0.2f + 0.5f * t); break;
        case 1: set(P_BD1_PITCH, swell(t, 0.24f, 0.45f)); break;
        case 2: set(P_DRIVE_BLEND, 0.25f); set(P_DRIVE, 0.35f); break;
        case 4: set(P_BD1_PDECAY, swell(t, 0.35f, 0.8f)); set(P_BD1_PAMT, swell(t, 0.7f, 1.0f)); set(P_BD1_DECAY, swell(t, 0.55f, 0.85f)); setStep(P_BD1_WAVE, t > 0.5f ? 1 : 0); break;
        case 5: setStep(P_BD1_WAVE, 0); set(P_BD2_TONE, swell(t, 0.25f, 0.9f)); set(P_BD2_DECAY, swell(t, 0.5f, 0.9f)); set(P_BD2_PITCH, swell(t, 0.35f, 0.6f)); break;
        case 6: set(P_MA_PITCH, swell(t, 0.4f, 0.85f)); set(P_MA_DETUNE, swell(t, 0.3f, 0.9f)); set(P_MA_PAMT, swell(t, 0.4f, 1.0f)); set(P_MA_NLEVEL, swell(t, 0.35f, 0.8f)); break;
        case 7: set(P_SD_TONE, swell(t, 0.5f, 0.95f)); set(P_SD_CUTOFF, swell(t, 0.35f, 0.8f)); setStep(P_SD_RES, t > 0.5f ? 2 : 0); set(P_SD_BLEND, swell(t, 0.6f, 0.85f)); break;
        case 8: setStep(P_SD_RES, 0); set(P_CP_PITCH, swell(t, 0.55f, 0.05f)); setStep(P_CP_REV, t > 0.5f ? 2 : 1); set(P_CP_RDECAY, swell(t, 0.4f, 0.9f)); break;
        case 9: setStep(P_CP_REV, 1); set(P_RS_FMOD, swell(t, 0.5f, 0.0f)); set(P_RS_RES, swell(t, 0.2f, 0.85f)); set(P_RS_MDECAY, swell(t, 0.3f, 0.6f)); setStep(P_RS_MODE, t > 0.5f ? 1 : 0); break;
        case 10: setStep(P_RS_MODE, 0); set(P_RS_FMOD, 0.5f); set(P_HH_CUTOFF, swell(t, 0.55f, 0.95f)); set(P_HH_DECAY, swell(t, 0.4f, 0.8f)); break;
        case 11:
            set(P_CY_SELECT, valueOf(P_CY_SELECT, (int)(t * 8.0f) % 10));
            set(P_CR_PITCH, swell(t, 0.5f, 0.1f));
            set(P_RD_PITCH, swell(t, 0.5f, 0.2f));
            break;
        case 12: set(P_CY_SELECT, valueOf(P_CY_SELECT, 2)); set(P_CR_PITCH, 0.5f); set(P_RD_PITCH, 0.5f); fn(0, RATCHET); break;
        case 14: fn(1, ODDS); break;
        case 16: fn(2, SCALE); break;
        case 17: fn(-1, {}); break;
        case 18:
            /* ROLL: the snare, 1/16 then 1/32 */
            fn(3, ROLL);
            proc.rollMask = 1u << I_SD;
            proc.rollRate = t < 0.5f ? 1 : 2;
            proc.rollOn = t > 0.25f;
            break;
        case 19:
            proc.rollMask = (1u << I_SD) | (1u << I_CH);
            proc.rollRate = t < 0.5f ? 1 : 2;
            proc.rollOn = t > 0.5f;
            break;
        case 20:
            fn(-1, {});
            proc.rollOn = false;
            set(P_CO_BLEND, 0.35f + 0.65f * smoothstep(0.0f, 0.7f, t));
            set(P_CO_GAIN, 0.2f + 0.45f * smoothstep(0.0f, 0.8f, t));
            set(P_CO_THRESH, 0.6f - 0.4f * smoothstep(0.0f, 0.8f, t));
            set(P_CO_RATIO, 0.4f + 0.45f * smoothstep(0.0f, 0.8f, t));
            setStep(P_CO_RESP, 0);
            break;
        case 21: setStep(P_CO_RESP, t > 0.5f ? 2 : 1); break;
        case 22:
            /* the breakdown: the Machine drones, the ride loops, the clap's reverb */
            set(P_MA_DECAY, 0.98f);
            set(P_MA_PITCH, 0.16f + 0.1f * t);
            set(P_MA_DETUNE, 0.08f);
            set(P_MA_NLEVEL, 0.25f);
            set(P_RD_LOOP, 1.0f);
            set(P_RD_DECAY, 0.9f);
            setStep(P_CP_REV, 2);
            set(P_CP_RDECAY, 0.95f);
            set(P_CO_BLEND, 0.5f);
            set(P_DRIVE_BLEND, 0.0f);
            break;
        case 23: set(P_MA_PITCH, 0.26f + 0.3f * smoothstep(0.3f, 1.0f, t)); set(P_RS_FMOD, 0.5f - 0.5f * t); set(P_RS_RES, 0.4f + 0.5f * t); break;
        case 24:
            /* THE DROP: the gabber kick, the drive torn open */
            set(P_MA_DECAY, 0.4f);
            set(P_MA_PITCH, 0.4f);
            set(P_RD_LOOP, 0.0f);
            setStep(P_CP_REV, 1);
            set(P_BD1_DECAY, 0.78f);
            set(P_BD1_PAMT, 0.85f);
            setStep(P_BD1_WAVE, 1);
            set(P_DRIVE, 0.85f);
            set(P_DRIVE_BLEND, 0.85f);
            set(P_CO_BLEND, 0.7f);
            set(P_CO_GAIN, 0.4f);
            break;
        case 25: set(P_DRIVE, 0.85f + 0.15f * t); break;
        case 26: set(P_HH_CUTOFF, swell(t, 0.6f, 0.95f)); set(P_SD_TONE, swell(t, 0.6f, 0.9f)); break;
        case 27: set(P_BD1_PITCH, swell(t, 0.3f, 0.55f)); break;
        case 28:
        case 29: {
            /* the kits flipped on every second beat */
            int b2 = (int)(beat / 2.0);
            if (b2 != lastKitBeat) {
                lastKitBeat = b2;
                static const int KITORDER[] = {2, 5, 12, 4, 7, 8, 2, 11};
                proc.setCurrentProgram(KITORDER[b2 % 8]);
                set(P_VOLUME, 0.72f);
                set(P_DRIVE_BLEND, juce::jmax(proc.param(P_DRIVE_BLEND)->getValue(), 0.5f));
            }
            break;
        }
        case 30: if (lastKitBeat >= 0) { proc.setCurrentProgram(2); set(P_VOLUME, 0.72f); lastKitBeat = -1; } break;
        default: break;
        }

        blk.clear();
        juce::MidiBuffer m;
        proc.processBlock(blk, m);
        for (int c = 0; c < 2; c++)
            all.copyFrom(c, f * SPF, blk, c, 0, SPF);

        panel.poll();
        juce::Image img(juce::Image::RGB, IW, IH, true);
        {
            juce::Graphics g(img);
            g.addTransform(juce::AffineTransform::scale(scale));
            panel.paintEntireComponent(g, true);
        }
        juce::File jf = out.getChildFile(juce::String::formatted("f%05d.jpg", f));
        jf.deleteFile();
        {
            juce::FileOutputStream os(jf);
            jpg.writeImageToStream(img, os);
        }
        meters << f << "," << juce::String(beat, 4);
        for (int i = 0; i < NINST; i++)
            meters << "," << juce::String(proc.meter[i].load(), 4);
        meters << "," << juce::String(proc.reduction.load(), 3) << "\n";
        if (f % 150 == 0)
            std::printf("frame %d / %d (bar %d)\n", f, frames, bar), std::fflush(stdout);
    }
    meters.flush();
    writeWav(out.getChildFile("audio.wav"), all);
    std::printf("%d frames, %.1f s\n", frames, frames / FPS);
    return 0;
}
