/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Params.h"
#include <cmath>
#include <cstdio>

namespace hk
{
const char *const INST_NAME[NINST] = {"Kick A", "Kick B", "Kessel", "Snare Drum", "Clap",
                                      "Rimshot", "Closed Hat", "Open Hat", "Crash", "Ride"};
const char *const INST_SHORT[NINST] = {"KA", "KB", "KSL", "SD", "CP", "RS", "CH", "OH", "CR", "RD"};
const int INST_NOTE[NINST] = {36, 37, 38, 39, 40, 41, 42, 43, 44, 45};
/* Kick A, Kick B, Kessel (low tom), Snare, Clap, Rimshot (side stick), Closed Hat, Open Hat, Crash, Ride */
const int INST_GM[NINST] = {36, 35, 45, 38, 39, 37, 42, 46, 49, 51};

namespace
{
const char *const C_WAVE[] = {"SINE", "SQUARE"};
const char *const C_SDF[] = {"HP", "BP"};
const char *const C_SDR[] = {"LOW", "MID", "UP"};
const char *const C_CPR[] = {"OFF", "TOP", "BOTTOM"};
const char *const C_CPF[] = {"BP", "HP"};
const char *const C_RSM[] = {"HI", "LOW", "CLV"};
const char *const C_RSF[] = {"LP", "HP", "BP"};
const char *const C_HHF[] = {"OFF", "ON"};
const char *const C_HHM[] = {"FADE", "EXCL", "INDEP"};
const char *const C_RESP[] = {"FAST", "MED", "SLOW"};
} // namespace

const ParamDef PARAMS[NPARAM] = {
    {"bd1_pitch", "BD1 Pitch", "PITCH", 0.30f, K_PCT, 0, nullptr},
    {"bd1_pdecay", "BD1 Pitch Decay", "SWEEP TIME", 0.35f, K_PCT, 0, nullptr},
    {"bd1_pamt", "BD1 Decay Amount", "SWEEP DEPTH", 0.55f, K_PCT, 0, nullptr},
    {"bd1_decay", "BD1 Decay", "DECAY", 0.50f, K_PCT, 0, nullptr},
    {"bd1_click", "BD1 Click Level", "CLICK", 0.40f, K_PCT, 0, nullptr},
    {"bd1_sub", "BD1 Sub Level", "SUB", 0.30f, K_PCT, 0, nullptr},
    {"bd1_wave", "BD1 Wave", "WAVE", 0.0f, K_CHOICE, 2, C_WAVE},
    {"bd1_level", "BD1 Level", "LEVEL", 0.80f, K_PCT, 0, nullptr},
    {"bd2_pitch", "BD2 Pitch", "PITCH", 0.35f, K_PCT, 0, nullptr},
    {"bd2_decay", "BD2 Decay", "DECAY", 0.45f, K_PCT, 0, nullptr},
    {"bd2_tone", "BD2 Tone", "TONE", 0.40f, K_PCT, 0, nullptr},
    {"bd2_level", "BD2 Level", "LEVEL", 0.70f, K_PCT, 0, nullptr},
    {"ma_pitch", "Machine Membrane Pitch", "TUNE", 0.40f, K_PCT, 0, nullptr},
    {"ma_detune", "Machine Detune", "DETUNE", 0.30f, K_PCT, 0, nullptr},
    {"ma_m1", "Machine Membrane 1 Level", "OSC 1", 0.70f, K_PCT, 0, nullptr},
    {"ma_m2", "Machine Membrane 2 Level", "OSC 2", 0.40f, K_PCT, 0, nullptr},
    {"ma_pdecay", "Machine Pitch Decay", "SWEEP TIME", 0.30f, K_PCT, 0, nullptr},
    {"ma_pamt", "Machine Decay Amount", "SWEEP DEPTH", 0.40f, K_PCT, 0, nullptr},
    {"ma_decay", "Machine Membrane Decay", "BODY DECAY", 0.40f, K_PCT, 0, nullptr},
    {"ma_click", "Machine Click Level", "CLICK", 0.30f, K_PCT, 0, nullptr},
    {"ma_npitch", "Machine Noise Pitch", "NOISE TONE", 0.55f, K_PCT, 0, nullptr},
    {"ma_ndecay", "Machine Noise Decay", "NOISE DECAY", 0.30f, K_PCT, 0, nullptr},
    {"ma_nlevel", "Machine Noise Level", "NOISE LVL", 0.35f, K_PCT, 0, nullptr},
    {"ma_level", "Machine Level", "LEVEL", 0.70f, K_PCT, 0, nullptr},
    {"sd_pitch", "Snare Shell Pitch", "TUNE", 0.45f, K_PCT, 0, nullptr},
    {"sd_decay", "Snare Decay", "DECAY", 0.40f, K_PCT, 0, nullptr},
    {"sd_fmode", "Snare Filter Mode", "HP / BP", 0.0f, K_CHOICE, 2, C_SDF},
    {"sd_res", "Snare Resonance", "RESONANCE", 0.0f, K_CHOICE, 3, C_SDR},
    {"sd_cutoff", "Snare Cutoff", "CUTOFF", 0.35f, K_PCT, 0, nullptr},
    {"sd_tone", "Snare Tone", "TONE", 0.50f, K_PCT, 0, nullptr},
    {"sd_blend", "Snare Shell/Snappy", "BODY / WIRES", 0.45f, K_PCT, 0, nullptr},
    {"sd_level", "Snare Level", "LEVEL", 0.70f, K_PCT, 0, nullptr},
    {"cp_pitch", "Clap Pitch", "PITCH", 0.60f, K_PCT, 0, nullptr},
    {"cp_sustain", "Clap Sustain", "SUSTAIN", 0.35f, K_PCT, 0, nullptr},
    {"cp_rdecay", "Clap Reverb Decay", "REVERB DECAY", 0.40f, K_PCT, 0, nullptr},
    {"cp_rev", "Clap Reverb", "REVERB", 0.5f, K_CHOICE, 3, C_CPR},
    {"cp_cutoff", "Clap Cutoff", "CUTOFF", 0.55f, K_PCT, 0, nullptr},
    {"cp_filt", "Clap Filter", "BP / HP", 0.0f, K_CHOICE, 2, C_CPF},
    {"cp_level", "Clap Level", "LEVEL", 0.65f, K_PCT, 0, nullptr},
    {"rs_pitch", "Rimshot Pitch", "PITCH", 0.50f, K_PCT, 0, nullptr},
    {"rs_mode", "Rimshot Mode", "MODE", 0.0f, K_CHOICE, 3, C_RSM},
    {"rs_mdecay", "Rimshot Mod Decay", "ENV DECAY", 0.30f, K_PCT, 0, nullptr},
    {"rs_cutoff", "Rimshot Cutoff", "CUTOFF", 0.70f, K_PCT, 0, nullptr},
    {"rs_res", "Rimshot Resonance", "RESONANCE", 0.20f, K_PCT, 0, nullptr},
    {"rs_filt", "Rimshot Filter", "LP / HP / BP", 0.0f, K_CHOICE, 3, C_RSF},
    {"rs_fmod", "Rimshot Filter Mod", "ENV AMOUNT", 0.5f, K_BIPOLAR, 0, nullptr},
    {"rs_level", "Rimshot Level", "LEVEL", 0.60f, K_PCT, 0, nullptr},
    {"hh_decay", "Open Hat Decay", "DECAY", 0.40f, K_PCT, 0, nullptr},
    {"hh_cutoff", "Hats Cutoff", "CUTOFF", 0.65f, K_PCT, 0, nullptr},
    {"hh_filt", "Hats Filter", "FILTER", 1.0f, K_CHOICE, 2, C_HHF},
    {"hh_mode", "Hats Mode", "MODE", 0.5f, K_CHOICE, 3, C_HHM},
    {"oh_level", "Open Hat Level", "OH LEVEL", 0.60f, K_PCT, 0, nullptr},
    {"ch_level", "Closed Hat Level", "CH LEVEL", 0.65f, K_PCT, 0, nullptr},
    {"cr_pitch", "Crash Pitch", "CRASH PITCH", 0.50f, K_BIPOLAR, 0, nullptr},
    {"cr_decay", "Crash Decay", "CRASH DECAY", 0.60f, K_PCT, 0, nullptr},
    {"rd_pitch", "Ride Pitch", "RIDE PITCH", 0.50f, K_BIPOLAR, 0, nullptr},
    {"rd_decay", "Ride Decay", "RIDE DECAY", 0.60f, K_PCT, 0, nullptr},
    {"cy_select", "Cymbal Set", "SELECT", 0.0f, K_SET, NCYMSET, nullptr},
    {"rd_loop", "Ride Loop", "RIDE LOOP", 0.0f, K_ONOFF, 2, nullptr},
    {"cr_level", "Crash Level", "CR LEVEL", 0.55f, K_PCT, 0, nullptr},
    {"rd_level", "Ride Level", "RD LEVEL", 0.55f, K_PCT, 0, nullptr},
    {"co_gain", "Compressor Gain", "GAIN", 0.0f, K_PCT, 0, nullptr},
    {"co_blend", "Compressor Blend", "BLEND", 0.0f, K_PCT, 0, nullptr},
    {"co_thresh", "Compressor Threshold", "THRESHOLD", 0.60f, K_PCT, 0, nullptr},
    {"co_ratio", "Compressor Ratio", "RATIO", 0.40f, K_PCT, 0, nullptr},
    {"co_resp", "Compressor Response", "RESPONSE", 0.5f, K_CHOICE, 3, C_RESP},
    {"drive", "Master Drive", "MASTER DRIVE", 0.30f, K_PCT, 0, nullptr},
    {"drive_blend", "Drive Blend", "BLEND", 0.0f, K_PCT, 0, nullptr},
    {"volume", "Master Volume", "VOLUME", 0.7071f, K_DB, 0, nullptr},
    {"accent", "Accent Amount", "ACCENT", 0.50f, K_PCT, 0, nullptr},
    {"swing", "Swing", "SWING", 0.0f, K_SWING, 0, nullptr},
    {"tempo", "Tempo (internal)", "TEMPO", (120.0f - 30.0f) / 270.0f, K_BPM, 0, nullptr},
    {"pattern", "Pattern", "PATTERN", 0.0f, K_PATTERN, NPATTERN, nullptr},
    {"hh_pitch", "Hihat Pitch", "PITCH", 0.50f, K_BIPOLAR, 0, nullptr},
    {"dj_filter", "Master DJ Filter", "DJ FILTER", 0.50f, K_BIPOLAR, 0, nullptr},
    /* the pans (SHIFT + LEVEL on the panel); their defaults the stereo picture the machine always had */
    {"pan_bd1", "Kick A Pan", "PAN", 0.50f, K_BIPOLAR, 0, nullptr},
    {"pan_bd2", "Kick B Pan", "PAN", 0.50f, K_BIPOLAR, 0, nullptr},
    {"pan_mach", "Kessel Pan", "PAN", 0.50f, K_BIPOLAR, 0, nullptr},
    {"pan_sd", "Snare Pan", "PAN", 0.50f, K_BIPOLAR, 0, nullptr},
    {"pan_cp", "Clap Pan", "PAN", 0.525f, K_BIPOLAR, 0, nullptr},
    {"pan_rs", "Rimshot Pan", "PAN", 0.44f, K_BIPOLAR, 0, nullptr},
    {"pan_ch", "Closed Hat Pan", "PAN", 0.59f, K_BIPOLAR, 0, nullptr},
    {"pan_oh", "Open Hat Pan", "PAN", 0.61f, K_BIPOLAR, 0, nullptr},
    {"pan_cr", "Crash Pan", "PAN", 0.35f, K_BIPOLAR, 0, nullptr},
    {"pan_rd", "Ride Pan", "PAN", 0.65f, K_BIPOLAR, 0, nullptr},
};

void paramText(int p, float v, char *out, int n)
{
    const ParamDef &d = PARAMS[p];
    switch (d.kind) {
    case K_PCT: std::snprintf(out, (size_t)n, "%d", (int)std::lround(v * 100.0f)); break;
    case K_BIPOLAR: std::snprintf(out, (size_t)n, "%+d", (int)std::lround((v - 0.5f) * 200.0f)); break;
    case K_ONOFF: std::snprintf(out, (size_t)n, "%s", v >= 0.5f ? "ON" : "OFF"); break;
    case K_CHOICE: std::snprintf(out, (size_t)n, "%s", d.choices[stepOf(p, v)]); break;
    case K_SET: std::snprintf(out, (size_t)n, "SET %d", stepOf(p, v) + 1); break;
    case K_SWING: std::snprintf(out, (size_t)n, "%d%%", (int)std::lround(swingOf(v) * 100.0f)); break;
    case K_BPM: std::snprintf(out, (size_t)n, "%.1f BPM", bpmOf(v)); break;
    case K_PATTERN: {
        int i = stepOf(p, v);
        std::snprintf(out, (size_t)n, "%d-%02d", i / 16 + 1, i % 16 + 1);
        break;
    }
    case K_DB: {
        float g = v * v * 2.0f;                     /* the volume: 0..+6 dB, 0.707 = 0 dB */
        if (g < 1e-4f)
            std::snprintf(out, (size_t)n, "-inf dB");
        else
            std::snprintf(out, (size_t)n, "%+.1f dB", 20.0f * std::log10(g));
        break;
    }
    }
}
} // namespace hk
