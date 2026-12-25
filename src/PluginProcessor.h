/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* HEXENKESSEL as a plugin (VST3, AU on the Mac, LV2 on Linux) and a standalone app: the engine (dsp/Engine.h), its
 * parameters for the host (automation, saved with the project), the 256 patterns and the song saved with the project
 * too. MIDI in: each voice's note plays it (36..45; velocity 100 and up: accented). The sequencer runs on the host's
 * transport; with the host stopped (and in the standalone app) on its own clock, started and stopped from the panel. */
#pragma once
#include "HostClock.h"
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "Engine.h"
#include "SwtdRemote.h"
#include "SwtdDrag.h"
#include "SwtdLink.h"
#include "../common/SwtdUndo.h"

class HexenkesselProcessor : public juce::AudioProcessor
{
public:
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    HexenkesselProcessor();
    ~HexenkesselProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HEXENKESSEL"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    /* the kits (the DAW's programs): the factory ones, then the user's own (Documents/HEXENKESSEL/Kits) */
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentKit.load(); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}
    struct UserKit {
        juce::String name;
        std::vector<float> v;
    };
    std::vector<UserKit> userKits;
    static juce::File kitFolder();
    void loadUserKits();
    int saveKit(const juce::String &name);      /* the sound as it is now, as a user kit: its program number (-1: failed) */
    bool kitEdited();                           /* the knobs moved since the kit was loaded */
    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }

    /* the panel's own transport (the host stopped, or the standalone app) and keys */
    void setInternalPlay(bool on) { internalPlay.store(on); }
    bool internalPlaying() const { return internalPlay.load(); }
    void hit(int inst, float vel, bool accent);

    /* the panel's state (kept while it is closed) */
    std::atomic<int> selInst{hk::I_BD1}, bar{0}, bank{0};
    std::atomic<float> uiScale{0.75f};
    std::atomic<bool> seqOpen{false};              /* the SEQ view open (kept with the song) */
    std::atomic<bool> uiScaleSet{false};
    /* the sequencer's live controls from the panel */
    std::atomic<bool> ownTempo{false};   /* TAP or the tempo was used: its own while the DAW stands still */
    std::atomic<bool> recording{false}, unquantized{false}, followHost{true}, songMode{false}, songStop{false};
    /* the drum update: OUTS (MIX: every drum in the main mix, the own outputs silent; SPLIT: a drum with its own
       output only there), the MIDI map (GM, or the old 36..45), DAWLESS (the sequencer plays) or DAW (the sequencer
       quiet: the DAW plays the drums by MIDI notes) */
    std::atomic<bool> splitOuts{false}, gmMap{true}, dawMode{false};
    std::atomic<bool> beat{false};              /* D4WN's BEAT leads: it says when, this machine adds the steps' details (SWTD Link) */

    /* UNDO | REDO: every change of a pattern, the song or the kit (message thread) */
    swtd::History history;
    void beforePattern(int i, const char *what);
    void beforeRecording();     /* what gets played in, whatever pattern the song is on: one step back */
    void beforeSong();
    void beforeKit();
    int noteOf(int inst) const { return gmMap.load() ? hk::INST_GM[inst] : hk::INST_NOTE[inst]; }
    static BusesProperties buses();
    std::atomic<uint32_t> muteMask{0}, soloMask{0}, rollMask{0};
    std::atomic<bool> rollOn{false};
    std::atomic<int> rollRate{1};                /* 0 1/8, 1 1/16, 2 1/32 */
    std::atomic<juce::uint32> midiSeen{0};
    /* SONG: its parts (a pattern, its repeats) */
    struct Part {
        int pattern, repeats;
    };
    void songAppend(int pattern);
    void songClear();
    void songSetRepeats(int part, int repeats);
    std::vector<Part> songCopy() const;
    /* RELOAD: the pattern as last written (or as the project loaded it); SHIFT + RELOAD writes it */
    void writePattern(int i);
    void reloadPattern(int i);
    uint32_t silenced() const;

    /* what the panel shows */
    std::atomic<int> stepNow[hk::NINST];
    std::atomic<int> masterNow{-1}, patternNow{0}, songPartNow{0};
    std::atomic<float> meter[hk::NINST];
    std::atomic<float> reduction{0.0f};
    std::atomic<bool> hostPlaying{false};

    /* the patterns: read and written under the lock (the panel edits them, the audio thread plays them) */
    hk::Pattern patternCopy(int i) const;
    void setPattern(int i, const hk::Pattern &p);

    /* the pattern chosen, rendered offline (with the knobs as they are, at the tempo) for dragging into the DAW:
     * its audio and its notes (swtd-drag/). On the message thread. */
    bool dragTake(swtd::drag::Take &t);
    std::atomic<double> lastBpm{120.0};

    /* the phone remote (swtd-remote/): PLAY, the pattern, ROLL, the mutes, the levels, the master and the kits from a
     * phone on the Wi-Fi */
    swtd::remote::Remote remote{"HEXENKESSEL", juce::Colour(0xfff2b51c), this};

    uint32_t firedNum(int i) const { return engine->fired[i].load(); }   /* (the clock's test) */

private:
    void setupRemote();
    std::unique_ptr<hk::Engine> engine;
    std::atomic<int> currentKit{0};
    std::vector<float> kitLoaded;
    std::vector<float> kitOf(int index) const;
    juce::RangedAudioParameter *params[hk::NPARAM] = {};
    std::atomic<bool> internalPlay{false};
    double internalPpq = 0.0;
    double late = std::nan("");                  /* the panel was writing a pattern: the steps from here are still due */
    HostClock clock;                             /* (the DAW's, without its rounding) */
    bool engineWasInternal = false;
    std::vector<hk::Pattern> saved = std::vector<hk::Pattern>((size_t)hk::NPATTERN);
    std::vector<Part> song;
    uint32_t heldNotes = 0;
    double blockPpq = 0.0;
    mutable juce::SpinLock patLock;

    struct KeyHit {
        int inst;
        float vel;
        bool accent;
    };
    juce::AbstractFifo hitFifo{64};
    std::array<KeyHit, 64> hits;

    void handleMidi(const juce::MidiMessage &m);
    bool hostMessage(const juce::MidiMessage &m);
    void writeLink(juce::XmlElement &xml) const;
    std::vector<hk::Pattern> factory;            /* bank 1 as it came: untouched and not used by the song or a host, it is free for one */
    std::atomic<juce::uint32> hostUses{0};       /* the patterns a host has played or written (bit 0: A1) */
    bool freeForHost(int i, const hk::Pattern &now, const std::vector<Part> &sg) const;
    swtd::link::LateMidi waiting;                /* (notes that came while the panel was writing a pattern) */
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HexenkesselProcessor)
};
