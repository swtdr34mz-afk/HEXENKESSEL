/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Studio.h"
#include "Panel.h"

using namespace hk;

namespace hkui
{
namespace
{
/* the layout (panel units, 1400 x 676) */
constexpr float TOP = 62.0f, ROW = 39.0f, NAME_X = 14.0f, METER_X = 92.0f, MUTE_X = 104.0f, SOLO_X = 136.0f;
constexpr float GRID_X = 178.0f, CELL = 44.0f, ACC_Y = TOP + NINST * ROW;
constexpr float GRID_B = ACC_Y + 28.0f;
constexpr float LANE_Y = GRID_B + 12.0f, LANE_H = 92.0f;
constexpr float CH_X = 912.0f, CH_W = 474.0f, CH_Y = TOP, KN_W = CH_W / 4.0f, KN_H = 112.0f;
const juce::Colour BG(0xff10141c), PLATE(0xff161b25), LINE(0xff252d3a), TXT(0xffeae2d2), DIMT(0xff858d99);
const juce::Colour AMB(0xffe8b02a), OCH(0xffcf9a22), LOCK(0xfff6d98a), NIGHT(0xff1d2738);

juce::Rectangle<float> cellR(int t, int i) { return {GRID_X + (float)i * CELL + 2.0f, TOP + (float)t * ROW + 3.0f, CELL - 4.0f, ROW - 6.0f}; }
juce::Rectangle<float> accR(int i) { return {GRID_X + (float)i * CELL + 2.0f, ACC_Y + 4.0f, CELL - 4.0f, 18.0f}; }
juce::Rectangle<float> nameR(int t) { return {NAME_X, TOP + (float)t * ROW, METER_X - NAME_X - 4.0f, ROW}; }
juce::Rectangle<float> muteR(int t) { return {MUTE_X, TOP + (float)t * ROW + 7.0f, 28.0f, ROW - 14.0f}; }
juce::Rectangle<float> soloR(int t) { return {SOLO_X, TOP + (float)t * ROW + 7.0f, 28.0f, ROW - 14.0f}; }
juce::Rectangle<float> pageR(int p) { return {GRID_X + (float)p * 72.0f, 14.0f, 66.0f, 32.0f}; }
const juce::Rectangle<float> PAT_PREV(498.0f, 14.0f, 32.0f, 32.0f), PAT_R(534.0f, 14.0f, 120.0f, 32.0f), PAT_NEXT(658.0f, 14.0f, 32.0f, 32.0f);
juce::Rectangle<float> knobR(int k) { return {CH_X + (float)(k % 4) * KN_W, CH_Y + 46.0f + (float)(k / 4) * KN_H, KN_W, KN_H}; }
const juce::Rectangle<float> UNLOCK_R(CH_X + CH_W - 112.0f, CH_Y + 6.0f, 108.0f, 28.0f);
const juce::Rectangle<float> LANE_NAME_R(NAME_X, LANE_Y, GRID_X - NAME_X - 10.0f, LANE_H);
juce::Rectangle<float> laneCell(int i) { return {GRID_X + (float)i * CELL + 2.0f, LANE_Y, CELL - 4.0f, LANE_H}; }
float lenX(int len, int page) { return GRID_X + (float)(len - page * 16) * CELL; }

int nKnobs(int t)
{
    int n = 0;
    while (n < NLOCK && LOCK_PARAM[t][n] >= 0) ++n;
    return n;
}
bool stepped(int p) { return PARAMS[p].steps > 1; }
juce::String valueText(int p, float v)
{
    char b[32];
    paramText(p, v, b, (int)sizeof(b));
    return juce::String::fromUTF8(b);
}
/* a knob's name in the channel: the voice's own words, without the voice in front */
juce::String knobLabel(int p)
{
    juce::String s = juce::String::fromUTF8(PARAMS[p].label);
    return s.isEmpty() ? juce::String::fromUTF8(PARAMS[p].name) : s;
}
} // namespace

Studio::Studio(HexenkesselProcessor &p) : proc(p)
{
    setSize(Panel::W, Panel::H);
    setWantsKeyboardFocus(true);
    snap = proc.patternCopy(shown());
}

int Studio::shown() const { return stepOf(P_PATTERN, proc.param(P_PATTERN)->getValue()); }

void Studio::edit(const std::function<void(Pattern &)> &f)
{
    const int i = shown();
    Pattern pt = proc.patternCopy(i);
    f(pt);
    proc.setPattern(i, pt);
    snap = pt;
    repaint();
}

void Studio::timerCallback()
{
    snap = proc.patternCopy(shown());
    ++tick;
    if (proc.internalPlaying() || proc.hostPlaying.load() || isMouseOverOrDragging(true) || tick % 10 == 0)
        repaint();
}

float Studio::knobValue(int k) const
{
    const int p = LOCK_PARAM[chan][k];
    if (pickT == chan && pickS >= 0 && snap.s[pickT][pickS].lk[k])
        return lockValue(snap.s[pickT][pickS].lk[k]);
    return proc.param(p)->getValue();
}

void Studio::knobSet(int k, float v, bool first, bool last)
{
    const int p = LOCK_PARAM[chan][k];
    v = juce::jlimit(0.0f, 1.0f, v);
    if (stepped(p))
        v = valueOf(p, stepOf(p, v));
    if (pickT == chan && pickS >= 0) {
        const int t = pickT, s = pickS;
        edit([&](Pattern &pt) { pt.s[t][s].lk[k] = lockByte(v); });
        return;
    }
    auto *par = proc.param(p);
    if (first) par->beginChangeGesture();
    par->setValueNotifyingHost(v);
    if (last) par->endChangeGesture();
    repaint();   /* (first / last: a gesture of its own; a drag's is begun and ended by the mouse) */
}

/* ------------------------------------------------------------------------------------------- the picture */
void Studio::paint(juce::Graphics &g)
{
    g.fillAll(BG);
    const auto mouse = getMouseXYRelative().toFloat();
    auto button = [&](juce::Rectangle<float> r, const juce::String &s, bool on, float fs = 13.0f) {
        const bool over = r.contains(mouse);
        g.setColour(on ? AMB.withAlpha(0.22f) : (over ? NIGHT.brighter(0.2f) : LINE));
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(on ? AMB : TXT);
        g.setFont(font(fs, true));
        g.drawFittedText(s, r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    };
    /* the top: the title, the pages, the pattern */
    g.setColour(OCH);
    g.setFont(font(17.0f, true));
    g.drawText("STUDIO", juce::Rectangle<float>(NAME_X, 14.0f, 150.0f, 32.0f), juce::Justification::centredLeft);
    for (int pg = 0; pg < 4; ++pg)
        button(pageR(pg), juce::String(pg * 16 + 1) + "-" + juce::String(pg * 16 + 16), pg == page, 13.0f);
    button(PAT_PREV, "<", false, 15.0f);
    button(PAT_NEXT, ">", false, 15.0f);
    {
        const int pi = shown();
        g.setColour(PLATE);
        g.fillRoundedRectangle(PAT_R, 4.0f);
        g.setColour(AMB);
        g.setFont(font(14.0f, true));
        juce::String nm = juce::String::fromUTF8(snap.name);
        g.drawFittedText("PATTERN " + juce::String(pi / 16 + 1) + "-" + juce::String(pi % 16 + 1).paddedLeft('0', 2) + (nm.isNotEmpty() ? "  " + nm : juce::String()),
                         PAT_R.reduced(6.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.75f);
    }
    g.setColour(DIMT);
    g.setFont(font(12.5f, true));
    g.drawFittedText(pickT >= 0 ? "STEP PICKED: the channel's knobs lock it.  ESC or a click beside: done." : "Click a step: on and picked. Click it again: off. Right click: accent. Right click a name: its menu.",
                     juce::Rectangle<int>((int)GRID_X, (int)(LANE_Y + LANE_H + 14.0f), (int)(16.0f * CELL), 22), juce::Justification::centredLeft, 1, 0.85f);

    /* the grid */
    const uint32_t mutes = proc.muteMask.load(), solos = proc.soloMask.load();
    for (int t = 0; t < NINST; ++t) {
        const float y = TOP + (float)t * ROW;
        if (t == chan) {
            g.setColour(NIGHT.withAlpha(0.55f));
            g.fillRect(NAME_X - 6.0f, y, GRID_X + 16.0f * CELL - NAME_X + 8.0f, ROW);
        }
        g.setColour(t == chan ? AMB : TXT);
        g.setFont(font(14.0f, true));
        g.drawFittedText(juce::String::fromUTF8(INST_SHORT[t]), nameR(t).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        /* its meter */
        const float m = juce::jlimit(0.0f, 1.0f, std::sqrt(proc.meter[t].load()));
        g.setColour(LINE);
        g.fillRect(METER_X, y + 6.0f, 6.0f, ROW - 12.0f);
        g.setColour(OCH);
        g.fillRect(METER_X, y + 6.0f + (ROW - 12.0f) * (1.0f - m), 6.0f, (ROW - 12.0f) * m);
        button(muteR(t), "M", ((mutes >> t) & 1u) != 0, 12.0f);
        button(soloR(t), "S", ((solos >> t) & 1u) != 0, 12.0f);
        const Track &tk = snap.t[t];
        const int now = proc.stepNow[t].load();
        for (int i = 0; i < 16; ++i) {
            const int s = page * 16 + i;
            const Step &st = snap.s[t][s];
            auto r = cellR(t, i);
            const bool in = s < tk.len, on = (st.f & S_ON) != 0;
            g.setColour(in ? (i % 4 == 0 ? juce::Colour(0xff2b3442) : LINE) : LINE.withAlpha(0.35f));
            g.fillRoundedRectangle(r, 3.0f);
            if (on) {
                const bool acc = (st.f & S_ACC) != 0;
                g.setColour((acc ? AMB : OCH.withMultipliedSaturation(0.75f).withMultipliedBrightness(0.8f)).withAlpha(in ? 1.0f : 0.35f));
                g.fillRoundedRectangle(r.reduced(3.0f), 2.5f);
                if (st.rep > 1) {
                    g.setColour(BG.withAlpha(0.8f));
                    g.setFont(font(11.0f, true));
                    g.drawText("x" + juce::String(st.rep), r, juce::Justification::centred);
                }
            }
            if (st.locked()) {     /* a lock on it: a light corner */
                g.setColour(LOCK);
                juce::Path c;
                c.addTriangle(r.getRight() - 11.0f, r.getY(), r.getRight(), r.getY(), r.getRight(), r.getY() + 11.0f);
                g.fillPath(c);
            }
            if (now == s) {
                g.setColour(TXT.withAlpha(0.55f));
                g.drawRoundedRectangle(r, 3.0f, 2.0f);
            }
            if (t == pickT && s == pickS) {
                g.setColour(LOCK);
                g.drawRoundedRectangle(r.expanded(1.0f), 3.5f, 2.4f);
            }
        }
        /* the length's end: dragged */
        if (tk.len > page * 16 && tk.len <= page * 16 + 16) {
            const float x = lenX(tk.len, page);
            g.setColour(AMB.withAlpha(0.8f));
            g.fillRoundedRectangle(x - 2.0f, y + 4.0f, 4.0f, ROW - 8.0f, 2.0f);
        }
    }
    /* the global accent */
    g.setColour(DIMT);
    g.setFont(font(12.0f, true));
    g.drawText("ACCENT", juce::Rectangle<float>(NAME_X, ACC_Y, 150.0f, 26.0f), juce::Justification::centredLeft);
    for (int i = 0; i < 16; ++i) {
        const int s = page * 16 + i;
        auto r = accR(i);
        g.setColour(s < snap.master ? LINE : LINE.withAlpha(0.35f));
        g.fillRoundedRectangle(r, 3.0f);
        if (snap.gacc[s]) {
            g.setColour(AMB);
            g.fillRoundedRectangle(r.reduced(3.0f), 2.0f);
        }
    }

    /* the lane: one knob of the channel over the steps */
    {
        const int p = LOCK_PARAM[chan][laneK];
        g.setColour(PLATE);
        g.fillRoundedRectangle(LANE_NAME_R, 4.0f);
        g.setColour(AMB);
        g.setFont(font(13.0f, true));
        g.drawFittedText(juce::String::fromUTF8(INST_SHORT[chan]), LANE_NAME_R.reduced(8.0f, 10.0f).withHeight(18.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        g.setColour(TXT);
        g.setFont(font(15.0f, true));
        g.drawFittedText(knobLabel(p), LANE_NAME_R.reduced(8.0f, 0.0f).withTrimmedTop(30.0f).withHeight(22.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
        g.setColour(DIMT);
        g.setFont(font(11.0f, true));
        g.drawFittedText("LOCK LANE  (click: next)", LANE_NAME_R.reduced(8.0f, 0.0f).withTrimmedTop(58.0f).withHeight(18.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
        const float knob = proc.param(p)->getValue();
        for (int i = 0; i < 16; ++i) {
            const int s = page * 16 + i;
            const Step &st = snap.s[chan][s];
            auto r = laneCell(i);
            g.setColour(PLATE);
            g.fillRoundedRectangle(r, 3.0f);
            if (!(st.f & S_ON))
                continue;
            if (st.lk[laneK]) {
                const float v = lockValue(st.lk[laneK]);
                g.setColour(LOCK.withAlpha(0.85f));
                g.fillRoundedRectangle(r.reduced(4.0f, 0.0f).withTop(r.getBottom() - 4.0f - (r.getHeight() - 8.0f) * v).withBottom(r.getBottom() - 4.0f), 2.0f);
            } else {
                g.setColour(DIMT.withAlpha(0.7f));
                g.fillRect(r.getX() + 6.0f, r.getBottom() - 4.0f - (r.getHeight() - 8.0f) * knob - 1.0f, r.getWidth() - 12.0f, 2.0f);
            }
        }
    }

    /* the channel: every knob of the voice */
    {
        const juce::Rectangle<float> plate(CH_X - 10.0f, CH_Y - 4.0f, CH_W + 20.0f, 46.0f + 3.0f * KN_H + 10.0f);
        g.setColour(PLATE);
        g.fillRoundedRectangle(plate, 6.0f);
        const bool locking = pickT == chan && pickS >= 0;
        g.setColour(locking ? LOCK : AMB);
        g.setFont(font(15.0f, true));
        g.drawFittedText(juce::String::fromUTF8(INST_NAME[chan]).toUpperCase() + (locking ? "  -  STEP " + juce::String(pickS + 1) + " LOCKS" : juce::String("  -  CHANNEL")),
                         juce::Rectangle<int>((int)CH_X, (int)CH_Y + 6, (int)CH_W - 120, 28), juce::Justification::centredLeft, 1, 0.75f);
        if (locking)
            button(UNLOCK_R, "CLEAR LOCKS", false, 12.0f);
        const int n = nKnobs(chan);
        for (int k = 0; k < n; ++k) {
            const int p = LOCK_PARAM[chan][k];
            auto r = knobR(k);
            const bool locked = locking && snap.s[pickT][pickS].lk[k] != 0;
            const float v = knobValue(k);
            if (k == laneK) {
                g.setColour(NIGHT.withAlpha(0.8f));
                g.fillRoundedRectangle(r.reduced(4.0f), 5.0f);
            }
            const auto c = r.withHeight(62.0f).getCentre().translated(0.0f, 6.0f);
            const float rad = 24.0f, a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
            if (stepped(p)) {   /* a switch: its positions as dots, the one set lit */
                const int ns = PARAMS[p].steps, cur = stepOf(p, v);
                g.setColour(LINE.brighter(0.15f));
                g.fillRoundedRectangle(juce::Rectangle<float>(rad * 2.0f + 18.0f, 30.0f).withCentre(c), 6.0f);
                for (int q = 0; q < ns; ++q) {
                    const float x = c.x - (float)(ns - 1) * 7.0f + (float)q * 14.0f;
                    g.setColour(q == cur ? (locked ? LOCK : AMB) : DIMT.withAlpha(0.5f));
                    g.fillEllipse(x - 4.0f, c.y - 4.0f, 8.0f, 8.0f);
                }
            } else {
                juce::Path bgArc, valArc;
                bgArc.addCentredArc(c.x, c.y, rad, rad, 0.0f, a0, a1, true);
                valArc.addCentredArc(c.x, c.y, rad, rad, 0.0f, a0, a0 + (a1 - a0) * v, true);
                g.setColour(LINE.brighter(0.2f));
                g.strokePath(bgArc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(locked ? LOCK : AMB);
                g.strokePath(valArc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(juce::Colour(0xff0c0f15));
                g.fillEllipse(juce::Rectangle<float>(rad * 1.3f, rad * 1.3f).withCentre(c));
                const float a = a0 + (a1 - a0) * v;
                g.setColour(TXT);
                g.drawLine(c.x + std::sin(a) * rad * 0.2f, c.y - std::cos(a) * rad * 0.2f, c.x + std::sin(a) * rad * 0.6f, c.y - std::cos(a) * rad * 0.6f, 2.2f);
            }
            g.setColour(TXT);
            g.setFont(font(13.0f, true));
            g.drawFittedText(knobLabel(p), r.withTrimmedTop(66.0f).withHeight(20.0f).reduced(6.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.75f);
            g.setColour(locked ? LOCK : DIMT);
            g.setFont(font(12.0f, true));
            g.drawFittedText(valueText(p, v), r.withTrimmedTop(86.0f).withHeight(18.0f).reduced(6.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.75f);
        }
        g.setColour(DIMT);
        g.setFont(font(12.0f, true));
        g.drawFittedText(locking ? "Turn a knob: this step's own value. Double click: back to the knob."
                                 : "Pick a lit step to lock its knobs. Click a knob's name: it goes in the lane.",
                         juce::Rectangle<int>((int)CH_X, (int)(plate.getBottom() + 8.0f), (int)CH_W, 36), juce::Justification::topLeft, 2, 0.85f);
    }
}

/* ------------------------------------------------------------------------------------------- the mouse */
Studio::Where Studio::at(juce::Point<float> p) const
{
    for (int pg = 0; pg < 4; ++pg)
        if (pageR(pg).contains(p)) return {H_PAGE, -1, pg};
    if (PAT_PREV.contains(p)) return {H_PAT, -1, -1};
    if (PAT_NEXT.contains(p)) return {H_PAT, -1, 1};
    if (pickT == chan && pickS >= 0 && UNLOCK_R.contains(p)) return {H_UNLOCK, -1, -1};
    for (int k = 0; k < nKnobs(chan); ++k)
        if (knobR(k).contains(p)) return {H_KNOB, chan, k};
    if (LANE_NAME_R.contains(p)) return {H_LANE_NAME, chan, -1};
    if (p.y >= LANE_Y && p.y < LANE_Y + LANE_H && p.x >= GRID_X && p.x < GRID_X + 16.0f * CELL)
        return {H_LANE, chan, page * 16 + (int)((p.x - GRID_X) / CELL)};
    if (p.y >= ACC_Y && p.y < GRID_B && p.x >= GRID_X && p.x < GRID_X + 16.0f * CELL)
        return {H_ACC, -1, page * 16 + (int)((p.x - GRID_X) / CELL)};
    if (p.y >= TOP && p.y < ACC_Y) {
        const int t = (int)((p.y - TOP) / ROW);
        const int len = snap.t[t].len;
        if (len > page * 16 && len <= page * 16 + 16 && std::abs(p.x - lenX(len, page)) < 5.0f) return {H_LEN, t, -1};
        if (p.x >= GRID_X && p.x < GRID_X + 16.0f * CELL) return {H_STEP, t, page * 16 + (int)((p.x - GRID_X) / CELL)};
        if (muteR(t).contains(p)) return {H_MUTE, t, -1};
        if (soloR(t).contains(p)) return {H_SOLO, t, -1};
        if (nameR(t).contains(p)) return {H_NAME, t, -1};
    }
    return {};
}

void Studio::mouseDown(const juce::MouseEvent &e)
{
    grabKeyboardFocus();
    const auto p = e.position;
    drag = at(p);
    downPos = p;
    moved = false;
    erase = e.mods.isRightButtonDown();
    const int t = drag.track, i = drag.idx;
    switch (drag.what) {
    case H_PAGE: page = i; repaint(); break;
    case H_PAT: {
        auto *par = proc.param(P_PATTERN);
        par->beginChangeGesture();
        par->setValueNotifyingHost(valueOf(P_PATTERN, (shown() + i + NPATTERN) % NPATTERN));
        par->endChangeGesture();
        pickT = pickS = -1;
        snap = proc.patternCopy(shown());
        repaint();
        break;
    }
    case H_MUTE: proc.muteMask = proc.muteMask.load() ^ (1u << t); repaint(); break;
    case H_SOLO: proc.soloMask = proc.soloMask.load() ^ (1u << t); repaint(); break;
    case H_NAME:
        if (e.mods.isPopupMenu() || t == chan) trackMenu(t);
        if (t != chan) { chan = t; laneK = 0; pickT = pickS = -1; }
        repaint();
        break;
    case H_STEP: {
        const bool on = (snap.s[t][i].f & S_ON) != 0;
        if (e.mods.isPopupMenu() || e.mods.isShiftDown()) {   /* the accent */
            edit([&](Pattern &pt) { pt.s[t][i].f = (uint8_t)(pt.s[t][i].f ^ S_ACC); if (!(pt.s[t][i].f & S_ACC) && !on) pt.s[t][i].f = 0; });
        } else if (!on) {                                      /* on, and picked */
            edit([&](Pattern &pt) { pt.s[t][i].f |= S_ON; });
            pickT = t; pickS = i;
        } else if (pickT == t && pickS == i) {                 /* again: off (its locks with it) */
            edit([&](Pattern &pt) { pt.s[t][i] = Step(); });
            pickT = pickS = -1;
        } else {
            pickT = t; pickS = i;
        }
        if (chan != t) { chan = t; laneK = juce::jmin(laneK, nKnobs(t) - 1); }
        repaint();
        break;
    }
    case H_ACC: edit([&](Pattern &pt) { pt.gacc[i] = !pt.gacc[i]; }); break;
    case H_KNOB: dragStart = knobValue(i); if (pickT < 0) proc.param(LOCK_PARAM[chan][i])->beginChangeGesture(); break;
    case H_LANE: lanePaint(p); break;
    case H_LANE_NAME: laneK = (laneK + 1) % juce::jmax(1, nKnobs(chan)); repaint(); break;
    case H_UNLOCK: {
        const int pt0 = pickT, ps0 = pickS;
        edit([&](Pattern &pt) { for (auto &v : pt.s[pt0][ps0].lk) v = 0; });
        break;
    }
    default:
        if (pickT >= 0) { pickT = pickS = -1; repaint(); }
        break;
    }
}

void Studio::mouseDrag(const juce::MouseEvent &e)
{
    const auto p = e.position;
    if (p.getDistanceFrom(downPos) > 3.0f) moved = true;
    switch (drag.what) {
    case H_KNOB: {
        const int pr = LOCK_PARAM[chan][drag.idx];
        if (stepped(pr) && !moved) break;
        knobSet(drag.idx, dragStart + (downPos.y - p.y) / 200.0f, false, false);
        break;
    }
    case H_LANE: lanePaint(p); break;
    case H_LEN: {
        const int t = drag.track;
        const int len = juce::jlimit(1, MAXSTEP, page * 16 + (int)std::lround((p.x - GRID_X) / CELL));
        if (len != snap.t[t].len) edit([&](Pattern &pt) { pt.t[t].len = (uint8_t)len; });
        break;
    }
    default: break;
    }
}

void Studio::mouseUp(const juce::MouseEvent &)
{
    if (drag.what == H_KNOB) {
        const int k = drag.idx, pr = LOCK_PARAM[chan][k];
        if (!moved) {
            laneK = k;   /* a click: this knob goes in the lane; a switch also steps on */
            if (stepped(pr))
                knobSet(k, valueOf(pr, (stepOf(pr, knobValue(k)) + 1) % PARAMS[pr].steps), false, false);
        }
        if (pickT < 0)
            proc.param(pr)->endChangeGesture();
        repaint();
    }
    drag = {};
}

void Studio::mouseDoubleClick(const juce::MouseEvent &e)
{
    auto w = at(e.position);
    if (w.what != H_KNOB) return;
    const int k = w.idx;
    if (pickT == chan && pickS >= 0) {   /* the lock off: the knob again */
        const int t = pickT, s = pickS;
        edit([&](Pattern &pt) { pt.s[t][s].lk[k] = 0; });
    } else {
        knobSet(k, PARAMS[LOCK_PARAM[chan][k]].def, true, true);
    }
}

void Studio::lanePaint(juce::Point<float> p)
{
    if (p.x < GRID_X || p.x >= GRID_X + 16.0f * CELL) return;
    const int s = page * 16 + (int)((p.x - GRID_X) / CELL), t = chan, k = laneK;
    if (!(snap.s[t][s].f & S_ON)) return;
    const auto r = laneCell(0);
    const float v = juce::jlimit(0.0f, 1.0f, (r.getBottom() - 4.0f - p.y) / (r.getHeight() - 8.0f));
    const int pr = LOCK_PARAM[t][k];
    const uint8_t b = erase ? 0 : lockByte(stepped(pr) ? valueOf(pr, stepOf(pr, v)) : v);
    if (snap.s[t][s].lk[k] != b) edit([&](Pattern &pt) { pt.s[t][s].lk[k] = b; });
}

void Studio::trackMenu(int t)
{
    juce::PopupMenu m, len;
    for (int l : {4, 8, 12, 16, 24, 32, 48, 64})
        len.addItem(100 + l, juce::String(l) + " steps", true, snap.t[t].len == l);
    m.addSectionHeader(juce::String::fromUTF8(INST_NAME[t]));
    m.addSubMenu("Length", len);
    m.addItem(1, "Clear the track's locks");
    m.addItem(2, "Clear the track");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [this, t](int r) {
        if (r >= 100) edit([&](Pattern &pt) { pt.t[t].len = (uint8_t)(r - 100); });
        else if (r == 1) edit([&](Pattern &pt) { for (auto &st : pt.s[t]) for (auto &v : st.lk) v = 0; });
        else if (r == 2) { edit([&](Pattern &pt) { for (auto &st : pt.s[t]) st = Step(); }); if (pickT == t) pickT = pickS = -1; }
    });
}

bool Studio::keyPressed(const juce::KeyPress &k)
{
    if (k == juce::KeyPress::escapeKey && pickT >= 0) {
        pickT = pickS = -1;
        repaint();
        return true;
    }
    return onKey ? onKey(k) : false;
}
} // namespace hkui
