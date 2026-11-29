/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Kits.h"

namespace hk
{
/* (a {-1, 0} ends a kit's list) */
const KitDef KITS[] = {
    {"HEXENKESSEL", {{-1, 0}}},
    {"BLACK FOREST TECHNO",
     {{P_BD1_PITCH, 0.24f}, {P_BD1_DECAY, 0.62f}, {P_BD1_SUB, 0.45f}, {P_BD1_CLICK, 0.3f}, {P_SD_BLEND, 0.6f},
      {P_HH_CUTOFF, 0.55f}, {P_CO_BLEND, 0.55f}, {P_CO_GAIN, 0.35f}, {P_CO_THRESH, 0.45f}, {P_CO_RATIO, 0.45f},
      {P_DRIVE, 0.35f}, {P_DRIVE_BLEND, 0.35f}, {P_CY_SELECT, 2.0f / 9.0f}, {-1, 0}}},
    {"GABBERHEXE",
     {{P_BD1_PITCH, 0.36f}, {P_BD1_DECAY, 0.78f}, {P_BD1_PAMT, 0.8f}, {P_BD1_PDECAY, 0.45f}, {P_BD1_WAVE, 1.0f},
      {P_BD1_CLICK, 0.7f}, {P_BD1_LEVEL, 0.9f}, {P_DRIVE, 0.85f}, {P_DRIVE_BLEND, 0.9f}, {P_CO_BLEND, 0.7f},
      {P_CO_GAIN, 0.4f}, {P_CO_THRESH, 0.3f}, {P_CO_RATIO, 0.7f}, {P_CO_RESP, 0.0f}, {-1, 0}}},
    {"ACHT NULL ACHT",
     {{P_BD2_DECAY, 0.75f}, {P_BD2_TONE, 0.25f}, {P_BD2_LEVEL, 0.85f}, {P_SD_PITCH, 0.4f}, {P_SD_TONE, 0.35f},
      {P_SD_BLEND, 0.42f}, {P_SD_FMODE, 0.0f}, {P_CP_REV, 1.0f}, {P_CP_PITCH, 0.55f}, {P_RS_MODE, 0.0f},
      {P_HH_FILT, 0.0f}, {P_HH_DECAY, 0.35f}, {P_BD1_LEVEL, 0.0f}, {-1, 0}}},
    {"NEUN NULL NEUN",
     {{P_BD1_PITCH, 0.33f}, {P_BD1_PDECAY, 0.28f}, {P_BD1_PAMT, 0.62f}, {P_BD1_DECAY, 0.42f}, {P_BD1_CLICK, 0.62f},
      {P_SD_PITCH, 0.55f}, {P_SD_TONE, 0.7f}, {P_SD_BLEND, 0.62f}, {P_SD_FMODE, 1.0f}, {P_SD_RES, 0.5f},
      {P_SD_CUTOFF, 0.5f}, {P_CP_PITCH, 0.7f}, {P_CP_SUSTAIN, 0.25f}, {P_CY_SELECT, 1.0f / 9.0f}, {-1, 0}}},
    {"INDUSTRIE RUSS",
     {{P_BD1_WAVE, 1.0f}, {P_BD1_DECAY, 0.55f}, {P_MA_PITCH, 0.2f}, {P_MA_DETUNE, 0.7f}, {P_MA_NLEVEL, 0.7f},
      {P_MA_NPITCH, 0.35f}, {P_MA_DECAY, 0.55f}, {P_CP_PITCH, 0.2f}, {P_CP_REV, 1.0f}, {P_CP_RDECAY, 0.7f},
      {P_RS_FILT, 1.0f}, {P_RS_FMOD, 0.15f}, {P_DRIVE, 0.7f}, {P_DRIVE_BLEND, 0.65f}, {P_CY_SELECT, 4.0f / 9.0f},
      {P_CO_BLEND, 0.5f}, {P_CO_GAIN, 0.3f}, {-1, 0}}},
    {"MINIMAL NEBEL",
     {{P_BD1_DECAY, 0.3f}, {P_BD1_CLICK, 0.2f}, {P_RS_MODE, 1.0f}, {P_RS_PITCH, 0.42f}, {P_RS_FILT, 1.0f},
      {P_RS_FMOD, 0.75f}, {P_RS_MDECAY, 0.4f}, {P_HH_DECAY, 0.2f}, {P_HH_CUTOFF, 0.75f}, {P_CP_REV, 0.5f},
      {P_CP_RDECAY, 0.8f}, {P_SD_LEVEL, 0.45f}, {-1, 0}}},
    {"ELECTRO RABE",
     {{P_BD2_PITCH, 0.28f}, {P_BD2_DECAY, 0.82f}, {P_BD2_LEVEL, 0.85f}, {P_BD1_LEVEL, 0.55f}, {P_MA_PITCH, 0.62f},
      {P_MA_PAMT, 0.85f}, {P_MA_PDECAY, 0.4f}, {P_MA_DECAY, 0.3f}, {P_MA_NLEVEL, 0.0f}, {P_CP_PITCH, 0.35f},
      {P_RS_MODE, 1.0f}, {P_HH_MODE, 0.0f}, {-1, 0}}},
    {"KROETEN LOFI",
     {{P_CP_PITCH, 0.08f}, {P_CR_PITCH, 0.15f}, {P_RD_PITCH, 0.2f}, {P_CY_SELECT, 7.0f / 9.0f}, {P_HH_CUTOFF, 0.45f},
      {P_SD_CUTOFF, 0.2f}, {P_SD_FMODE, 1.0f}, {P_BD1_WAVE, 1.0f}, {P_BD1_PITCH, 0.4f}, {P_DRIVE, 0.45f},
      {P_DRIVE_BLEND, 0.5f}, {-1, 0}}},
    {"DUB HOEHLE",
     {{P_BD2_DECAY, 0.7f}, {P_BD1_LEVEL, 0.6f}, {P_RS_MODE, 1.0f}, {P_RS_RES, 0.6f}, {P_RS_FILT, 2.0f / 2.0f},
      {P_CP_REV, 1.0f}, {P_CP_RDECAY, 0.95f}, {P_CP_SUSTAIN, 0.6f}, {P_RD_LOOP, 1.0f}, {P_RD_DECAY, 0.8f},
      {P_HH_DECAY, 0.55f}, {-1, 0}}},
    {"DRONE SPUK",
     {{P_MA_DECAY, 0.97f}, {P_MA_PITCH, 0.15f}, {P_MA_DETUNE, 0.08f}, {P_MA_M2, 0.7f}, {P_MA_NDECAY, 0.95f},
      {P_MA_NLEVEL, 0.2f}, {P_MA_NPITCH, 0.2f}, {P_RD_LOOP, 1.0f}, {P_CR_DECAY, 1.0f}, {P_CO_BLEND, 0.6f},
      {P_CO_GAIN, 0.4f}, {-1, 0}}},
    {"BESEN BREAKS",
     {{P_BD1_PITCH, 0.38f}, {P_BD1_DECAY, 0.35f}, {P_SD_PITCH, 0.62f}, {P_SD_BLEND, 0.55f}, {P_SD_FMODE, 1.0f},
      {P_SD_CUTOFF, 0.45f}, {P_HH_MODE, 1.0f}, {P_CY_SELECT, 8.0f / 9.0f}, {P_CO_BLEND, 0.8f}, {P_CO_GAIN, 0.5f},
      {P_CO_THRESH, 0.35f}, {P_CO_RESP, 0.5f}, {-1, 0}}},
    {"ZAP ZAUBER",
     {{P_RS_PITCH, 0.8f}, {P_RS_FMOD, 0.0f}, {P_RS_MDECAY, 0.35f}, {P_RS_RES, 0.8f}, {P_RS_FILT, 0.0f},
      {P_MA_PITCH, 0.85f}, {P_MA_PAMT, 1.0f}, {P_MA_PDECAY, 0.5f}, {P_MA_DECAY, 0.25f}, {P_MA_NLEVEL, 0.0f},
      {P_BD1_PAMT, 0.95f}, {P_BD1_PDECAY, 0.6f}, {-1, 0}}},
};
const int NKITS = (int)(sizeof(KITS) / sizeof(KITS[0]));

void kitValues(int kit, float *out)
{
    for (int p = 0; p < NKITPARAM; ++p)
        out[p] = PARAMS[p].def;
    if (kit < 0 || kit >= NKITS)
        return;
    for (const auto &s : KITS[kit].set) {
        if (s.p < 0)
            break;
        out[s.p] = s.v;
    }
}
} // namespace hk
