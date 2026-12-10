/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* HEXENKESSEL's parameters: every knob and switch of the HexDrums' panel - the ten voices (two bass drums, the
 * Machine, snare, clap, rimshot, the hats, crash and ride), the master section (compressor, drive, volume) - and the
 * sequencer's global settings (tempo, swing, the pattern). Values are 0..1 as the host sees them; paramText() shows
 * them as the panel would. */
#pragma once
#include <cstdint>

namespace hk
{
/* the ten voices - also the sequencer's ten tracks, in the panel's order (steps 1..10 pick them) */
enum Inst { I_BD1, I_BD2, I_MACH, I_SD, I_CP, I_RS, I_CH, I_OH, I_CR, I_RD, NINST };
extern const char *const INST_NAME[NINST];
extern const char *const INST_SHORT[NINST];
extern const int INST_NOTE[NINST];       /* the MIDI notes: 36..45 in the panel's order (the old map) */
extern const int INST_GM[NINST];         /* the General MIDI drum notes (the map since the drum update) */

/* the switches' positions */
enum Wave { W_SINE, W_SQUARE };
enum SdMode { SDF_HP, SDF_BP };
enum SdRes { SDR_LOW, SDR_MID, SDR_UP };
enum CpRev { CPR_OFF, CPR_TOP, CPR_BOTTOM };
enum CpFilt { CPF_BP, CPF_HP };
enum RsMode { RSM_HI, RSM_LOW, RSM_CLV };
enum RsFilt { RSF_LP, RSF_HP, RSF_BP };
enum HhMode { HHM_FADE, HHM_EXCL, HHM_INDEP };
enum Resp { RESP_FAST, RESP_MED, RESP_SLOW };
constexpr int NCYMSET = 10;

enum Param {
    /* BASS DRUM 1 (a VCO kick, BD9 after) */
    P_BD1_PITCH, P_BD1_PDECAY, P_BD1_PAMT, P_BD1_DECAY, P_BD1_CLICK, P_BD1_SUB, P_BD1_WAVE, P_BD1_LEVEL,
    /* BD 2 (the twin-T kick) */
    P_BD2_PITCH, P_BD2_DECAY, P_BD2_TONE, P_BD2_LEVEL,
    /* MACHINE: the membrane (two oscillators) and the snappy (noise) */
    P_MA_PITCH, P_MA_DETUNE, P_MA_M1, P_MA_M2, P_MA_PDECAY, P_MA_PAMT, P_MA_DECAY, P_MA_CLICK,
    P_MA_NPITCH, P_MA_NDECAY, P_MA_NLEVEL, P_MA_LEVEL,
    /* SNARE DRUM */
    P_SD_PITCH, P_SD_DECAY, P_SD_FMODE, P_SD_RES, P_SD_CUTOFF, P_SD_TONE, P_SD_BLEND, P_SD_LEVEL,
    /* CLAP */
    P_CP_PITCH, P_CP_SUSTAIN, P_CP_RDECAY, P_CP_REV, P_CP_CUTOFF, P_CP_FILT, P_CP_LEVEL,
    /* RIMSHOT / CLAVES */
    P_RS_PITCH, P_RS_MODE, P_RS_MDECAY, P_RS_CUTOFF, P_RS_RES, P_RS_FILT, P_RS_FMOD, P_RS_LEVEL,
    /* HIHATS */
    P_HH_DECAY, P_HH_CUTOFF, P_HH_FILT, P_HH_MODE, P_OH_LEVEL, P_CH_LEVEL,
    /* CYMBALS */
    P_CR_PITCH, P_CR_DECAY, P_RD_PITCH, P_RD_DECAY, P_CY_SELECT, P_RD_LOOP, P_CR_LEVEL, P_RD_LEVEL,
    /* MASTER: the compressor, the drive, the volume */
    P_CO_GAIN, P_CO_BLEND, P_CO_THRESH, P_CO_RATIO, P_CO_RESP, P_DRIVE, P_DRIVE_BLEND, P_VOLUME,
    /* the global accent's strength (the panel's ACCENT, CONFIG) */
    P_ACCENT,
    /* the sequencer */
    P_SWING, P_TEMPO, P_PATTERN,
    /* (added later - at the end, so saved projects and host automation keep their places) */
    P_HH_PITCH,      /* the hats' metal: tuned down or up an octave */
    P_DJ_FILTER,     /* the master's DJ filter: left a low pass, right a high pass, the middle off */
    P_PAN0,          /* each voice's place in the stereo mix, in the voices' order (Inst): P_PAN0 + I_BD1 ... */
    P_PAN_LAST = P_PAN0 + NINST - 1,
    NPARAM
};

enum Kind : uint8_t { K_PCT, K_BIPOLAR, K_CHOICE, K_ONOFF, K_SWING, K_BPM, K_PATTERN, K_DB, K_SET };

struct ParamDef {
    const char *id;       /* the host's id (stable: saved projects) */
    const char *name;     /* the host's name */
    const char *label;    /* the panel's legend */
    float def;            /* 0..1 */
    Kind kind;
    int steps;            /* choices / switches: the number of values; 0 continuous */
    const char *const *choices;   /* the choices' names (K_CHOICE) */
};

extern const ParamDef PARAMS[NPARAM];
constexpr int NBANK = 16, NPATTERN = NBANK * 16;   /* 16 banks of 16 patterns */

/* the value as the panel shows it */
void paramText(int p, float v, char *out, int n);
/* a stepped value (0..steps-1) from 0..1 */
inline int stepOf(int p, float v)
{
    int s = PARAMS[p].steps;
    int i = (int)(v * (float)(s - 1) + 0.5f);
    return i < 0 ? 0 : (i > s - 1 ? s - 1 : i);
}
/* 0..1 for a step */
inline float valueOf(int p, int step)
{
    int s = PARAMS[p].steps;
    return s > 1 ? (float)step / (float)(s - 1) : 0.0f;
}
/* the swing, 50 .. 75 %; the tempo, 30 .. 300 BPM */
inline float swingOf(float v) { return 0.5f + 0.25f * v; }
inline float bpmOf(float v) { return 30.0f + 270.0f * v; }
inline float bpmToValue(float b) { return (b - 30.0f) / 270.0f; }
} // namespace hk
