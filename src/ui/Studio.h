/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The STUDIO view: the sequencer in the open, for a mouse in a DAW.
 *  - all ten tracks as rows of steps (four pages of 16), the global accent under them; the step playing lit, a level
 *    meter, mute and solo per track; a track's length dragged at its end; its menu on its name (right click)
 *  - the CHANNEL: every knob and switch of the chosen track's voice. With a step picked (a click on a lit step) they
 *    set that step's own values - parameter locks, played by that hit only; without, they are the panel's knobs
 *  - a lock lane under the grid: one of the channel's knobs drawn over the steps like automation, painted with the
 *    mouse (right button: erased). */
#pragma once
#include "../PluginProcessor.h"

namespace hkui
{
class Studio : public juce::Component, private juce::Timer
{
public:
    explicit Studio(HexenkesselProcessor &p);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    bool keyPressed(const juce::KeyPress &k) override;
    void visibilityChanged() override
    {
        if (isVisible()) { startTimerHz(30); timerCallback(); } else stopTimer();
    }
    std::function<bool(const juce::KeyPress &)> onKey;   /* the panel's keys (SPACE ...) */
    /* (for the snapshot tool: a step picked) */
    void pick(int track, int step) { pickT = track; pickS = step; chan = track >= 0 ? track : chan; repaint(); }

private:
    HexenkesselProcessor &proc;
    int page = 0;
    int pickT = -1, pickS = -1;   /* the picked step: the channel's knobs write its locks */
    int chan = 0, laneK = 0;      /* the channel shown (and the lane's track); the lane's knob */
    enum Hit { H_NONE, H_STEP, H_ACC, H_NAME, H_MUTE, H_SOLO, H_KNOB, H_PAGE, H_PAT, H_LEN, H_LANE, H_LANE_NAME, H_UNLOCK };
    struct Where {
        Hit what = H_NONE;
        int track = -1, idx = -1;
    };
    Where at(juce::Point<float> p) const;
    Where drag;
    juce::Point<float> downPos;
    float dragStart = 0.0f;
    bool moved = false, erase = false;
    int shown() const;
    void edit(const std::function<void(hk::Pattern &)> &f);
    void trackMenu(int t);
    void lanePaint(juce::Point<float> p);
    float knobValue(int k) const;                 /* the shown value: the picked step's lock, or the knob */
    void knobSet(int k, float v, bool first, bool last);
    hk::Pattern snap;
    int tick = 0;
    void timerCallback() override;
};
} // namespace hkui
