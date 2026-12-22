/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The panel: the HexDrums' layout, 1400 x 610 units, drawn as the real thing (Render.h) - signal-yellow powder coat,
 * black print, black-stained wooden cheeks. The static parts (the coat, the print, grime and dust) are one picture,
 * made again only when the size changes; knobs, switches, buttons, keys, the display and the LEDs are their own
 * components above it.
 *
 * Playing it as the HexDrums: the voice selected (a click on a section's free space, or SHIFT + key 1..10) is the one the keys
 * edit. The 16 keys, by the function lit: none - the selected track's steps on the BAR shown; ACCENT - its accents
 * (SHIFT + ACCENT: the global accent); RATCHET / ODDS / MICRO - a click on a step steps its value (SHIFT: back), the
 * DATA encoder sets it; LAST - the track's length (SHIFT + LAST: the master length); SCALE / DIR / SHUFFLE - a key
 * picks; MUTE / SOLO - keys 1..10; ROLL - keys 1..10 the voices rolled, 14..16 the rate; PATTERN / BANK - a key
 * picks; SONG - keys append patterns, DATA the last part's repeats (SHIFT + SONG: cleared; SHIFT + 16: STOP at the
 * end); TAP - keys 1..10 play the voices (with REC: recorded). A right click on any knob or switch opens the host's
 * menu for its parameter (MIDI learn, automation); it never changes a value. */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "../SectionZoom.h"
#include "../../common/SwtdToggle.h"
#include "Render.h"
#include <map>
#include <tuple>

namespace hkui
{
class Panel : public juce::Component, private juce::Timer
{
public:
    /* the parameter (or the label) of the control c (tooltips: SwtdHelp.h) */
    static juce::AudioProcessorParameter *tipParam(juce::Component &c, juce::String &label);
    static constexpr int W = 1400, H = 676;
    explicit Panel(HexenkesselProcessor &);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void poll();                                   /* the live parts brought up to date (the timer's work) */
    void mouseDown(const juce::MouseEvent &) override;
    std::vector<szoom::Section> zoomSections() const;
    static juce::Point<float> crashButtonProbe();   /* (for the tests: the middle of the CRASH button) */
    szoom::Sharp sharp;                            /* (the section zoom: the shown section drawn sharp) */

    struct Knob;
    struct Switch;
    struct Btn;
    struct Key;
    struct Led;
    struct Display;
    struct Encoder;
    struct Header;

    /* (for the snapshot tool) */
    enum Fn { F_NONE, F_LAST, F_SCALE, F_DIR, F_SHUFFLE, F_CLEAR, F_MUTE, F_SOLO, F_ROLL, F_RELOAD,
              F_PATTERN, F_BANK, F_SONG, F_TAP, F_ACCENT, F_RATCHET, F_ODDS, F_MICRO, NFN };
    int function() const { return fn; }

private:
    HexenkesselProcessor &proc;
    juce::SharedResourcePointer<dfui::Workers> workers;   /* (all cores make the pictures; stopped with the last window) */
    juce::Image bg;
    float bgScale = 0.0f, lastDensity = 0.0f;
    bool wasMoving = false;
    std::vector<std::unique_ptr<juce::Component>> parts;
    std::vector<Knob *> knobs;
    std::vector<Switch *> switches;
    std::vector<Btn *> buttons;
    std::vector<Key *> keys;                       /* the 16 steps */
    std::vector<Header *> headers;
    Key *playKey = nullptr, *recKey = nullptr, *tempoKey = nullptr;
    Display *display = nullptr;
    Encoder *data = nullptr;
    Led *grLed = nullptr;

    int fn = F_NONE;
    bool shift = false, masterLast = false, globalAcc = false;
    bool shownShift = false;      /* the LEVEL knobs showing their PAN (SHIFT on) */

public:
    void setShiftForTest(bool on) { shift = on; }

private:
    int selStep = -1;                              /* the step RATCHET / ODDS / MICRO edit */
    juce::String msg;
    juce::uint32 msgUntil = 0;
    std::vector<double> taps;
    hk::Pattern snap;                              /* the pattern shown, copied once each poll */

    int shownPattern() const;
    void setPatternParam(int n);
    void editPattern(const std::function<void(hk::Pattern &)> &f);
    void say(const juce::String &s, int ms = 1100);
    void tapTempo();
    void dataTurn(int d);
    void fnPressed(int f);

    void build();
    juce::Image makeBackground(juce::Rectangle<float> area, float sc);
    void timerCallback() override { poll(); }
    void keyPressed(int i);
    float keyLit(int i) const;

    template <typename T, typename... A> T *add(A &&...a)
    {
        auto p = std::make_unique<T>(std::forward<A>(a)...);
        T *raw = p.get();
        addAndMakeVisible(*raw);
        parts.push_back(std::move(p));
        return raw;
    }
};

/* the fonts (Fira Sans) and the switches' pictures, shared by all open windows */
struct Shared {
    Shared();
    juce::Typeface::Ptr semi, bold;
    swtd::ToggleSheet toggles;
};
juce::Font font(float size, bool bold = false);
} // namespace hkui
