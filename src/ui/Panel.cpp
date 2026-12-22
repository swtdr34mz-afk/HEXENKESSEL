/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Panel.h"
#include "../SwtdGesture.h"
#include "Render.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
#include <tuple>

using namespace hk;
using dfui::renderKnob;
using dfui::renderKey;
using dfui::renderRectButton;
using dfui::shadowMargin;

namespace hkui
{
/* The fonts and the switches' pictures: held while a window is open (Shared, through a juce::SharedResourcePointer),
 * let go with the last one - never in statics, which live until the host unloads the plugin's library and are only
 * then torn down (FL Studio hung there on closing, waiting on the system's font service). */
Shared::Shared()
    : semi(juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize)),
      bold(juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize))
{
}

juce::Font font(float size, bool bold)
{
    juce::SharedResourcePointer<Shared> sh;
    return juce::Font(juce::FontOptions(bold ? sh->bold : sh->semi).withHeight(size));
}

namespace
{
const juce::Colour INK(0xff17140e);           /* the print: black on the yellow */
const juce::Colour INK_SOFT(0xff3b3424);      /* the second legends (SHIFT functions) */
const juce::Colour YEL(0xffe2a62a);           /* the print on the night blue */
const juce::Colour YEL_SOFT(0xffb08a3c);
const juce::Colour NIGHT(0xff151a26);
const juce::Colour LED_RED(0xffff3a1a), LED_AMBER(0xffffa11c);
constexpr float KNOB_ARC = 2.618f;            /* +-150 degrees */

/* the layout: 18 knob columns between the cheeks, four rows */
constexpr float X0 = 40.0f, CW = 1320.0f / 18.0f;
/* four rows of sound in the yellow field (the right-hand knobs of a section set a little lower: staggered), and the
 * mixer strip below it in the night blue: each voice's LEVEL */
constexpr float ROW[5] = {108.0f, 172.0f, 236.0f, 300.0f, 386.0f};
constexpr float STAGGER = 12.0f, BAND_TOP = 338.0f;
constexpr float TOP = 40.0f, SECT_BOTTOM = 418.0f;
constexpr float MID = 470.0f;                 /* the function row */
constexpr float KEYS_Y = 566.0f;              /* the keys */
constexpr float STEP_X0 = 306.0f, STEP_DX = 66.0f;

float colX(float c) { return X0 + CW * (c + 0.5f); }
float physScale(juce::Graphics &g) { return g.getInternalContext().getPhysicalPixelScaleFactor(); }

void text(juce::Graphics &g, const juce::String &s, float cx, float cy, float size, juce::Colour c, bool bold = true, float w = 160.0f)
{
    /* (printed larger than set: the small print most, so it reads on a 1080p screen too; squeezed a little, never
       cut, where the place is narrow) */
    size = size < 10.0f ? juce::jmin(12.5f, size * 1.4f) : size < 13.0f ? size * 1.2f : size;
    g.setColour(c);
    auto f = font(size, bold);
    const float tw = juce::GlyphArrangement::getStringWidth(f, s);
    if (tw > w - 4.0f && tw > 0.0f) f = f.withHorizontalScale(juce::jmax(0.7f, (w - 4.0f) / tw));
    g.setFont(f);
    g.drawText(s, juce::Rectangle<float>(cx - w * 0.5f, cy - size, w, size * 2.0f), juce::Justification::centred, false);
}

/* a section: its name, its columns */
struct Section {
    const char *name;
    float c0, cols;
    int inst, inst2;          /* the voice its name selects (two: HIHATS, CYMBALS - the name's halves) */
};
const Section SECTIONS[9] = {
    {"KICK A", 0, 2, I_BD1, -1},  {"KICK B", 2, 1, I_BD2, -1},       {"KESSEL", 3, 3, I_MACH, -1},
    {"SNARE", 6, 2, I_SD, -1},    {"CLAP", 8, 2, I_CP, -1},          {"RIM", 10, 2, I_RS, -1},
    {"HATS", 12, 2, I_CH, I_OH},  {"CYMBALS", 14, 2, I_CR, I_RD},    {"MASTER", 16, 2, -1, -1},
};

/* a control's place: its parameter, column, row; what it is */
enum CtlKind { C_BLACK, C_WHITE, C_SWITCH, C_SELECT, C_HERO };
struct Ctl {
    int param;
    float col;
    int row;
    CtlKind kind;
};
const Ctl CONTROLS[] = {
    /* BASS DRUM 1 */
    {P_BD1_PITCH, 0, 0, C_HERO}, {P_BD1_PDECAY, 1, 0, C_BLACK}, {P_BD1_PAMT, 0, 1, C_BLACK}, {P_BD1_DECAY, 1, 1, C_BLACK},
    {P_BD1_CLICK, 0, 2, C_BLACK}, {P_BD1_SUB, 1, 2, C_BLACK}, {P_BD1_WAVE, 0, 3, C_SWITCH}, {P_BD1_LEVEL, 0.5f, 4, C_WHITE},
    /* BD 2 */
    {P_BD2_PITCH, 2, 0, C_HERO}, {P_BD2_DECAY, 2, 1, C_BLACK}, {P_BD2_TONE, 2, 2, C_BLACK}, {P_BD2_LEVEL, 2, 4, C_WHITE},
    /* MACHINE */
    {P_MA_PITCH, 3, 0, C_HERO}, {P_MA_DETUNE, 4, 0, C_BLACK}, {P_MA_PDECAY, 5, 0, C_BLACK},
    {P_MA_M1, 3, 1, C_BLACK}, {P_MA_M2, 4, 1, C_BLACK}, {P_MA_PAMT, 5, 1, C_BLACK},
    {P_MA_DECAY, 3, 2, C_BLACK}, {P_MA_CLICK, 4, 2, C_BLACK}, {P_MA_NPITCH, 5, 2, C_BLACK},
    {P_MA_NDECAY, 3, 3, C_BLACK}, {P_MA_NLEVEL, 5, 3, C_BLACK}, {P_MA_LEVEL, 4, 4, C_WHITE},
    /* SNARE DRUM */
    {P_SD_PITCH, 6, 0, C_HERO}, {P_SD_DECAY, 7, 0, C_BLACK}, {P_SD_CUTOFF, 6, 1, C_BLACK}, {P_SD_TONE, 7, 1, C_BLACK},
    {P_SD_FMODE, 6, 2, C_SWITCH}, {P_SD_RES, 7, 2, C_SWITCH}, {P_SD_BLEND, 6, 3, C_BLACK}, {P_SD_LEVEL, 6.5f, 4, C_WHITE},
    /* CLAP */
    {P_CP_PITCH, 8, 0, C_HERO}, {P_CP_SUSTAIN, 9, 0, C_BLACK}, {P_CP_CUTOFF, 8, 1, C_BLACK}, {P_CP_RDECAY, 9, 1, C_BLACK},
    {P_CP_REV, 8, 3, C_SWITCH}, {P_CP_FILT, 9, 3, C_SWITCH}, {P_CP_LEVEL, 8.5f, 4, C_WHITE},
    /* RIMSHOT */
    {P_RS_PITCH, 10, 0, C_HERO}, {P_RS_MDECAY, 11, 0, C_BLACK}, {P_RS_CUTOFF, 10, 1, C_BLACK}, {P_RS_RES, 11, 1, C_BLACK},
    {P_RS_MODE, 10, 2, C_SWITCH}, {P_RS_FILT, 11, 2, C_SWITCH}, {P_RS_FMOD, 10, 3, C_BLACK}, {P_RS_LEVEL, 10.5f, 4, C_WHITE},
    /* HIHATS */
    {P_HH_PITCH, 12, 0, C_HERO}, {P_HH_DECAY, 13, 0, C_BLACK}, {P_HH_CUTOFF, 13, 1, C_BLACK},
    {P_HH_MODE, 12, 3, C_SWITCH}, {P_HH_FILT, 13, 3, C_SWITCH},
    {P_OH_LEVEL, 12, 4, C_WHITE}, {P_CH_LEVEL, 13, 4, C_WHITE},
    /* CYMBALS */
    {P_CR_PITCH, 14, 0, C_BLACK}, {P_RD_PITCH, 15, 0, C_BLACK}, {P_CR_DECAY, 14, 1, C_BLACK}, {P_RD_DECAY, 15, 1, C_BLACK},
    {P_CY_SELECT, 14, 2, C_SELECT}, {P_RD_LOOP, 15, 2, C_SWITCH}, {P_CR_LEVEL, 14, 4, C_WHITE}, {P_RD_LEVEL, 15, 4, C_WHITE},
    /* MASTER */
    {P_CO_GAIN, 16, 0, C_BLACK}, {P_CO_BLEND, 17, 0, C_BLACK}, {P_CO_THRESH, 16, 1, C_BLACK}, {P_CO_RATIO, 17, 1, C_BLACK},
    {P_CO_RESP, 16, 2, C_SWITCH}, {P_DRIVE, 16, 3, C_BLACK}, {P_DRIVE_BLEND, 17, 3, C_BLACK}, {P_DJ_FILTER, 16, 4, C_WHITE}, {P_VOLUME, 17, 4, C_WHITE},
};
/* where a control stands: its column, its row (the second column of a section a little lower) */
float sectionStart(float col)
{
    float c0 = 0.0f;
    for (const auto &sc : SECTIONS)
        if (col >= sc.c0 - 0.01f)
            c0 = sc.c0;
    return c0;
}
/* a voice's LEVEL knob: its voice (SHIFT turns it into the voice's PAN); -1 for any other control */
int levelVoice(int p)
{
    switch (p) {
    case P_BD1_LEVEL: return I_BD1;
    case P_BD2_LEVEL: return I_BD2;
    case P_MA_LEVEL: return I_MACH;
    case P_SD_LEVEL: return I_SD;
    case P_CP_LEVEL: return I_CP;
    case P_RS_LEVEL: return I_RS;
    case P_CH_LEVEL: return I_CH;
    case P_OH_LEVEL: return I_OH;
    case P_CR_LEVEL: return I_CR;
    case P_RD_LEVEL: return I_RD;
    default: return -1;
    }
}
juce::Point<float> ctlPos(float col, int row)
{
    float y = ROW[row];
    if (row < 4 && std::fmod(col - sectionStart(col), 2.0f) > 0.5f)
        y += STAGGER;
    return {colX(col), y};
}
/* a switch stands a little left of its column, its positions printed to its right (clear of the section's line) */
juce::Point<float> ctlPlace(const Ctl &c)
{
    auto p = ctlPos(c.col, c.row);
    if (c.kind == C_SWITCH)
        p.x -= std::fmod(c.col - sectionStart(c.col), 2.0f) > 0.5f ? 12.0f : 8.0f;
    return p;
}
float ctlDia(CtlKind k) { return k == C_HERO ? 42.0f : k == C_WHITE ? 34.0f : 30.0f; }

/* the function buttons: the grid at the left (two rows of five), the groups at the right */
struct FnDef {
    int fn;
    const char *label, *shiftLabel;
    float x, y;
};
/* the left block: two rows, the lower one set half a button over (as the knobs are staggered); the groups: each
 * button straight over a step key, four over four (PATTERN .. TAP over 5..8, ACCENT .. MICRO over 9..12, BAR over
 * 13..16) */
constexpr float FX0 = 62.0f, FDX = 42.0f, FROW_A = MID - 24.0f, FROW_B = MID + 22.0f;
constexpr float stepX(int i) { return 306.0f + 66.0f * (float)i; }
const FnDef FNS[] = {
    {Panel::F_NONE, "SHIFT", "", FX0, FROW_A}, {Panel::F_LAST, "LAST", "MASTER", FX0 + FDX, FROW_A},
    {Panel::F_SCALE, "SCALE", "", FX0 + 2 * FDX, FROW_A}, {Panel::F_DIR, "DIR", "", FX0 + 3 * FDX, FROW_A},
    {Panel::F_SHUFFLE, "SHUFFLE", "", FX0 + 4 * FDX, FROW_A},
    {Panel::F_CLEAR, "CLEAR", "ALL", FX0 + 21, FROW_B}, {Panel::F_MUTE, "MUTE", "", FX0 + 21 + FDX, FROW_B},
    {Panel::F_SOLO, "SOLO", "", FX0 + 21 + 2 * FDX, FROW_B}, {Panel::F_ROLL, "ROLL", "", FX0 + 21 + 3 * FDX, FROW_B},
    {Panel::F_RELOAD, "RELOAD", "WRITE", FX0 + 21 + 4 * FDX, FROW_B},
    {Panel::F_PATTERN, "PATTERN", "", stepX(4), MID + 4}, {Panel::F_BANK, "BANK", "", stepX(5), MID + 4},
    {Panel::F_SONG, "SONG", "CLEAR", stepX(6), MID + 4}, {Panel::F_TAP, "TAP", "", stepX(7), MID + 4},
    {Panel::F_ACCENT, "ACCENT", "GLOBAL", stepX(8), MID + 4}, {Panel::F_RATCHET, "RATCHET", "", stepX(9), MID + 4},
    {Panel::F_ODDS, "ODDS", "", stepX(10), MID + 4}, {Panel::F_MICRO, "MICRO", "", stepX(11), MID + 4},
};
constexpr float BAR_X0 = 306.0f + 66.0f * 12.0f, BAR_DX = 66.0f;
} // namespace

/* ========================================================================================= Knob === */
struct Panel::Knob : juce::Component
{
    juce::RangedAudioParameter *param;
    std::unique_ptr<juce::ParameterAttachment> att;
    float d;
    dfui::KnobStyle style;
    uint32_t seed;
    int steps = 0;                 /* a stepped knob (SELECT): its positions */
    float value = 0.0f, dragStart = 0.0f;
    int dragY = 0;
    juce::Image cache;
    float cacheAngle = -100.0f, cacheScale = 0.0f;

    Knob(juce::RangedAudioParameter *p, float cx, float cy, float dia, dfui::KnobStyle st, uint32_t sd, int nSteps = 0)
        : param(p), d(dia), style(st), seed(sd), steps(nSteps)
    {
        float m = shadowMargin(d);
        setBounds(juce::Rectangle<float>(cx - d * 0.5f - m, cy - d * 0.5f - m, d + 2 * m, d + 2 * m).getSmallestIntegerContainer());
        att = std::make_unique<juce::ParameterAttachment>(*param, [this](float v) {
            value = param->convertTo0to1(v);
            repaint();
        });
        att->sendInitialUpdate();
    }
    /* a LEVEL knob's second parameter (its voice's PAN): taken over while SHIFT is on */
    juce::RangedAudioParameter *mainParam = nullptr, *altParam = nullptr;
    void setAlt(bool on)
    {
        if (altParam == nullptr)
            return;
        if (mainParam == nullptr)
            mainParam = param;
        auto *want = on ? altParam : mainParam;
        if (want == param)
            return;
        param = want;
        att = std::make_unique<juce::ParameterAttachment>(*param, [this](float v) {
            value = param->convertTo0to1(v);
            repaint();
        });
        att->sendInitialUpdate();
    }
    float angle() const
    {
        if (steps > 1) {
            /* the detents: the positions spread over 300 degrees */
            int i = juce::jlimit(0, steps - 1, (int)std::lround(value * (float)(steps - 1)));
            return ((float)i / (float)(steps - 1) * 2.0f - 1.0f) * KNOB_ARC;
        }
        return (value * 2.0f - 1.0f) * KNOB_ARC;
    }
    void paint(juce::Graphics &g) override
    {
        const float density = physScale(g);
        float a = angle();
        if (dfui::stale(cache, cacheScale, density) || std::fabs(a - cacheAngle) > 0.004f) {
            const float sc = dfui::madeAt(cache, cacheScale, density);
            cache = renderKnob(d, style, seed, sc, a);
            cacheAngle = a;
            cacheScale = sc;
        }
        float m = shadowMargin(d);
        g.drawImage(cache, juce::Rectangle<float>(0, 0, d + 2 * m, d + 2 * m).withCentre(getLocalBounds().toFloat().getCentre()));
    }
    bool hitTest(int x, int y) override
    {
        return getLocalBounds().toFloat().getCentre().getDistanceFrom({(float)x, (float)y}) < d * 0.58f;
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            /* the host's own menu for this parameter (MIDI learn, automation, ...): never a change of value */
            if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                if (auto *ctx = ed->getHostContext())
                    if (auto menu = ctx->getContextMenuForParameter(param))
                        menu->showNativeMenu(ed->getMouseXYRelative());
            return;
        }
        /* a LEVEL knob with the computer's Shift key held: its voice's PAN, for this turn (like the panel's SHIFT) */
        keyAlt = altParam != nullptr && e.mods.isShiftDown() && (mainParam == nullptr || param == mainParam);
        if (keyAlt)
            setAlt(true);
        dragStart = value;
        dragY = e.getScreenY();
        att->beginGesture();
    }
    bool keyAlt = false;
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        float range = e.mods.isShiftDown() && !keyAlt && altParam == nullptr ? 900.0f : 220.0f;
        float v = juce::jlimit(0.0f, 1.0f, dragStart + (float)(dragY - e.getScreenY()) / range);
        att->setValueAsPartOfGesture(param->convertFrom0to1(v));
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu())
            att->endGesture();
        if (keyAlt) {
            keyAlt = false;
            setAlt(false);
        }
    }
    void mouseDoubleClick(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu())
            att->setValueAsCompleteGesture(param->convertFrom0to1(param->getDefaultValue()));
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        float stepSize = steps > 1 ? 1.0f / (float)(steps - 1) : 0.05f;
        float v = juce::jlimit(0.0f, 1.0f, value + ((swtd::wheelSteps(this, w) * stepSize)) * (steps > 1 ? 1.0f : std::fabs(w.deltaY) * 4.0f));
        att->setValueAsCompleteGesture(param->convertFrom0to1(v));
    }
};

/* ======================================================================================= Switch === */
/* A bat-handle toggle switch, seen from above: its hex nut and washer, the chromed lever leaning up, down or (three
 * positions) standing straight. A click on its upper or lower half moves it there; a three-way one, on its middle,
 * to the middle. */
struct Panel::Switch : juce::Component
{
    juce::RangedAudioParameter *param;
    std::unique_ptr<juce::ParameterAttachment> att;
    int n, pos = 0;
    uint32_t seed;
    static constexpr float SIZE = 1.2f;            /* (the traced switch drawn a fifth larger than modelled) */
    Switch(juce::RangedAudioParameter *p, int positions, float cx, float cy, uint32_t sd) : param(p), n(positions), seed(sd)
    {
        setBounds(juce::Rectangle<float>(cx - 24.0f, cy - 32.0f, 48.0f, 64.0f).getSmallestIntegerContainer());
        att = std::make_unique<juce::ParameterAttachment>(*param, [this](float v) {
            pos = juce::jlimit(0, n - 1, (int)std::lround(param->convertTo0to1(v) * (float)(n - 1)));
            repaint();
        });
        att->sendInitialUpdate();
    }
    void paint(juce::Graphics &g) override
    {
        /* the traced switch (Render.h): made once per position, variant and size, shared by all switches */
        const float want = dfui::bucket(juce::jmin(7.2f, physScale(g) * SIZE));
        if (shownScale <= 0.0f || !dfui::inMotion())
            shownScale = want;
        const int variant = (int)(seed % 3u);
        auto &img = picture(shownScale, pos, n, variant);
        auto c = getLocalBounds().toFloat().getCentre();
        g.drawImage(img, juce::Rectangle<float>(40.0f * SIZE, 54.0f * SIZE).withCentre(c.translated(0.0f, 5.0f * SIZE)));
    }
    float shownScale = 0.0f;
    juce::SharedResourcePointer<Shared> shared;
    const juce::Image &picture(float sc, int position, int positions, int variant)
    {
        auto &cache = shared->toggles;
        auto key = std::make_tuple((int)std::lround(sc * 20.0f), position, positions, variant);
        auto it = cache.find(key);
        if (it == cache.end())
            it = cache.emplace(key, dfui::renderToggle(sc, position, positions, variant, juce::Colour(0xffcf9a22))).first;
        return it->second;
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                if (auto *ctx = ed->getHostContext())
                    if (auto menu = ctx->getContextMenuForParameter(param))
                        menu->showNativeMenu(ed->getMouseXYRelative());
            return;
        }
        float y = e.position.y / (float)getHeight();
        int want = n == 3 ? (y < 0.38f ? 0 : (y > 0.62f ? 2 : 1)) : (y < 0.5f ? 0 : 1);
        if (want == pos && n == 2)
            want = 1 - pos;
        att->setValueAsCompleteGesture(param->convertFrom0to1((float)want / (float)(n - 1)));
    }
};

/* ====================================================================================== Buttons === */
/* a small square tactile button (grey), its legend printed above it on the panel; lit: a red LED in it */
struct Panel::Btn : juce::Component
{
    float w = 26.0f, h = 18.0f;
    uint32_t seed;
    std::function<float()> lit;
    std::function<void()> onDown;
    juce::Image cache;
    float cacheLit = -1.0f, cacheScale = 0.0f, litNow = 0.0f;
    bool round = false;                    /* a round, dark rubber button (the function buttons) */
    Btn(float cx, float cy, uint32_t sd, bool isRound = false) : seed(sd), round(isRound)
    {
        if (round)
            w = h = 22.0f;
        float m = shadowMargin(h) + h * 0.35f;
        setBounds(juce::Rectangle<float>(cx - w * 0.5f - m, cy - h * 0.5f - m, w + 2 * m, h + 2 * m).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        const float density = physScale(g);
        float l = std::round(litNow * 10.0f) / 10.0f;
        if (dfui::stale(cache, cacheScale, density) || l != cacheLit) {
            const float sc = dfui::madeAt(cache, cacheScale, density);
            cache = round ? dfui::renderRoundButton(w, seed, sc, juce::Colours::transparentBlack, LED_RED, l * 0.85f, true)
                          : renderRectButton(w, h, seed, sc, LED_RED, l * 0.85f, false);
            cacheLit = l;
            cacheScale = sc;
        }
        auto ctr = getLocalBounds().toFloat().getCentre();
        g.drawImage(cache, juce::Rectangle<float>((float)cache.getWidth() / cacheScale, (float)cache.getHeight() / cacheScale).withCentre(ctr));
    }
    bool hitTest(int x, int y) override
    {
        auto c = getLocalBounds().toFloat().getCentre();
        return std::fabs((float)x - c.x) < w * 0.65f && std::fabs((float)y - c.y) < h * 0.75f;
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu() && onDown)
            onDown();
    }
    void update()
    {
        float l = lit ? lit() : 0.0f;
        if (std::fabs(l - litNow) > 0.05f) {
            litNow = l;
            repaint();
        }
    }
};

/* ========================================================================================= Keys === */
/* a mechanical key, black or grey; the LED in it: off, dim (a step), full (an accent) */
struct Panel::Key : juce::Component
{
    float w, h;
    uint32_t seed;
    bool dark;
    std::function<float()> lit;
    std::function<void()> onDown;
    juce::Image cache, cacheDown;
    float cacheScale = 0.0f, litNow = 0.0f;
    bool down = false;
    bool glass = false;                    /* a backlit step key: frosted acrylic, the LED's light through all of it */
    juce::Image glassImg;
    float glassLit = -1.0f;
    bool glassDown = false;
    Key(float cx, float cy, float kw, float kh, bool isDark, uint32_t sd) : w(kw), h(kh), seed(sd), dark(isDark)
    {
        float m = shadowMargin(h);
        setBounds(juce::Rectangle<float>(cx - w * 0.5f - m, cy - h * 0.5f - m, w + 2 * m, h + 2 * m).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        const float density = physScale(g);
        if (glass) {
            const float l = std::round(litNow * 16.0f) / 16.0f;
            if (dfui::stale(glassImg, cacheScale, density) || l != glassLit || down != glassDown) {
                const float sc = dfui::madeAt(glassImg, cacheScale, density);
                glassImg = dfui::renderGlowKey(w, h, seed, sc, LED_AMBER, l, down ? 1.0f : 0.0f);
                cacheScale = sc;
                glassLit = l;
                glassDown = down;
            }
            auto ctr = getLocalBounds().toFloat().getCentre();
            g.drawImage(glassImg, juce::Rectangle<float>((float)glassImg.getWidth() / cacheScale, (float)glassImg.getHeight() / cacheScale)
                                       .withCentre(ctr.translated(0.0f, down ? 0.5f : 0.0f)));
            return;
        }
        if (dfui::stale(cache, cacheScale, density)) {
            const float sc = dfui::bucket(density);
            cache = renderKey(w, h, seed, sc, dark, 0.0f);
            cacheDown = renderKey(w, h, seed, sc, dark, 1.0f);
            cacheScale = sc;
        }
        auto ctr = getLocalBounds().toFloat().getCentre();
        const auto &img = down ? cacheDown : cache;
        g.drawImage(img, juce::Rectangle<float>((float)img.getWidth() / cacheScale, (float)img.getHeight() / cacheScale).withCentre(ctr.translated(0.0f, down ? 0.6f : 0.0f)));
        /* the LED: a small window at the cap's back edge, the light through the plastic around it */
        auto r = juce::Rectangle<float>(7.0f, 3.6f).withCentre({ctr.x, ctr.y - h * 0.5f + 6.0f + (down ? 0.6f : 0.0f)});
        if (litNow > 0.02f) {
            g.setColour(LED_RED.withAlpha(0.16f * litNow));
            g.fillEllipse(r.expanded(5.0f, 4.0f));
            g.setColour(LED_RED.withMultipliedBrightness(0.55f + 0.45f * litNow).withAlpha(0.6f + 0.4f * litNow));
            g.fillRoundedRectangle(r, 1.2f);
            g.setColour(juce::Colour(0xffffd2b8).withAlpha(0.7f * litNow * litNow));
            g.fillRoundedRectangle(r.reduced(1.6f, 0.9f), 0.8f);
        } else {
            g.setColour(dark ? juce::Colour(0xff2a1712) : juce::Colour(0xff8a6e66));
            g.fillRoundedRectangle(r, 1.2f);
        }
    }
    bool hitTest(int x, int y) override
    {
        auto c = getLocalBounds().toFloat().getCentre();
        return std::fabs((float)x - c.x) < w * 0.55f && std::fabs((float)y - c.y) < h * 0.55f;
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        down = true;
        repaint();
        if (onDown)
            onDown();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        down = false;
        repaint();
    }
    void update()
    {
        float l = lit ? lit() : 0.0f;
        if (std::fabs(l - litNow) > 0.03f) {
            litNow = l;
            repaint();
        }
    }
};

/* ========================================================================================== LEDs === */
struct Panel::Led : juce::Component
{
    std::function<float()> level;
    float shown = 0.0f;
    Led(float cx, float cy) { setBounds((int)(cx - 10), (int)(cy - 10), 20, 20); }
    void paint(juce::Graphics &g) override
    {
        auto c = getLocalBounds().toFloat().getCentre();
        auto r = juce::Rectangle<float>(6.0f, 6.0f).withCentre(c);
        g.setColour(juce::Colour(0xff1a1612));
        g.fillEllipse(r.expanded(1.4f));
        if (shown > 0.02f) {
            g.setColour(LED_RED.withAlpha(0.22f * shown));
            g.fillEllipse(r.expanded(5.0f));
        }
        g.setColour(juce::Colour(0xff4a1208).interpolatedWith(LED_RED, shown));
        g.fillEllipse(r);
        g.setColour(juce::Colours::white.withAlpha(0.25f + 0.5f * shown));
        g.fillEllipse(juce::Rectangle<float>(1.8f, 1.4f).withCentre(c.translated(-1.2f, -1.3f)));
    }
    void update()
    {
        float l = level ? juce::jlimit(0.0f, 1.0f, level()) : 0.0f;
        if (std::fabs(l - shown) > 0.03f) {
            shown = l;
            repaint();
        }
    }
};

/* ======================================================================================= Display === */
/* three amber seven-segment digits behind smoked glass: the tempo, or what the last touch set */
struct Panel::Display : juce::Component
{
    juce::String shown;
    juce::Image glass;
    float glassScale = 0.0f;
    Display() { setBounds(318, (int)MID - 22, 96, 44); }
    static uint8_t segOf(juce::juce_wchar ch)
    {
        switch (juce::CharacterFunctions::toUpperCase(ch)) {
        case '0': case 'O': return 0x3f;
        case '1': case 'I': return 0x06;
        case '2': case 'Z': return 0x5b;
        case '3': return 0x4f;
        case '4': return 0x66;
        case '5': case 'S': return 0x6d;
        case '6': return 0x7d;
        case '7': return 0x07;
        case '8': return 0x7f;
        case '9': return 0x6f;
        case 'A': return 0x77;
        case 'B': return 0x7c;
        case 'C': return 0x39;
        case 'D': return 0x5e;
        case 'E': return 0x79;
        case 'F': return 0x71;
        case 'G': return 0x3d;
        case 'H': return 0x76;
        case 'J': return 0x1e;
        case 'L': return 0x38;
        case 'N': return 0x54;
        case 'P': return 0x73;
        case 'Q': return 0x67;
        case 'R': return 0x50;
        case 'T': return 0x78;
        case 'U': case 'V': return 0x3e;
        case 'Y': return 0x6e;
        case '-': return 0x40;
        case '_': return 0x08;
        case '=': return 0x48;
        default: return 0;
        }
    }
    static void digit(juce::Graphics &g, juce::Rectangle<float> r, uint8_t m, bool dp)
    {
        const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), t = w * 0.17f, sk = w * 0.12f;
        auto seg = [&](int i, float x0, float y0, float x1, float y1) {
            bool on = (m >> i) & 1;
            juce::Path p;
            bool hor = std::fabs(y1 - y0) < 0.5f;
            float s0 = sk * (1.0f - (y0 - y) / h), s1 = sk * (1.0f - (y1 - y) / h);
            if (hor) {
                p.startNewSubPath(x0 + s0 + t * 0.6f, y0);
                p.lineTo(x0 + s0 + t, y0 - t * 0.5f);
                p.lineTo(x1 + s1 - t, y1 - t * 0.5f);
                p.lineTo(x1 + s1 - t * 0.6f, y1);
                p.lineTo(x1 + s1 - t, y1 + t * 0.5f);
                p.lineTo(x0 + s0 + t, y0 + t * 0.5f);
            } else {
                p.startNewSubPath(x0 + s0, y0 + t * 0.6f);
                p.lineTo(x0 + s0 + t * 0.5f, y0 + t);
                p.lineTo(x1 + s1 + t * 0.5f, y1 - t);
                p.lineTo(x1 + s1, y1 - t * 0.6f);
                p.lineTo(x1 + s1 - t * 0.5f, y1 - t);
                p.lineTo(x0 + s0 - t * 0.5f, y0 + t);
            }
            p.closeSubPath();
            if (on) {
                g.setColour(LED_AMBER.withAlpha(0.25f));
                g.strokePath(p, juce::PathStrokeType(2.2f));
                g.setColour(LED_AMBER);
                g.fillPath(p);
            } else {
                g.setColour(juce::Colour(0xff2a1a08));
                g.fillPath(p);
            }
        };
        float my = y + h * 0.5f;
        seg(0, x, y, x + w, y);
        seg(1, x + w, y, x + w, my);
        seg(2, x + w, my, x + w, y + h);
        seg(3, x, y + h, x + w, y + h);
        seg(4, x, my, x, y + h);
        seg(5, x, y, x, my);
        seg(6, x, my, x + w, my);
        g.setColour(dp ? LED_AMBER : juce::Colour(0xff2a1a08));
        g.fillEllipse(x + w + t * 0.6f, y + h - t * 0.6f, t * 1.1f, t * 1.1f);
    }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        /* the bezel cut in the metal, the smoked window */
        g.setColour(juce::Colour(0xff0b0907));
        g.fillRoundedRectangle(b, 3.0f);
        auto win = b.reduced(3.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1c1510), win.getX(), win.getY(), juce::Colour(0xff0a0705), win.getX(), win.getBottom(), false));
        g.fillRoundedRectangle(win, 2.0f);
        juce::String s = shown.paddedLeft(' ', 3).substring(0, 3);
        for (int i = 0; i < 3; ++i) {
            auto r = juce::Rectangle<float>(win.getX() + 12.0f + (float)i * 25.0f, win.getY() + 7.0f, 15.0f, win.getHeight() - 14.0f);
            digit(g, r, segOf(s[i]), false);
        }
        /* the glass: the lamp's reflection, a smudge */
        const float density = physScale(g);
        if (dfui::stale(glass, glassScale, density)) {
            glassScale = dfui::bucket(density);
            glass = dfui::renderGlass(win.getWidth(), win.getHeight(), glassScale, 909u);
        }
        g.drawImage(glass, win);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawLine(win.getX() + 2.0f, win.getY() + 0.8f, win.getRight() - 2.0f, win.getY() + 0.8f, 0.8f);
    }
    void show(const juce::String &s)
    {
        if (s != shown) {
            shown = s;
            repaint();
        }
    }
};

/* ======================================================================================= Encoder === */
/* DATA: an endless encoder (black, knurled); a turn is a step every few pixels */
struct Panel::Encoder : juce::Component
{
    float d = 44.0f, turns = 0.0f;
    int dragY = 0, acc = 0;
    std::function<void(int)> onTurn;
    juce::Image cache;
    float cacheAngle = -100.0f, cacheScale = 0.0f;
    Encoder(float cx, float cy)
    {
        float m = shadowMargin(d);
        setBounds(juce::Rectangle<float>(cx - d * 0.5f - m, cy - d * 0.5f - m, d + 2 * m, d + 2 * m).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        const float density = physScale(g);
        float a = turns * 0.26f;
        if (dfui::stale(cache, cacheScale, density) || std::fabs(a - cacheAngle) > 0.004f) {
            const float sc = dfui::madeAt(cache, cacheScale, density);
            cache = renderKnob(d, dfui::KS_ENCODER, 4242u, sc, a);
            cacheAngle = a;
            cacheScale = sc;
        }
        float m = shadowMargin(d);
        g.drawImage(cache, juce::Rectangle<float>(0, 0, d + 2 * m, d + 2 * m).withCentre(getLocalBounds().toFloat().getCentre()));
    }
    /* only the wheel takes the mouse, not its shadow margin (it covered the buttons around it) */
    bool hitTest(int x, int y) override { return getLocalBounds().toFloat().getCentre().getDistanceFrom({(float)x, (float)y}) < d * 0.6f; }
    void turn(int s)
    {
        turns += (float)s;
        repaint();
        if (onTurn)
            onTurn(s);
    }
    std::function<void()> onMenu;   /* a right click: the host's menu */
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu() && onMenu) onMenu();
        dragY = e.getScreenY();
        acc = 0;
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu())
            return;
        int dy = dragY - e.getScreenY();
        const int px = e.mods.isShiftDown() ? 14 : 6;
        while (dy - acc >= px)
            acc += px, turn(1);
        while (dy - acc <= -px)
            acc -= px, turn(-1);
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override { turn(swtd::wheelSteps(this, w)); }
};

/* ==================================================================================== the names === */
/* a section's name (yellow on the night-blue band): the voice selected shows yellow with dark letters (a click on it zooms the section) */
struct Panel::Header : juce::Component
{
    HexenkesselProcessor &proc;
    int inst, inst2;
    juce::String name;
    bool sel = false, sel2 = false;
    float hitGlow = 0.0f;
    Header(HexenkesselProcessor &p, const Section &s) : proc(p), inst(s.inst), inst2(s.inst2), name(s.name)
    {
        float x0 = X0 + CW * s.c0, w = CW * s.cols;
        setBounds(juce::Rectangle<float>(x0 + 3.0f, TOP + 2.0f, w - 6.0f, 20.0f).getSmallestIntegerContainer());
        /* (a click on the name zooms: the section zoom's tab is over it; a section of two voices has a button for
           each instead, the zoom's magnifier between them) */
        setInterceptsMouseClicks(inst2 >= 0, false);
        if (inst2 >= 0)
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    std::function<void(int)> onPick;
    juce::Rectangle<float> half(bool right) const
    {
        auto b = getLocalBounds().toFloat();
        const float gap = 13.0f;
        return right ? b.withLeft(b.getCentreX() + gap) : b.withRight(b.getCentreX() - gap);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (inst2 < 0 || e.mods.isPopupMenu() || !onPick)
            return;
        if (half(false).contains(e.position))
            onPick(inst);
        else if (half(true).contains(e.position))
            onPick(inst2);
    }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        auto draw = [&](juce::Rectangle<float> r, const juce::String &s, bool on) {
            if (on) {
                g.setColour(YEL);
                g.fillRoundedRectangle(r.reduced(2.0f, 2.0f), 2.0f);
            }
            text(g, s, r.getCentreX(), r.getCentreY() + 0.5f, 12.5f, on ? NIGHT : YEL, true, r.getWidth());
        };
        if (inst2 < 0)
            draw(b, name, sel);
        else {
            /* two voices: a button for each (the selected one lit, the other outlined), the magnifier between */
            const bool hats = inst == I_CH;
            for (int k = 0; k < 2; ++k) {
                auto r = half(k == 1);
                const bool on = k == 0 ? sel : sel2;
                if (on) {
                    g.setColour(YEL);
                    g.fillRoundedRectangle(r.reduced(1.0f, 2.0f), 2.0f);
                } else {
                    g.setColour(YEL.withAlpha(0.55f));
                    g.drawRoundedRectangle(r.reduced(1.5f, 2.5f), 2.0f, 1.0f);
                }
                text(g, k == 0 ? (hats ? "CLOSED" : "CRASH") : (hats ? "OPEN" : "RIDE"), r.getCentreX(), r.getCentreY() + 0.5f, 10.0f,
                     on ? NIGHT : YEL, true, r.getWidth() - 2.0f);
            }
            const float d = 9.0f;
            juce::Point<float> c(b.getCentreX() - 1.0f, b.getCentreY() - 1.0f);
            g.setColour(YEL.withAlpha(0.85f));
            g.drawEllipse(juce::Rectangle<float>(d, d).withCentre(c), 1.4f);
            g.drawLine(c.x + d * 0.36f, c.y + d * 0.36f, c.x + d * 0.75f, c.y + d * 0.75f, 1.8f);
        }
    }
    void update()
    {
        int s = proc.selInst.load();
        bool a = s == inst, b = inst2 >= 0 && s == inst2;
        if (a != sel || b != sel2) {
            sel = a;
            sel2 = b;
            repaint();
        }
    }
};

/* =========================================================================================== Panel === */
Panel::Panel(HexenkesselProcessor &p) : proc(p)
{
    setSize(W, H);
    build();
    snap = proc.patternCopy(shownPattern());
    poll();
    startTimerHz(30);
}

Panel::~Panel() { stopTimer(); }

int Panel::shownPattern() const { return stepOf(P_PATTERN, proc.param(P_PATTERN)->getValue()); }

void Panel::setPatternParam(int n)
{
    auto *p = proc.param(P_PATTERN);
    swtd::gestureBegin(p);
    p->setValueNotifyingHost(valueOf(P_PATTERN, juce::jlimit(0, NPATTERN - 1, n)));
    swtd::gestureEnd(p);
}

void Panel::editPattern(const std::function<void(Pattern &)> &f)
{
    int i = shownPattern();
    Pattern pt = proc.patternCopy(i);
    f(pt);
    proc.setPattern(i, pt);
    snap = pt;
}

void Panel::say(const juce::String &s, int ms)
{
    msg = s;
    msgUntil = juce::Time::getMillisecondCounter() + (juce::uint32)ms;
    if (display)
        display->show(s);
}

void Panel::tapTempo()
{
    double now = juce::Time::getMillisecondCounterHiRes();
    if (!taps.empty() && now - taps.back() > 2000.0)
        taps.clear();
    taps.push_back(now);
    if (taps.size() > 5)
        taps.erase(taps.begin());
    if (taps.size() >= 2) {
        double bpm = 60000.0 * (double)(taps.size() - 1) / (taps.back() - taps.front());
        bpm = juce::jlimit(30.0, 300.0, bpm);
        auto *t = proc.param(P_TEMPO);
        proc.ownTempo.store(true);
        swtd::gestureBegin(t);
        t->setValueNotifyingHost(bpmToValue((float)bpm));
        swtd::gestureEnd(t);
        say(juce::String((int)std::lround(bpm)));
    }
}

static juce::String twoDigits(int v) { return juce::String(v).paddedLeft('0', 2); }

/* DATA: the tempo; or the value of what is lit */
void Panel::dataTurn(int d)
{
    const int sel = proc.selInst.load();
    if ((fn == F_RATCHET || fn == F_ODDS || fn == F_MICRO) && selStep >= 0) {
        editPattern([&](Pattern &p) {
            Step &st = p.s[sel][selStep];
            if (fn == F_RATCHET)
                st.rep = (uint8_t)juce::jlimit(1, 8, (int)st.rep + d);
            else if (fn == F_ODDS)
                st.odds = (uint8_t)juce::jlimit(0, NODDS - 1, (int)st.odds + d);
            else
                st.shift = (int8_t)juce::jlimit(-50, 50, (int)st.shift + d * 5);
        });
        const Step &st = snap.s[sel][selStep];
        say(fn == F_RATCHET ? "r " + juce::String(st.rep) : fn == F_ODDS ? juce::String(ODDS_NAME[st.odds]).removeCharacters("/%") : juce::String(st.shift));
        return;
    }
    if (fn == F_SONG) {
        auto s = proc.songCopy();
        if (!s.empty()) {
            int last = (int)s.size() - 1;
            proc.songSetRepeats(last, s[(size_t)last].repeats + d);
            say("r " + juce::String(juce::jlimit(1, 9, s[(size_t)last].repeats + d)));
        }
        return;
    }
    if (fn == F_LAST) {
        editPattern([&](Pattern &p) {
            if (masterLast)
                p.master = (uint8_t)juce::jlimit(1, MAXSTEP, (int)p.master + d);
            else
                p.t[sel].len = (uint8_t)juce::jlimit(1, MAXSTEP, (int)p.t[sel].len + d);
        });
        say((masterLast ? "M" : "L") + twoDigits(masterLast ? snap.master : snap.t[sel].len));
        return;
    }
    if (fn == F_PATTERN) {
        setPatternParam(shownPattern() + d);
        say("P" + twoDigits(shownPattern() % 16 + 1));
        return;
    }
    /* the tempo: a BPM a step (SHIFT: a tenth) */
    auto *t = proc.param(P_TEMPO);
    proc.ownTempo.store(true);
    float bpm = bpmOf(t->getValue()) + (float)d * (shift ? 0.1f : 1.0f);
    swtd::gestureTouch(this, t);   /* (one automation move per turn, not one per step) */
    t->setValueNotifyingHost(bpmToValue(juce::jlimit(30.0f, 300.0f, bpm)));
    say(juce::String((int)std::lround(bpmOf(t->getValue()))), 600);
}

void Panel::fnPressed(int f)
{
    const int sel = proc.selInst.load();
    const bool sh = shift;
    shift = false;
    switch (f) {
    case F_CLEAR:
        if (sh) {
            editPattern([](Pattern &p) {
                for (auto &t : p.s)
                    for (auto &s : t)
                        s = Step();
                for (auto &a : p.gacc)
                    a = false;
            });
            say("CLR");
        } else {
            editPattern([&](Pattern &p) {
                for (auto &s : p.s[sel])
                    s = Step();
            });
            say("CL" + juce::String(sel + 1).substring(0, 1));
        }
        fn = F_NONE;
        return;
    case F_RELOAD:
        if (sh) {
            proc.writePattern(shownPattern());
            say("WRI");
        } else {
            proc.reloadPattern(shownPattern());
            snap = proc.patternCopy(shownPattern());
            say("RLD");
        }
        fn = F_NONE;
        return;
    case F_SONG:
        if (sh) {
            proc.songClear();
            say("S 0");
            return;
        }
        proc.songMode = !proc.songMode.load();
        fn = proc.songMode.load() ? F_SONG : F_NONE;
        say(proc.songMode.load() ? "S" + twoDigits((int)proc.songCopy().size()) : "PAT");
        return;
    case F_ACCENT:
        if (sh) {
            globalAcc = !(fn == F_ACCENT && globalAcc);
            fn = globalAcc ? F_ACCENT : F_NONE;
            say(globalAcc ? "GAC" : "");
            return;
        }
        globalAcc = false;
        break;
    case F_LAST:
        masterLast = sh;
        if (fn != F_LAST || masterLast) {
            fn = F_LAST;
            say((masterLast ? "M" : "L") + twoDigits(masterLast ? snap.master : snap.t[sel].len));
            return;
        }
        break;
    case F_ROLL:
        if (sh) {
            proc.rollRate = (proc.rollRate.load() + 1) % 3;
            static const char *R[3] = {"8", "16", "32"};
            say(R[proc.rollRate.load()]);
            return;
        }
        if (fn != F_ROLL && proc.rollMask.load() == 0)
            proc.rollMask = 1u << sel;
        proc.rollOn = fn != F_ROLL;
        break;
    default:
        break;
    }
    fn = fn == f ? F_NONE : f;
    if (f == F_ROLL)
        proc.rollOn = fn == F_ROLL;
    if (fn == F_SCALE)
        say(SCALE_NAME[snap.t[sel].scale]);
    else if (fn == F_DIR)
        say(DIR_NAME[snap.t[sel].dir]);
    else if (fn == F_SHUFFLE)
        say("SH" + juce::String(snap.t[sel].shuffle + 1));
    else if (fn == F_PATTERN)
        say("P" + twoDigits(shownPattern() % 16 + 1));
    else if (fn == F_BANK)
        say("B" + twoDigits(proc.bank.load() + 1));
    if (fn != F_RATCHET && fn != F_ODDS && fn != F_MICRO)
        selStep = -1;
}

void Panel::keyPressed(int i)
{
    const int sel = proc.selInst.load();
    const int bar = proc.bar.load();
    const int step = bar * 16 + i;
    if (shift && i < NINST && fn != F_SONG) {
        /* SHIFT + 1..10: the voice */
        shift = false;
        proc.selInst = i;
        proc.hit(i, 0.85f, false);
        say(INST_SHORT[i]);
        return;
    }
    switch (fn) {
    case F_TAP:
        if (i < NINST) {
            proc.hit(i, 1.0f, false);
            proc.selInst = i;
        }
        return;
    case F_MUTE:
    case F_SOLO:
        if (i < NINST) {
            auto &m = fn == F_MUTE ? proc.muteMask : proc.soloMask;
            m = m.load() ^ (1u << i);
        }
        return;
    case F_ROLL:
        if (i < NINST)
            proc.rollMask = proc.rollMask.load() ^ (1u << i);
        else if (i >= 13)
            proc.rollRate = i - 13;
        return;
    case F_PATTERN:
        setPatternParam(proc.bank.load() * 16 + i);
        say("P" + twoDigits(i + 1));
        return;
    case F_BANK:
        proc.bank = i;
        fn = F_PATTERN;
        say("B" + twoDigits(i + 1));
        return;
    case F_SONG:
        if (shift && i == 15) {
            shift = false;
            proc.songStop = !proc.songStop.load();
            say(proc.songStop.load() ? "STP" : "LP");
            return;
        }
        proc.songAppend(proc.bank.load() * 16 + i);
        say("S" + twoDigits((int)proc.songCopy().size()));
        return;
    case F_LAST:
        editPattern([&](Pattern &p) {
            if (masterLast)
                p.master = (uint8_t)(step + 1);
            else
                p.t[sel].len = (uint8_t)(step + 1);
        });
        say((masterLast ? "M" : "L") + twoDigits(step + 1));
        fn = F_NONE;
        return;
    case F_SCALE:
        if (i < NSCALE) {
            editPattern([&](Pattern &p) { p.t[sel].scale = (uint8_t)i; });
            say(SCALE_NAME[i]);
            fn = F_NONE;
        }
        return;
    case F_DIR:
        if (i < NDIR) {
            editPattern([&](Pattern &p) { p.t[sel].dir = (uint8_t)i; });
            say(DIR_NAME[i]);
            fn = F_NONE;
        }
        return;
    case F_SHUFFLE:
        if (i < 8) {
            editPattern([&](Pattern &p) { p.t[sel].shuffle = (uint8_t)i; });
            say("SH" + juce::String(i + 1));
            fn = F_NONE;
        }
        return;
    case F_ACCENT:
        editPattern([&](Pattern &p) {
            if (globalAcc)
                p.gacc[step] = !p.gacc[step];
            else {
                Step &s = p.s[sel][step];
                s.f = (uint8_t)((s.f & S_ACC) ? (s.f & ~S_ACC) : (s.f | S_ACC | S_ON));
            }
        });
        return;
    case F_RATCHET:
    case F_ODDS:
    case F_MICRO: {
        /* the step chosen: its value one further (SHIFT: one back), a step set on if it was off */
        const bool back = shift;
        shift = false;
        selStep = step;
        editPattern([&](Pattern &p) {
            Step &s = p.s[sel][step];
            s.f |= S_ON;
            if (fn == F_RATCHET)
                s.rep = (uint8_t)(back ? (s.rep <= 1 ? 8 : s.rep - 1) : (s.rep >= 8 ? 1 : s.rep + 1));
            else if (fn == F_ODDS)
                s.odds = (uint8_t)(back ? (s.odds == 0 ? NODDS - 1 : s.odds - 1) : (s.odds + 1) % NODDS);
            else
                s.shift = (int8_t)(back ? (s.shift <= -50 ? 50 : s.shift - 10) : (s.shift >= 50 ? -50 : s.shift + 10));
        });
        const Step &st = snap.s[sel][step];
        say(fn == F_RATCHET ? "r " + juce::String(st.rep) : fn == F_ODDS ? juce::String(ODDS_NAME[st.odds]).removeCharacters("/%") : juce::String(st.shift));
        return;
    }
    default:
        editPattern([&](Pattern &p) {
            Step &s = p.s[sel][step];
            if (s.f & S_ON)
                s = Step();
            else
                s.f = S_ON;
        });
        return;
    }
}

/* what a key's LED shows: by the function lit */
float Panel::keyLit(int i) const
{
    const int sel = proc.selInst.load();
    const int bar = proc.bar.load();
    const int step = bar * 16 + i;
    const bool blink = (juce::Time::getMillisecondCounter() / 220) % 2 == 0;
    switch (fn) {
    case F_TAP: return i < NINST ? juce::jlimit(0.0f, 1.0f, proc.meter[i].load() * 4.0f) : 0.0f;
    case F_MUTE: return i < NINST && ((proc.muteMask.load() >> i) & 1u) ? 1.0f : 0.0f;
    case F_SOLO: return i < NINST && ((proc.soloMask.load() >> i) & 1u) ? 1.0f : 0.0f;
    case F_ROLL:
        if (i < NINST)
            return ((proc.rollMask.load() >> i) & 1u) ? 1.0f : 0.0f;
        return i - 13 == proc.rollRate.load() ? 1.0f : 0.0f;
    case F_PATTERN: {
        int p = proc.bank.load() * 16 + i;
        if (p == shownPattern())
            return 1.0f;
        if (p == proc.patternNow.load() && proc.masterNow.load() >= 0)
            return blink ? 0.6f : 0.1f;
        return 0.0f;
    }
    case F_BANK: return i == proc.bank.load() ? 1.0f : 0.0f;
    case F_SONG: {
        auto s = proc.songCopy();
        if (i < (int)s.size())
            return i == proc.songPartNow.load() && proc.masterNow.load() >= 0 ? 1.0f : 0.3f;
        return 0.0f;
    }
    case F_LAST: {
        int len = masterLast ? snap.master : snap.t[sel].len;
        return step == len - 1 ? 1.0f : (step < len ? 0.15f : 0.0f);
    }
    case F_SCALE: return i == snap.t[sel].scale ? 1.0f : (i < NSCALE ? 0.12f : 0.0f);
    case F_DIR: return i == snap.t[sel].dir ? 1.0f : (i < NDIR ? 0.12f : 0.0f);
    case F_SHUFFLE: return i == snap.t[sel].shuffle ? 1.0f : (i < 8 ? 0.12f : 0.0f);
    default: break;
    }
    /* the steps: on dim, accent full; the play position flips it */
    const Step &s = snap.s[sel][step];
    float v = 0.0f;
    if (fn == F_ACCENT && globalAcc)
        v = snap.gacc[step] ? 1.0f : 0.0f;
    else if (fn == F_ACCENT)
        v = (s.f & S_ON) ? ((s.f & S_ACC) ? 1.0f : 0.15f) : 0.0f;
    else if (fn == F_RATCHET || fn == F_ODDS || fn == F_MICRO) {
        bool set = fn == F_RATCHET ? s.rep > 1 : fn == F_ODDS ? s.odds > 0 : s.shift != 0;
        v = (s.f & S_ON) ? (set ? 1.0f : 0.2f) : 0.0f;
        if (step == selStep && !blink)
            v = 0.0f;
    } else
        v = (s.f & S_ON) ? ((s.f & S_ACC) ? 1.0f : 0.38f) : 0.0f;
    if (step >= snap.t[sel].len && !(fn == F_ACCENT && globalAcc))
        v *= 0.3f;
    int now = proc.stepNow[sel].load();
    if (now == step && proc.patternNow.load() == shownPattern())
        v = v > 0.5f ? 0.15f : 0.75f;
    return v;
}

void Panel::build()
{
    uint32_t seed = 101u;
    /* the knobs and switches of the sections */
    for (const auto &c : CONTROLS) {
        auto pos = ctlPlace(c);
        float cx = pos.x + dfui::jitter(seed, 3) * 0.4f, cy = pos.y + dfui::jitter(seed, 4) * 0.4f;
        auto *prm = proc.param(c.param);
        if (c.kind == C_SWITCH)
            switches.push_back(add<Switch>(prm, PARAMS[c.param].steps, cx, cy + 3.0f, seed));
        else if (c.kind == C_SELECT)
            knobs.push_back(add<Knob>(prm, cx, cy + 2.0f, 30.0f, dfui::KS_BLACK_POINTER, seed, NCYMSET));
        else if (c.kind == C_WHITE) {
            knobs.push_back(add<Knob>(prm, cx, cy + 2.0f, 34.0f, dfui::KS_WHITE_ROUND, seed));
            if (int v = levelVoice(c.param); v >= 0)
                knobs.back()->altParam = proc.param(P_PAN0 + v);
        }
        else if (c.kind == C_HERO)
            knobs.push_back(add<Knob>(prm, cx, cy + 2.0f, ctlDia(C_HERO), dfui::KS_BLACK_POINTER, seed));
        else
            knobs.push_back(add<Knob>(prm, cx, cy + 2.0f, 30.0f, dfui::KS_BLACK_POINTER, seed));
        seed = seed * 1664525u + 1013904223u;
    }
    /* the compressor's gain reduction LED */
    grLed = add<Led>(ctlPos(17, 2).x, ctlPos(17, 2).y + 3.0f);
    grLed->level = [this] { return proc.reduction.load() / 6.0f; };
    for (const auto &s : SECTIONS) {
        headers.push_back(add<Header>(proc, s));
        headers.back()->onPick = [this](int which) {
            proc.selInst = which;
            proc.hit(which, 0.85f, false);
            say(INST_SHORT[which]);
        };
    }

    /* the function buttons */
    for (const auto &f : FNS) {
        auto *b = add<Btn>(f.x, f.y + 6.0f, seed, true);
        seed = seed * 1664525u + 1013904223u;
        int fid = f.fn;
        if (juce::String(f.label) == "SHIFT") {
            b->lit = [this] { return shift ? 1.0f : 0.0f; };
            b->onDown = [this] { shift = !shift; };
        } else {
            b->lit = [this, fid] {
                if (fid == F_SONG)
                    return proc.songMode.load() ? (fn == F_SONG ? 1.0f : 0.4f) : 0.0f;
                if (fid == F_MUTE)
                    return fn == F_MUTE ? 1.0f : (proc.muteMask.load() ? 0.3f : 0.0f);
                if (fid == F_SOLO)
                    return fn == F_SOLO ? 1.0f : (proc.soloMask.load() ? 0.3f : 0.0f);
                return fn == fid ? 1.0f : 0.0f;
            };
            b->onDown = [this, fid] { fnPressed(fid); };
        }
        buttons.push_back(b);
    }
    /* the BAR buttons */
    for (int i = 0; i < 4; ++i) {
        auto *b = add<Btn>(BAR_X0 + BAR_DX * (float)i, MID + 10.0f, seed + (uint32_t)i * 31u, true);
        b->lit = [this, i] {
            if (proc.bar.load() == i)
                return 1.0f;
            int m = proc.masterNow.load();
            return m >= 0 && m / 16 == i ? 0.3f : 0.0f;
        };
        b->onDown = [this, i] {
            proc.bar = i;
            say("BR" + juce::String(i + 1));
        };
        buttons.push_back(b);
    }
    display = add<Display>();
    data = add<Encoder>(482.0f, MID + 2.0f);
    data->onTurn = [this](int d) { dataTurn(d); };
    data->onMenu = [this] {   /* (DATA is the tempo) */
        if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
            if (auto *ctx = ed->getHostContext())
                if (auto menu = ctx->getContextMenuForParameter(proc.param(P_TEMPO))) menu->showNativeMenu(ed->getMouseXYRelative());
    };

    /* the transport keys, the 16 step keys (black and grey in fours) */
    playKey = add<Key>(97.0f, KEYS_Y, 44.0f, 44.0f, false, 501u);
    playKey->lit = [this] { return proc.internalPlaying() || proc.hostPlaying.load() ? 1.0f : 0.0f; };
    playKey->onDown = [this] { proc.setInternalPlay(!proc.internalPlaying()); };
    recKey = add<Key>(151.0f, KEYS_Y, 44.0f, 44.0f, false, 502u);
    recKey->lit = [this] { return proc.recording.load() ? 1.0f : 0.0f; };
    recKey->onDown = [this] {
        if (shift) {
            shift = false;
            proc.unquantized = !proc.unquantized.load();
            say(proc.unquantized.load() ? "UNQ" : "QNT");
            return;
        }
        proc.recording = !proc.recording.load();
        if (proc.recording.load() && fn == F_NONE)
            fn = F_TAP;
    };
    tempoKey = add<Key>(205.0f, KEYS_Y, 44.0f, 44.0f, false, 503u);
    tempoKey->lit = [this] {
        if (!(proc.internalPlaying() || proc.hostPlaying.load()))
            return 0.0f;
        int m = proc.masterNow.load();
        return m >= 0 && m % 4 == 0 ? 0.8f : 0.0f;
    };
    tempoKey->onDown = [this] { tapTempo(); };
    for (int i = 0; i < 16; ++i) {
        bool dark = (i / 4) % 2 == 0;
        auto *k = add<Key>(STEP_X0 + STEP_DX * (float)i, KEYS_Y, 48.0f, 44.0f, dark, 600u + (uint32_t)i * 13u);
        k->glass = true;
        k->lit = [this, i] { return keyLit(i); };
        k->onDown = [this, i] { keyPressed(i); };
        keys.push_back(k);
    }
}

void Panel::poll()
{
    /* the window has come to rest: everything made again at its new size */
    const bool moving = sharp.moving || dfui::inMotion();
    if (wasMoving && !moving)
        repaint();
    wasMoving = moving;
    /* SHIFT: the LEVEL knobs turn the voices' PAN, their legends read PAN */
    if (shift != shownShift) {
        shownShift = shift;
        for (auto *k : knobs)
            k->setAlt(shift);
        bg = {};
        sharp.cache = {};
        repaint();
    }
    const int sh = shownPattern();
    snap = proc.patternCopy(sh);
    for (auto *h : headers)
        h->update();
    for (auto *b : buttons)
        b->update();
    for (auto *k : keys)
        k->update();
    playKey->update();
    recKey->update();
    tempoKey->update();
    grLed->update();
    if (juce::Time::getMillisecondCounter() > msgUntil) {
        /* the display at rest: the tempo (the host's, when it plays) */
        display->show(juce::String((int)std::lround(bpmOf(proc.param(P_TEMPO)->getValue()))));
    }
}

juce::Image Panel::makeBackground(juce::Rectangle<float> area, float sc)
{
    /* where hands go: the knobs, the keys, the function row */
    std::vector<juce::Point<float>> hot;
    for (auto *k : knobs)
        hot.push_back(k->getBounds().toFloat().getCentre());
    for (auto *k : keys)
        hot.push_back(k->getBounds().toFloat().getCentre());
    for (auto *b : buttons)
        hot.push_back(b->getBounds().toFloat().getCentre());
    /* the coat: yellow inside the sections' frame, night blue around it (the names, the deck) */
    auto &zn = dfui::faceZones();
    zn.x0 = X0;
    zn.y0 = TOP + 24.0f;
    zn.x1 = X0 + CW * 18.0f;
    zn.y1 = BAND_TOP;
    juce::Image bg = dfui::renderFace((float)W, (float)H, sc, hot, area);
    dfui::addFingerprints(bg, sc, {{318, 540}, {612, 430}, {1060, 548}, {205, 352}, {980, 140}, {700, 355}, {1250, 430}, {470, 205},
                                   {150, 545}, {880, 552}, {1300, 470}, {420, 330}, {760, 128}, {1150, 260}}, 77u, area.getTopLeft());

    /* the print, on its own layer: then rubbed thin where hands go, as screen print wears */
    juce::Image ink(juce::Image::ARGB, bg.getWidth(), bg.getHeight(), true);
    {
        juce::Graphics g(ink);
        g.addTransform(juce::AffineTransform::translation(-area.getX(), -area.getY()).scaled(sc));
        const float L0 = X0, L1 = X0 + CW * 18.0f;
        g.setColour(INK);
        /* the frame of the sections: a line under the names, one between each */
        g.drawLine(L0, TOP + 24.0f, L1, TOP + 24.0f, 1.3f);
        g.drawLine(L0, TOP, L1, TOP, 1.3f);
        g.setColour(YEL.withAlpha(0.7f));
        g.drawLine(L0, SECT_BOTTOM, L1, SECT_BOTTOM, 1.2f);
        g.setColour(INK);
        for (int i = 0; i <= 9; ++i) {
            float x = i < 9 ? X0 + CW * SECTIONS[i].c0 : L1;
            g.drawLine(x, TOP + 24.0f, x, BAND_TOP, 1.3f);
            g.setColour(YEL.withAlpha(0.45f));
            g.drawLine(x, BAND_TOP + 6.0f, x, SECT_BOTTOM - 4.0f, 1.0f);
            g.setColour(INK);
            g.setColour(YEL.withAlpha(0.7f));
            g.drawLine(x, TOP + 3.0f, x, TOP + 21.0f, 1.1f);
            g.setColour(INK);
        }
        /* the legends over the controls */
        for (const auto &c : CONTROLS) {
            const ParamDef &d = PARAMS[c.param];
            auto pos = ctlPlace(c);
            float cx = pos.x, cy = pos.y;
            const bool band = c.row == 4;
            g.setColour(band ? YEL : INK);
            /* (the SELECT's legend under it: its numbers take the place above) */
            text(g, shownShift && levelVoice(c.param) >= 0 ? "PAN" : d.label, ctlPos(c.col, c.row).x, c.kind == C_SELECT ? cy + 38.0f : cy - ctlDia(c.kind) * 0.5f - 14.0f, 8.8f, band ? YEL : INK, true, CW - 2.0f);
            g.setColour(band ? YEL : INK);
            if (c.kind == C_SWITCH) {
                /* the switch's positions: the first above, the last below, the middle to its side */
                const float side = 1.0f;
                juce::String first = d.choices ? d.choices[0] : "OFF", last = d.choices ? d.choices[d.steps - 1] : "ON";
                if (d.kind == K_ONOFF)
                    first = "OFF", last = "ON";
                text(g, first, cx + side * 31.0f, cy - 9.0f, 7.6f, INK_SOFT, true, 44.0f);
                text(g, last, cx + side * 31.0f, cy + 15.0f, 7.6f, INK_SOFT, true, 44.0f);
                if (d.steps == 3)
                    text(g, d.choices[1], cx + side * 32.0f, cy + 3.0f, 7.6f, INK_SOFT, true, 44.0f);
            } else if (c.kind == C_SELECT) {
                /* the ten detents' numbers */
                for (int k = 0; k < NCYMSET; ++k) {
                    float a = ((float)k / 9.0f * 2.0f - 1.0f) * KNOB_ARC;
                    text(g, juce::String(k + 1), cx + std::sin(a) * 23.0f, cy + 2.0f - std::cos(a) * 24.0f, 6.6f, INK, true, 16.0f);
                }
            } else {
                /* the scale: ticks around the knob */
                float r0 = ctlDia(c.kind) * 0.5f + (c.kind == C_WHITE ? 3.0f : 3.5f);
                for (int k = 0; k <= 10; ++k) {
                    float a = ((float)k / 10.0f * 2.0f - 1.0f) * KNOB_ARC;
                    float r1 = r0 + ((k == 0 || k == 5 || k == 10) ? 3.4f : 2.2f);
                    g.drawLine(cx + std::sin(a) * r0, cy + 2.0f - std::cos(a) * r0, cx + std::sin(a) * r1, cy + 2.0f - std::cos(a) * r1, 0.8f);
                }
            }
        }
        text(g, "GR", ctlPos(17, 2).x, ctlPos(17, 2).y - 20.0f, 8.8f, INK, true);

        /* the function row: its frames, the legends above each button (SHIFT's below) */
        g.setColour(YEL);
        auto frame = [&](juce::Rectangle<float> r) { g.drawRoundedRectangle(r, 2.5f, 1.2f); };
        frame({40.0f, MID - 46.0f, 230.0f, 98.0f});
        /* the groups over the steps: a bracket under each four, its ends turned up */
        for (int gi = 0; gi < 3; ++gi) {
            float x0 = stepX(4 + gi * 4) - 26.0f, x1 = stepX(7 + gi * 4) + 26.0f, yb = MID + 32.0f;
            g.drawLine(x0, yb, x1, yb, 1.2f);
            g.drawLine(x0, yb, x0, yb - 6.0f, 1.2f);
            g.drawLine(x1, yb, x1, yb - 6.0f, 1.2f);
        }
        for (const auto &f : FNS) {
            text(g, f.label, f.x, f.y - 12.0f, 8.2f, YEL, true, f.x > 300.0f ? 62.0f : 44.0f);
            if (f.shiftLabel[0]) {
                /* the SHIFT legends: in a box, as the second function printed */
                auto r = juce::Rectangle<float>(40.0f, 8.0f).withCentre({f.x, f.y + 23.0f});
                text(g, f.shiftLabel, r.getCentreX(), r.getCentreY(), 7.0f, YEL_SOFT, true, 48.0f);
            }
        }
        for (int i = 0; i < 4; ++i)
            text(g, "BAR " + juce::String(i + 1), BAR_X0 + BAR_DX * (float)i, MID - 8.0f, 8.2f, YEL, true, 60.0f);
        text(g, "DATA", 482.0f, MID - 34.0f, 8.8f, YEL, true);
        text(g, "TEMPO / VALUE", 366.0f, MID - 34.0f, 8.2f, YEL, true, 110.0f);

        /* the keys: their frame, their numbers above, the voices and the second functions below */
        frame({40.0f, KEYS_Y - 38.0f, 222.0f, 94.0f});
        const char *TR[3] = {"START / STOP", "REC", "TAP TEMPO"};
        const char *TR2[3] = {"", "UNQUANT", ""};
        for (int i = 0; i < 3; ++i) {
            text(g, TR[i], 97.0f + 54.0f * (float)i, KEYS_Y - 30.5f, 7.6f, YEL, true, 62.0f);
            if (TR2[i][0])
                text(g, TR2[i], 97.0f + 54.0f * (float)i, KEYS_Y + 34.0f, 7.0f, YEL_SOFT, true, 62.0f);
        }
        frame({STEP_X0 - 36.0f, KEYS_Y - 38.0f, STEP_DX * 16.0f + 6.0f, 94.0f});
        for (int i = 0; i < 16; ++i) {
            float x = STEP_X0 + STEP_DX * (float)i;
            text(g, juce::String(i + 1), x, KEYS_Y - 30.5f, 8.6f, YEL, true, 30.0f);
            if (i < NINST) {
                auto r = juce::Rectangle<float>(48.0f, 11.0f).withCentre({x, KEYS_Y + 33.0f});
                g.setColour(YEL);
                g.fillRoundedRectangle(r, 1.5f);
                text(g, INST_SHORT[i], x, KEYS_Y + 33.5f, 8.0f, NIGHT, true, 48.0f);
            }
            juce::String sub;
            if (i < NSCALE)
                sub = SCALE_NAME[i];
            juce::String sub2 = i < NDIR ? DIR_NAME[i] : "";
            if (sub.isNotEmpty())
                text(g, sub + (sub2.isNotEmpty() ? "  " + sub2 : ""), x, KEYS_Y + 43.5f, 6.6f, YEL_SOFT, true, 64.0f);
            if (i >= 13)
                text(g, i == 13 ? "ROLL 1/8" : i == 14 ? "1/16" : "1/32", x, KEYS_Y + 43.5f, 6.6f, YEL_SOFT, true, 64.0f);
        }

        /* the maker and the name */
        text(g, "swtdr34mz", 120.0f, H - 34.0f, 12.0f, YEL, true, 200.0f);
        text(g, "ANALOG-STYLE DRUM SYNTHESIZER", 140.0f, H - 20.0f, 6.4f, YEL_SOFT, true, 240.0f);
        {
            g.setFont(font(30.0f, true));
            juce::String a = "HEXEN", b = "KESSEL";
            float wa = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), a);
            g.setFont(font(30.0f, false));
            float wb = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), b);
            float x = 1352.0f - wa - wb, y = H - 48.0f;
            g.setColour(YEL);
            g.setFont(font(30.0f, true));
            g.drawText(a, juce::Rectangle<float>(x, y, wa + 2.0f, 36.0f), juce::Justification::centredLeft, false);
            g.setFont(font(30.0f, false));
            g.drawText(b, juce::Rectangle<float>(x + wa, y, wb + 4.0f, 36.0f), juce::Justification::centredLeft, false);
            g.drawLine(x, H - 13.0f, 1352.0f, H - 13.0f, 1.2f);
        }
    }
    {
        /* the print's wear: thinner where fingers rub (by the keys, the buttons, some knobs), never gone */
        juce::Image::BitmapData bd(ink, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < ink.getHeight(); ++y)
            for (int x = 0; x < ink.getWidth(); ++x) {
                auto c = bd.getPixelColour(x, y);
                if (c.getAlpha() == 0)
                    continue;
                float ux = area.getX() + (float)x / sc, uy = area.getY() + (float)y / sc;
                float n = 0.5f + 0.5f * std::sin(ux * 0.11f + std::sin(uy * 0.07f) * 3.0f) * std::sin(uy * 0.13f + ux * 0.02f);
                int px = (int)(ux * 2.0f), py = (int)(uy * 2.0f);
                float speck = (float)((juce::uint32)((juce::uint32)px * 73856093u ^ (juce::uint32)py * 19349663u) % 1000u) / 1000.0f;
                float keep = 0.9f + 0.1f * n - (speck > 0.996f ? 0.35f : 0.0f);
                bd.setPixelColour(x, y, c.withMultipliedAlpha(juce::jlimit(0.3f, 1.0f, keep)));
            }
    }
    juce::Graphics g(bg);
    g.drawImageAt(ink, 0, 0);
    g.addTransform(juce::AffineTransform::translation(-area.getX(), -area.getY()).scaled(sc));
    /* the dirt that gathers where parts stand on the panel: a dark ring round each knob's foot, a seam round the keys
     * and buttons - uneven, more on one side */
    {
        uint32_t ds = 555u;
        auto ringAt = [&](juce::Point<float> c, float rad, float strength) {
            float j = dfui::jitter(ds, 1), k = dfui::jitter(ds, 2);
            ds = ds * 1664525u + 1013904223u;
            juce::ColourGradient cg(juce::Colour(0x00000000), c.x + j * 2.0f, c.y + k * 2.0f, juce::Colour(0x00000000), c.x + j * 2.0f + rad + 9.0f, c.y, true);
            cg.addColour(rad / (rad + 9.0f), juce::Colour::fromFloatRGBA(0.17f, 0.11f, 0.03f, 0.0f));
            cg.addColour((rad + 1.5f) / (rad + 9.0f), juce::Colour::fromFloatRGBA(0.17f, 0.11f, 0.03f, strength * (0.7f + 0.3f * j)));
            g.setGradientFill(cg);
            g.fillEllipse(juce::Rectangle<float>((rad + 9.0f) * 2.0f, (rad + 9.0f) * 2.0f).withCentre(c.translated(j * 2.0f, k * 2.0f)));
        };
        for (auto *k : knobs) {
            auto b = k->getBounds().toFloat();
            ringAt(b.getCentre(), k->d * 0.5f, 0.32f);
        }
        for (auto *sw : switches)
            ringAt(sw->getBounds().toFloat().getCentre(), 7.6f * Switch::SIZE, 0.16f);
        auto seam = [&](juce::Rectangle<float> r, float strength) {
            for (int i = 0; i < 3; ++i) {
                g.setColour(juce::Colour::fromFloatRGBA(0.16f, 0.1f, 0.03f, strength / (float)(i + 1)));
                g.drawRoundedRectangle(r.expanded(1.0f + 1.6f * (float)i), 3.0f + (float)i, 1.6f);
            }
        };
        for (auto *k : keys)
            seam(juce::Rectangle<float>(k->w, k->h).withCentre(k->getBounds().toFloat().getCentre()), 0.22f);
        for (auto *k : {playKey, recKey, tempoKey})
            seam(juce::Rectangle<float>(k->w, k->h).withCentre(k->getBounds().toFloat().getCentre()), 0.22f);
        for (auto *b : buttons) {
            if (b->round)
                ringAt(b->getBounds().toFloat().getCentre(), b->w * 0.5f + 1.0f, 0.24f);
            else
                seam(juce::Rectangle<float>(b->w, b->h).withCentre(b->getBounds().toFloat().getCentre()), 0.2f);
        }
    }
    /* the scratches, the dust (on the metal, not the cheeks) */
    auto metal = juce::Rectangle<float>(dfui::WOOD, 0.0f, (float)W - 2.0f * dfui::WOOD, (float)H);
    dfui::drawScratches(g, metal, 70, 4321u, true);
    dfui::drawDust(g, metal, 1400, 1234u, sc);
    return bg;
}

void Panel::paint(juce::Graphics &g)
{
    const float density = physScale(g);
    /* (the window being dragged larger or zoomed: everything only stretched until it rests - poll() then has it all
     * made again, sharp) */
    if (sharp.moving || (lastDensity > 0.0f && std::fabs(density - lastDensity) > 0.001f))
        dfui::markMotion();
    lastDensity = density;
    /* (under a zoom the whole picture stays the size it has without it - the rest lies under the shade; only the
     * section is made again, sharp) */
    const float full = dfui::bucket(juce::jlimit(0.5f, 3.0f, sharp.full(density)));
    if (bg.isNull() || (!dfui::inMotion() && std::fabs(full - bgScale) > 0.01f)) {
        bgScale = full;
        bg = makeBackground({0.0f, 0.0f, (float)W, (float)H}, full);
    }
    g.drawImage(bg, getLocalBounds().toFloat());
    sharp.draw(g, density, bgScale, [this](juce::Graphics &zg, float zd) {
        auto part = sharp.r.expanded(4.0f).getIntersection({0.0f, 0.0f, (float)W, (float)H});
        auto img = makeBackground(part, juce::jmin(zd, 6.0f));
        zg.drawImage(img, part);
    }, dfui::inMotion());
}

juce::Point<float> Panel::crashButtonProbe() { return {X0 + CW * 14.0f + 32.0f, TOP + 12.0f}; }

std::vector<szoom::Section> Panel::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (const auto &s : SECTIONS) {
        float x0 = X0 + CW * s.c0, w = CW * s.cols;
        auto area = juce::Rectangle<float>(x0, TOP, w, SECT_BOTTOM - TOP);
        auto tab = s.inst2 >= 0 ? juce::Rectangle<float>(x0 + w * 0.5f - 11.0f, TOP + 3.0f, 22.0f, 18.0f)   /* (the magnifier between the two voices) */
                                : szoom::tabFor(s.name, font(12.5f, true), x0, TOP + 4.0f, 16.0f, juce::Justification::horizontallyCentred, w);
        v.push_back({area, tab});
    }
    return v;
}

/* a click on a section's free space: its voice selected (the hats and the cymbals: by the half) - and played */
void Panel::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu())
        return;
    for (const auto &s : SECTIONS) {
        float x0 = X0 + CW * s.c0, w = CW * s.cols;
        if (s.inst < 0 || !juce::Rectangle<float>(x0, TOP, w, SECT_BOTTOM - TOP).contains(e.position))
            continue;
        int which = s.inst2 >= 0 && e.position.x > x0 + w * 0.5f ? s.inst2 : s.inst;
        proc.selInst = which;
        proc.hit(which, 0.85f, false);
        say(INST_SHORT[which]);
    }
}

juce::AudioProcessorParameter *Panel::tipParam(juce::Component &c, juce::String &label)
{
    if (auto *k = dynamic_cast<Knob *>(&c)) return k->param;
    if (auto *s = dynamic_cast<Switch *>(&c)) return s->param;
    return nullptr;
}

} // namespace hkui
