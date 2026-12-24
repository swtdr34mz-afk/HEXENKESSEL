/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The window: the bar on top (the kit: back / next, its name - a click lists them all -, SAVE, the size A- / A+) and
 * the panel (ui/Panel.h) under it, scaled to the window's width; the window keeps its shape. Its size is kept with the
 * project, and a new instance opens at the size last used. The section zoom: a click on a section's name (a magnifier
 * shows under the mouse) brings it up as large as the window allows, sharp and playable; the X, ESC or a click beside
 * it goes back. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "SectionZoom.h"
#include "ui/Panel.h"
#include "ui/Studio.h"
#include "../common/SwtdPicture.h"

namespace hkui
{
class Bar : public juce::Component, private juce::Timer
{
public:
    static constexpr int H = 46;
    explicit Bar(HexenkesselProcessor &p) : proc(p)
    {
        /* PHONE: the phone remote's QR code, a key like SAVE */
        phone = proc.remote.makeButton(juce::Colour(0xffeae2d2), juce::Colour(0xff34312c));
        phone->setBounds(1084, 6, 108, H - 12);
        addAndMakeVisible(*phone);
        /* WAV / MIDI: the pattern dragged out into the DAW (swtd-drag/) */
        auto make = [this](swtd::drag::Take &t) { return proc.dragTake(t); };
        dragWav = std::make_unique<swtd::drag::Key>(swtd::drag::Key::WAV, "HEXENKESSEL", make);
        dragMidi = std::make_unique<swtd::drag::Key>(swtd::drag::Key::MIDI, "HEXENKESSEL", make);
        for (auto *k : {dragWav.get(), dragMidi.get()}) {
            k->body = juce::Colour(0xff3a3732);
            k->text = juce::Colour(0xffeae2d2);
            k->lit = juce::Colour(0xffe8b02a);
            k->fontFn = [](float h) { return font(h, true); };
            addAndMakeVisible(*k);
        }
        dragWav->setBounds(942, 6, 62, H - 12);
        dragMidi->setBounds(1010, 6, 62, H - 12);
        timerCallback();
        startTimerHz(8);
    }
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseMove(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    std::function<void(float)> onSize;           /* A- / A+ */
    std::function<void()> onStudio;              /* PANEL / STUDIO */
    bool studio = false;
    juce::String tipAt(juce::Point<int> pt) const;

private:
    enum { B_PREV, B_NEXT, B_KIT, B_SAVE, B_SMALLER, B_BIGGER, B_MODE, B_OUTS, B_MAP, B_STUDIO, B_UNDO, B_REDO, NB };
    juce::Rectangle<float> box(int b) const;
    void timerCallback() override;
    void kitMenu();
    void saveDialog();
    HexenkesselProcessor &proc;
    juce::String shown;
    int seenVersion = -1;
    std::unique_ptr<juce::AlertWindow> dialog;
    std::unique_ptr<juce::Component> phone;
    std::unique_ptr<swtd::drag::Key> dragWav, dragMidi;
};
} // namespace hkui

class HexenkesselEditor : public juce::AudioProcessorEditor
{
public:
    explicit HexenkesselEditor(HexenkesselProcessor &);
    ~HexenkesselEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0d0c0a)); }
    void resized() override;
    bool keyPressed(const juce::KeyPress &k) override { return proc.history.key(k); }
    hkui::Panel &getPanel() { return panel; }
    hkui::Studio &getStudio() { return studio; }
    szoom::Driver &getZoom() { return *zoom; }

private:
    HexenkesselProcessor &proc;
    juce::SharedResourcePointer<hkui::Shared> shared;   /* (the fonts: alive as long as the window, let go with it) */
    hkui::Bar bar{proc};
    juce::Component holder;                       /* (the panel's place, under the bar: the zoom works in it) */
    hkui::Panel panel;
    hkui::Studio studio{proc};                    /* (the STUDIO view: in the panel's place, the bar's key switches) */
    std::unique_ptr<szoom::Driver> zoom;
    bool sized = false;
private:
/* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "hexenkessel", kTips };
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    swtd::HelpButton help { "hexenkessel" };
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
};
