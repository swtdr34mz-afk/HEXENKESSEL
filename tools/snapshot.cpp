/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* A picture of the editor (a PNG), without a window: for checking the panel's drawing - and the plugin's basics on
 * the way: it plays, its state is saved and loaded again, the panel's buttons do what they should, and a right click
 * on every knob and switch changes nothing.
 *   HexenkesselShot out.png [scale] */
#include <cstdlib>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/Render.h"

#include "clocktest.h"
#include "../common/tools/link_test.h"
#include "../common/tools/undo_test.h"

/* the sequencer on a DAW's clock and on its own: every step once, a pattern change on its beat */
static int clockTest()
{
    return clocktest::run([](int blk, bool chain) {
        auto *p = new HexenkesselProcessor();
        juce::ignoreUnused(chain);
        p->setPlayConfigDetails(0, p->getTotalNumOutputChannels(), 48000.0, blk);
        p->prepareToPlay(48000.0, blk);
        hk::Pattern a, b;
        for (int s = 0; s < 16; s += chain ? 4 : 1) a.s[0][s].f = b.s[1][s].f = hk::S_ON;
        p->setPattern(0, a), p->setPattern(1, b);
        if (chain) p->songClear(), p->songAppend(0), p->songAppend(1), p->songMode.store(true);
        clocktest::Rig r;
        r.p.reset(p);
        r.fired = [p](int i) { return p->firedNum(i); };
        r.play = [p] { p->setInternalPlay(true); };
        r.tempo = [p] { return p->lastBpm.load(); };
        return r;
    }, true, true);
}

/* SWTD Link: led by a host = alone; UNDO | REDO */
static int linkTest()
{
    auto make = [](int blk) -> std::unique_ptr<juce::AudioProcessor> {
        auto p = std::make_unique<HexenkesselProcessor>();
        p->setPlayConfigDetails(0, p->getTotalNumOutputChannels(), 48000.0, blk);
        p->prepareToPlay(48000.0, blk);
        p->param(hk::P_PATTERN)->setValueNotifyingHost(0.0f);
        hk::Pattern a;
        for (int s = 0; s < 16; s += 4) a.s[0][s].f = hk::S_ON;
        a.s[0][10].f = hk::S_ON; a.s[0][10].rep = 3;
        a.s[3][4].f = a.s[3][12].f = a.s[3][13].f = hk::S_ON; a.s[3][12].odds = 4; a.s[3][13].odds = 10; a.s[3][4].shift = 30;
        a.t[3].shuffle = 4; a.s[3][13].lk[0] = 200;
        a.t[4].len = 6; a.t[4].dir = hk::DIR_PP; a.s[4][0].f = a.s[4][3].f = hk::S_ON;
        a.t[7].scale = 2; a.s[7][1].f = a.s[7][6].f = hk::S_ON; a.s[7][6].rep = 4;       /* half speed */
        a.t[8].scale = 0; a.s[8][0].f = a.s[8][1].f = hk::S_ON; a.s[8][1].rep = 8; a.t[8].shuffle = 0;     /* 1/8 speed */
        a.gacc[8] = true;
        p->setPattern(0, a);
        return p;
    };
    linktest::Machine m{make, [](juce::AudioProcessor &p, int i) { return static_cast<HexenkesselProcessor &>(p).firedNum(i); }, hk::NINST, "BEAT"};
    int fails = linktest::run(m);
    auto ap = make(512);
    auto &p = static_cast<HexenkesselProcessor &>(*ap);
    return fails + undotest::run(p.history, p, [&](int s) { auto x = p.patternCopy(2); x.s[0][s].f ^= hk::S_ON; p.setPattern(2, x); },
                                 [&](int s) { return (p.patternCopy(2).s[0][s].f & hk::S_ON) != 0; });
}

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (std::getenv("SEQTEST") != nullptr)
        return clockTest() + linkTest();
    juce::String out = argc > 1 ? argv[1] : "shot.png";
    /* HK_STUDIO (the picture of the STUDIO view): only for the last window, the tests below click the panel */
    const juce::String studioEnv = juce::SystemStats::getEnvironmentVariable("HK_STUDIO", {});
#ifndef _WIN32
    unsetenv("HK_STUDIO");
#endif
    if (argc > 2 && juce::String(argv[2]) == "bench") {
        /* the GUI's speed: the window dragged larger (the panel painted at 20 sizes in a row), then a section zoom's
         * animation (12 frames up to 3.5 times) - each frame's time, as a host's message thread would spend it */
        HexenkesselProcessor bp;
        std::unique_ptr<juce::AudioProcessorEditor> be(bp.createEditor());
        auto &pn = dynamic_cast<HexenkesselEditor *>(be.get())->getPanel();
        auto frame = [&](float sc, juce::Rectangle<float> view) {
            juce::Image img(juce::Image::ARGB, juce::jmax(1, (int)(view.getWidth() * sc)), juce::jmax(1, (int)(view.getHeight() * sc)), true);
            juce::Graphics g(img);
            g.addTransform(juce::AffineTransform::translation(-view.getX(), -view.getY()).scaled(sc));
            auto t0 = juce::Time::getMillisecondCounterHiRes();
            pn.paintEntireComponent(g, true);
            return juce::Time::getMillisecondCounterHiRes() - t0;
        };
        const juce::Rectangle<float> all(0, 0, (float)hkui::Panel::W, (float)hkui::Panel::H);
        double first = frame(1.0f, all), worst = 0, sum = 0;
        for (int i = 0; i < 20; ++i) {
            double ms = frame(1.0f + 0.05f * (float)i, all);
            worst = juce::jmax(worst, ms), sum += ms;
        }
        std::printf("first paint %.0f ms; resize: avg %.0f ms, worst %.0f ms a frame\n", first, sum / 20, worst);
        juce::Thread::sleep(400);
        double rest = frame(1.95f, all);
        std::printf("resize at rest (made sharp again): %.0f ms\n", rest);
        worst = sum = 0;
        auto sec = juce::Rectangle<float>(480, 40, 300, 300);
        pn.sharp.r = sec;
        pn.sharp.moving = true;
        for (int i = 0; i < 12; ++i) {
            float z = 1.4f + 0.2f * (float)i;
            pn.sharp.rel = z;
            double ms = frame(z, sec);
            worst = juce::jmax(worst, ms), sum += ms;
        }
        std::printf("zoom: avg %.0f ms, worst %.0f ms a frame\n", sum / 12, worst);
        pn.sharp.moving = false;
        pn.sharp.rel = 3.6f;
        juce::Thread::sleep(400);
        double settle = frame(3.6f, sec);
        std::printf("zoom at rest (made sharp again): %.0f ms; then %.0f ms a frame\n", settle, frame(3.6f, sec));
        return 0;
    }
    float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
    HexenkesselProcessor proc;
    proc.setPlayConfigDetails(0, 2, 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);
    proc.setInternalPlay(true);
    juce::AudioBuffer<float> buf(2, 512);
    float peak = 0.0f;
    for (int b = 0; b < 200; b++) {
        juce::MidiBuffer m;
        if (b == 3)
            m.addEvent(juce::MidiMessage::noteOn(10, 36, (juce::uint8)120), 7);   /* BD1, accented */
        buf.clear();
        proc.processBlock(buf, m);
        peak = juce::jmax(peak, buf.getMagnitude(0, 512));
    }
    juce::MemoryBlock st;
    proc.getStateInformation(st);
    proc.setStateInformation(st.getData(), (int)st.getSize());
    std::printf("processed: peak %.3f, state %d bytes\n", peak, (int)st.getSize());
    if (peak < 0.05f || peak > 1.0f)
        return 1;
    {
        /* the state: a pattern edited, saved, loaded into a second plugin */
        HexenkesselProcessor a;
        auto p = a.patternCopy(37);
        p.s[hk::I_CP][5].f = hk::S_ON | hk::S_ACC;
        p.s[hk::I_CP][5].rep = 3;
        p.s[hk::I_CP][5].odds = 9;
        p.t[hk::I_CP].dir = hk::DIR_PP;
        p.master = 24;
        p.s[hk::I_CP][5].lk[0] = 200;       /* parameter locks: CLAP's PITCH and LEVEL on that step */
        p.s[hk::I_CP][5].lk[6] = 17;
        p.s[hk::I_MACH][63].lk[11] = 255;   /* the Machine's last knob, on the last step */
        a.setPattern(37, p);
        a.songAppend(37);
        a.songSetRepeats(0, 4);
        a.param(hk::P_RD_LOOP)->setValueNotifyingHost(0.0f);
        juce::MemoryBlock mb;
        a.getStateInformation(mb);
        HexenkesselProcessor b;
        b.param(hk::P_RD_LOOP)->setValueNotifyingHost(0.2886f);   /* (a switch left between its positions, as pluginval does) */
        b.setStateInformation(mb.getData(), (int)mb.getSize());
        bool sw = b.param(hk::P_RD_LOOP)->getValue() < 0.01f;
        auto q = b.patternCopy(37);
        auto sg = b.songCopy();
        bool ok = sw && q.s[hk::I_CP][5].rep == 3 && q.s[hk::I_CP][5].odds == 9 && q.t[hk::I_CP].dir == hk::DIR_PP && q.master == 24
                  && q.s[hk::I_CP][5].lk[0] == 200 && q.s[hk::I_CP][5].lk[6] == 17 && q.s[hk::I_CP][5].lk[1] == 0 && q.s[hk::I_MACH][63].lk[11] == 255
                  && std::strcmp(b.patternCopy(0).name, "HEXENKESSEL") == 0 && sg.size() == 1 && sg[0].repeats == 4;
        std::printf("state test: %s (%d bytes)\n", ok ? "passed" : "FAILED", (int)mb.getSize());
        if (!ok)
            return 1;
    }
    {
        /* the panel's buttons, clicked as a player would (on a second plugin): what they should do, they do */
        HexenkesselProcessor q;
        q.setPlayConfigDetails(0, 2, 48000.0, 512);
        q.prepareToPlay(48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> qe(q.createEditor());
        auto &panel = dynamic_cast<HexenkesselEditor *>(qe.get())->getPanel();
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        auto click = [&](float x, float y) {
            auto *c = panel.getComponentAt((int)x, (int)y);
            if (c == nullptr) {
                std::printf("nothing to click at %.0f,%.0f\n", x, y);
                return;
            }
            auto pos = c->getLocalPoint(&panel, juce::Point<float>(x, y));
            auto t = juce::Time::getCurrentTime();
            juce::ModifierKeys left(juce::ModifierKeys::leftButtonModifier);
            c->mouseDown(juce::MouseEvent(src, pos, left, 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, false));
            c->mouseUp(juce::MouseEvent(src, pos, juce::ModifierKeys(), 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, false));
            panel.poll();
        };
        auto key = [](int i) { return 306.0f + (float)i * 66.0f; };
        const float KY = 566.0f, ROW1 = 452.0f, ROW2 = 498.0f, GRP = 480.0f;
        int fails = 0;
        auto check = [&](bool ok, const char *what) {
            if (!ok) {
                fails++;
                std::printf("UI FAIL: %s\n", what);
            }
        };
        {
            /* STUDIO: a click on an empty step lights and picks it; its PITCH knob dragged up locks that step only */
            auto &st = dynamic_cast<HexenkesselEditor *>(qe.get())->getStudio();
            const int pi = hk::stepOf(hk::P_PATTERN, q.param(hk::P_PATTERN)->getValue());
            auto before = q.patternCopy(pi);
            const int selBefore = q.selInst.load();
            int s0 = 0;
            while (s0 < 16 && (before.s[hk::I_BD2][s0].f & hk::S_ON)) ++s0;
            const float knob = q.param(hk::P_BD2_PITCH)->getValue();
            auto t = juce::Time::getCurrentTime();
            juce::ModifierKeys left(juce::ModifierKeys::leftButtonModifier);
            auto ev = [&](juce::Point<float> p0, juce::ModifierKeys m) { return juce::MouseEvent(src, p0, m, 1.0f, 0, 0, 0, 0, &st, &st, t, p0, t, 1, false); };
            const float k = 0.875f;   /* (the view's sheet is 1600 wide, the panel 1400) */
            juce::Point<float> cell((166.0f + (float)s0 * 50.0f + 25.0f) * k, (70.0f + 52.0f * hk::I_BD2 + 26.0f) * k);
            juce::ModifierKeys right(juce::ModifierKeys::rightButtonModifier | juce::ModifierKeys::popupMenuClickModifier);
            st.mouseDown(ev(cell, left));                 /* on */
            st.mouseUp(ev(cell, juce::ModifierKeys()));
            st.mouseDown(ev(cell, right));                /* held */
            st.mouseUp(ev(cell, juce::ModifierKeys()));
            juce::Point<float> kn((990.0f + 39.0f) * k, (70.0f + 52.0f * hk::I_BD2 + 26.0f) * k);
            st.mouseDown(ev(kn, left));
            st.mouseDrag(ev(kn.translated(40.0f, 0.0f), left));
            st.mouseUp(ev(kn.translated(40.0f, 0.0f), juce::ModifierKeys()));
            auto after = q.patternCopy(pi);
            bool lit = (after.s[hk::I_BD2][s0].f & hk::S_ON) != 0, locked = after.s[hk::I_BD2][s0].lk[0] != 0;
            bool knobSame = std::abs(q.param(hk::P_BD2_PITCH)->getValue() - knob) < 1e-6f;
            std::printf("studio lock test: %s (step %d lit %d, locked %d, knob kept %d)\n", lit && locked && knobSame ? "passed" : "FAILED", s0 + 1, (int)lit, (int)locked, (int)knobSame);
            if (!(lit && locked && knobSame))
                return 1;
            q.setPattern(pi, before);
            q.selInst.store(selBefore);
        }
        panel.poll();
        click(key(1), KY);                                        /* a step on BD1 */
        check(q.patternCopy(0).s[hk::I_BD1][1].f & hk::S_ON, "a key sets a step");
        {
            /* SHIFT + Kick A's LEVEL knob dragged up: its PAN moves, its LEVEL stays */
            click(62, ROW1);
            const float lx = 40.0f + 1400.0f / 19.0f * 1.0f, ly = 388.0f;   /* (colX(0.5), the mixer row) */
            auto *c = panel.getComponentAt((int)lx, (int)ly);
            const float lv = q.param(hk::P_BD1_LEVEL)->getValue(), pv = q.param(hk::P_PAN0 + hk::I_BD1)->getValue();
            if (c != nullptr) {
                auto pos = c->getLocalPoint(&panel, juce::Point<float>(lx, ly));
                auto t = juce::Time::getCurrentTime();
                juce::ModifierKeys left(juce::ModifierKeys::leftButtonModifier);
                c->mouseDown(juce::MouseEvent(src, pos, left, 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, false));
                c->mouseDrag(juce::MouseEvent(src, pos.translated(0, -40), left, 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, true));
                c->mouseUp(juce::MouseEvent(src, pos.translated(0, -40), juce::ModifierKeys(), 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, true));
            }
            check(std::fabs(q.param(hk::P_BD1_LEVEL)->getValue() - lv) < 1e-4f && q.param(hk::P_PAN0 + hk::I_BD1)->getValue() > pv + 0.05f,
                  "SHIFT + LEVEL knob turns the voice's PAN");
            click(62, ROW1);
            /* the computer's Shift key held while dragging a LEVEL knob does the same, for that turn only */
            panel.poll();
            const float pv2 = q.param(hk::P_PAN0 + hk::I_BD1)->getValue();
            if (c != nullptr) {
                auto pos = c->getLocalPoint(&panel, juce::Point<float>(lx, ly));
                auto t = juce::Time::getCurrentTime();
                juce::ModifierKeys sl(juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier);
                c->mouseDown(juce::MouseEvent(src, pos, sl, 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, false));
                c->mouseDrag(juce::MouseEvent(src, pos.translated(0, 40), sl, 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, true));
                c->mouseUp(juce::MouseEvent(src, pos.translated(0, 40), juce::ModifierKeys(), 1.0f, 0, 0, 0, 0, c, c, t, pos, t, 1, true));
            }
            check(std::fabs(q.param(hk::P_BD1_LEVEL)->getValue() - lv) < 1e-4f && q.param(hk::P_PAN0 + hk::I_BD1)->getValue() < pv2 - 0.05f,
                  "Shift key + LEVEL knob drag turns the voice's PAN");
        }
        click(62, ROW1);                                          /* SHIFT + key 4: the snare selected */
        click(key(3), KY);
        check(q.selInst.load() == hk::I_SD, "SHIFT + key 4 selects the snare");
        click(700, 236);                                          /* a click in the CLAP's free space selects it */
        check(q.selInst.load() == hk::I_CP, "a click in a section selects its voice");
        click(104, ROW1);                                         /* LAST + key 12: 12 steps */
        click(key(11), KY);
        check(q.patternCopy(0).t[hk::I_CP].len == 12, "LAST + key 12");
        click(62, ROW1);                                          /* SHIFT + LAST + key 8: master 8 */
        click(104, ROW1);
        click(key(7), KY);
        check(q.patternCopy(0).master == 8, "SHIFT + LAST: the master length");
        click(146, ROW1);                                         /* SCALE + key 7: 2 */
        click(key(6), KY);
        check(q.patternCopy(0).t[hk::I_CP].scale == 6, "SCALE + key 7");
        click(188, ROW1);                                         /* DIR + key 3: ping-pong */
        click(key(2), KY);
        check(q.patternCopy(0).t[hk::I_CP].dir == hk::DIR_PP, "DIR + key 3");
        click(900, GRP);                                          /* RATCHET, key 3 twice: 3 */
        click(key(2), KY);
        click(key(2), KY);
        check(q.patternCopy(0).s[hk::I_CP][2].rep == 3, "RATCHET: the step's ratchets");
        click(966, GRP);                                          /* ODDS, key 3: 1/8 */
        click(key(2), KY);
        check(q.patternCopy(0).s[hk::I_CP][2].odds == 1, "ODDS: the step's odds");
        click(834, GRP);                                          /* ACCENT, key 5 */
        click(key(4), KY);
        check(q.patternCopy(0).s[hk::I_CP][4].f & hk::S_ACC, "ACCENT: the step's accent");
        click(834, GRP);
        click(125, ROW2);                                         /* MUTE + key 2 */
        click(key(1), KY);
        click(125, ROW2);
        check(q.muteMask.load() == (1u << hk::I_BD2), "MUTE + key 2");
        click(570, GRP);                                          /* PATTERN + key 5 */
        click(key(4), KY);
        check(hk::stepOf(hk::P_PATTERN, q.param(hk::P_PATTERN)->getValue()) == 4, "PATTERN + key 5");
        click(702, GRP);                                          /* SONG: keys 1 and 3 */
        click(key(0), KY);
        click(key(2), KY);
        auto sg = q.songCopy();
        check(sg.size() == 2 && sg[0].pattern == 0 && sg[1].pattern == 2, "SONG: two parts");
        click(702, GRP);
        click(1164, GRP);                                     /* BAR 2 */
        check(q.bar.load() == 1, "BAR 2");
        std::printf("button test: %s\n", fails ? "FAILED" : "all passed");
        if (fails)
            return 1;
    }
    {
        /* the kits: one loaded sets its knobs; the project keeps which */
        HexenkesselProcessor a;
        a.setCurrentProgram(2);
        bool set = std::fabs(a.param(hk::P_DRIVE_BLEND)->getValue() - 0.9f) < 0.01f;
        juce::MemoryBlock mb;
        a.getStateInformation(mb);
        HexenkesselProcessor b;
        b.setStateInformation(mb.getData(), (int)mb.getSize());
        bool kept = b.getCurrentProgram() == 2 && !b.kitEdited() && b.getProgramName(2) == "GABBERHEXE";
        a.param(hk::P_BD1_PITCH)->setValueNotifyingHost(0.9f);
        std::printf("kit test: %s (%d kits)\n", set && kept && a.kitEdited() ? "passed" : "FAILED", a.getNumPrograms());
        if (!(set && kept && a.kitEdited()))
            return 1;
    }
    {
        /* the section zoom: a section shown big, then back */
        std::unique_ptr<juce::AudioProcessorEditor> e(proc.createEditor());
        auto *he = dynamic_cast<HexenkesselEditor *>(e.get());
        he->getZoom().zoomTo(2);
        bool in = he->getZoom().zoomedSection() == 2 && he->getPanel().getTransform().mat00 > (float)e->getWidth() / hkui::Panel::W * 1.5f;
        he->getZoom().zoomTo(-1);
        {
            /* the two-voice buttons in the name bar: what a click on CRASH's name meets */
            auto &pn = he->getPanel();
            e->setVisible(true);
            juce::Point<int> at = e->getLocalPoint(&pn, juce::Point<float>(hkui::Panel::crashButtonProbe())).roundToInt();
            auto *c = e->getComponentAt(at);
            bool picked = false;
            if (c != nullptr) {
                auto lp = c->getLocalPoint(e.get(), at.toFloat());
                juce::MouseEvent me(juce::Desktop::getInstance().getMainMouseSource(), lp, {}, juce::MouseInputSource::defaultPressure,
                                    0.0f, 0.0f, 0.0f, 0.0f, c, c, juce::Time::getCurrentTime(), lp, juce::Time::getCurrentTime(), 1, false);
                proc.selInst = 0;
                c->mouseDown(me);
                picked = proc.selInst.load() == hk::I_CR;
            }
            std::printf("name-bar test: %s (%s)\n", picked ? "passed" : "FAILED", c != nullptr ? typeid(*c).name() : "none");
        }
        std::printf("zoom test: %s (%d sections)\n", in && he->getZoom().zoomedSection() < 0 ? "passed" : "FAILED", (int)he->getZoom().getSections().size());
        if (!in)
            return 1;
    }
    {
        /* the pattern dragged out: audio as long as the pattern, not silent; its notes; the files */
        HexenkesselProcessor d;
        d.setPlayConfigDetails(0, 2, 48000.0, 512);
        d.prepareToPlay(48000.0, 512);
        swtd::drag::Take t;
        bool ok = d.dragTake(t);
        float pk = t.audio.getMagnitude(0, t.audio.getNumSamples());
        const double want = t.beats * 60.0 / t.bpm * 48000.0;
        auto wav = juce::File("/tmp/hk-drag.wav"), mid = juce::File("/tmp/hk-drag.mid");
        bool files = swtd::drag::writeWav(wav, t) && swtd::drag::writeMidi(mid, t);
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(wav));
        juce::MidiFile mf;
        juce::FileInputStream mi(mid);
        bool midOk = mf.readFrom(mi) && mf.getNumTracks() == 2;
        int ons = 0;
        if (midOk)
            for (auto *ev : *mf.getTrack(1))
                ons += ev->message.isNoteOn();
        std::printf("drag test: %s, %.2f beats at %.0f bpm, %d samples (want %.0f), peak %.2f, %d notes (%d in the file), wav %s\n",
                    t.name.toRawUTF8(), t.beats, t.bpm, t.audio.getNumSamples(), want, pk, (int)t.notes.size(), ons,
                    rd && rd->lengthInSamples == t.audio.getNumSamples() ? "ok" : "BAD");
        if (!ok || !files || !rd || !midOk || pk < 0.05f || t.notes.empty() || ons != (int)t.notes.size() ||
            std::abs(t.audio.getNumSamples() - want) > 1.0)
            return 1;
    }
    {
        /* the window's size: kept with the project */
        HexenkesselProcessor a;
        std::unique_ptr<juce::AudioProcessorEditor> ea(a.createEditor());
        ea->setSize(1000, (int)std::lround(1000.0 * (hkui::Panel::H + hkui::Bar::H) / hkui::Panel::W));
        juce::MemoryBlock mb;
        a.getStateInformation(mb);
        HexenkesselProcessor b;
        b.setStateInformation(mb.getData(), (int)mb.getSize());
        std::unique_ptr<juce::AudioProcessorEditor> eb(b.createEditor());
        std::printf("window size kept: %d (want 1000)\n", eb->getWidth());
        if (std::abs(eb->getWidth() - 1000) > 2)
            return 1;
    }
#ifndef _WIN32
    if (studioEnv.isNotEmpty()) {
        setenv("HK_STUDIO", studioEnv.toRawUTF8(), 1);
        /* (the picture: a few locks on the first kick's pitch, so the lane shows them) */
        const int pi = hk::stepOf(hk::P_PATTERN, proc.param(hk::P_PATTERN)->getValue());
        auto pt = proc.patternCopy(pi);
        const uint8_t v[4] = {60, 140, 0, 220};
        for (int i = 0; i < 4; ++i)
            pt.s[hk::I_BD1][i * 4].lk[0] = v[i];
        proc.setPattern(pi, pt);
    }
#endif
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    auto *ded = dynamic_cast<HexenkesselEditor *>(ed.get());
    ded->getPanel().poll();
    if (juce::SystemStats::getEnvironmentVariable("SHIFT", {}).isNotEmpty()) {
        /* SHIFT on: the LEVEL knobs show the voices' PAN */
        ded->getPanel().setShiftForTest(true);
        ded->getPanel().poll();
    }
    {
        /* every part right-clicked and right-dragged: nothing may change */
        std::vector<float> before;
        for (auto *p : proc.getParameters())
            before.push_back(p->getValue());
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        juce::ModifierKeys right(juce::ModifierKeys::rightButtonModifier);
        int n = 0;
        for (auto *k : ded->getPanel().getChildren()) {
            auto pos = k->getLocalBounds().getCentre().toFloat();
            auto t = juce::Time::getCurrentTime();
            juce::MouseEvent down(src, pos, right, 1.0f, 0, 0, 0, 0, k, k, t, pos, t, 1, false);
            juce::MouseEvent drag(src, pos.translated(0, -60), right, 1.0f, 0, 0, 0, 0, k, k, t, pos, t, 1, true);
            k->mouseDown(down);
            k->mouseDrag(drag);
            k->mouseUp(drag);
            n++;
        }
        int changed = 0;
        auto ps = proc.getParameters();
        for (int i = 0; i < ps.size(); i++)
            if (ps[i]->getValue() != before[(size_t)i]) {
                changed++;
                std::printf("right click changed %s\n", ps[i]->getName(40).toRawUTF8());
            }
        std::printf("right-click test: %d parts, %d parameters changed\n", n, changed);
        if (changed)
            return 1;
    }
    ed->setSize(juce::roundToInt(hkui::Panel::W * scale), juce::roundToInt((hkui::Panel::H + hkui::Bar::H) * scale));
    juce::Image img(juce::Image::RGB, ed->getWidth(), ed->getHeight(), true);
    {
        juce::Graphics g(img);
        ed->paintEntireComponent(g, true);
    }
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat png;
    png.writeImageToStream(img, os);
    std::printf("%s: %d x %d\n", out.toRawUTF8(), img.getWidth(), img.getHeight());
    return 0;
}
