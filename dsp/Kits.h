/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* The factory kits: the sound of all ten voices and the master section (every parameter before the sequencer's),
 * each kit written as the knobs it turns away from the panel's defaults. The patterns stay as they are when a kit
 * is loaded. */
#pragma once
#include "Params.h"

namespace hk
{
constexpr int NKITPARAM = P_SWING;      /* a kit: the parameters 0 .. P_ACCENT */
struct KitDef {
    const char *name;
    struct Set {
        int p;
        float v;
    } set[24];
};
extern const KitDef KITS[];
extern const int NKITS;
/* a kit's values (all NKITPARAM of them) */
void kitValues(int kit, float *out);
} // namespace hk
