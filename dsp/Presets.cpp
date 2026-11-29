/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
#include "Presets.h"
#include <cstring>

namespace hk
{
namespace
{
/* a pattern written track by track (nullptr: empty); 'x' hit, 'X' accent, '2'..'8' ratchets, '?' 50 %, '-' late,
 * '<' early. A track's length is its text's. Scales and directions after it (0: as is). */
struct Def {
    const char *name;
    int master;
    const char *t[NINST];        /* BD1 BD2 MCH SD CP RS CH OH CR RD */
    const char *gacc;            /* the global accent ('X'), or nullptr */
    int scale[NINST];            /* 0: 1 (else the SCALE index + 1) */
    int dir[NINST];              /* 0: forward (else the Dir + 1) */
};

const Def FACTORY[] = {
    {"HEXENKESSEL", 16,
     {"X...X...X...X...", nullptr, nullptr, nullptr, "....x.......x...", nullptr, "x.x.x.x.x.x.x.x.",
      "..x...x...x...x.", nullptr, "x.x.x.x.x.x.x.x."},
     "X.......X.......", {}, {}},
    {"WALPURGIS", 16,
     {"X...X...X...X...", "..........x....x", nullptr, "....X.......X...", nullptr, nullptr, "xxxxxxxxxxxxxxxx",
      "..x...x...x...x.", "X...............", nullptr},
     nullptr, {}, {}},
    {"BESENRITT", 16,
     {"X..x..X...x.X...", nullptr, "...x.....x....x.", "....X.......X..x", nullptr, ".x..x..x.x..x..x",
      "x.x.x.x.x.x.x.x.", nullptr, nullptr, nullptr},
     nullptr, {}, {}},
    {"BLOCKSBERG", 16,
     {"X...X...X...X...", "X...X...X...X...", "..x...x...x...x.", nullptr, "....x.......x...", nullptr,
      nullptr, "..x...x...x...x.", nullptr, "x.xxx.xxx.xxx.xx"},
     "X...X...X...X...", {}, {}},
    {"KRAEUTERSUD", 16,
     {"X.....x...X.....", nullptr, nullptr, "....X.......X...", nullptr, "..x.....x.x.....", "x.xxx.xxx.xxx.xx",
      nullptr, nullptr, nullptr},
     nullptr, {}, {}},
    {"GIFTKUECHE", 16,
     {"X...X...X...X.X.", nullptr, "x..x..x..x..x..x", "....x.......x...", nullptr, nullptr,
      "x.x.x.x.x.x.x.x.", nullptr, nullptr, nullptr},
     nullptr, {}, {}},
    {"ZAUBERSPRUCH", 16,
     {"X...X...X...X...", nullptr, nullptr, nullptr, "....X...4...X...", nullptr, "x?x?x?x?x?x?x?x?",
      "..x...x...x...x.", nullptr, nullptr},
     nullptr, {}, {}},
    {"KROETENBEIN", 16,
     {"X.x.......xX....", nullptr, nullptr, "....X..x.x..X..x", nullptr, nullptr, "x.x.x.xxx.x.x.x.",
      "..............x.", nullptr, nullptr},
     nullptr, {}, {}},
    {"MITTERNACHT", 16,
     {"X.........X.....", "X.........X.....", nullptr, "....x.......x...", nullptr, "......x.......x-",
      "..x...x...x...x.", nullptr, nullptr, "x..x..x..x..x..x"},
     nullptr, {}, {}},
    {"GABBERHEXE", 16,
     {"X...X...X...X...", nullptr, nullptr, nullptr, nullptr, nullptr, "..x...x...x...x.", "..X...X...X...X.",
      "X...............", nullptr},
     "XXXXXXXXXXXXXXXX", {}, {}},
    {"SCHWARZE KATZE", 16,
     {"X...X...X...X...", nullptr, "x.......x.......", nullptr, "....x.......x...", nullptr, nullptr, nullptr, nullptr,
      "x.x.x.x.x.x.x.x."},
     nullptr, {}, {}},
    {"RABENFLUG", 16,
     {"X...X...X...X...", nullptr, "x....x....x....", "....X.......X...", nullptr, "x..x..x", "x.x.x.x.x.x.x.x.",
      nullptr, nullptr, "x....x.x"},
     nullptr, {}, {}},
    {"TRANK", 16,
     {"X...X...X...X...", nullptr, "x.x..x.x", nullptr, nullptr, nullptr, "x.xx.x.xx.xx.x.x", nullptr, nullptr,
      nullptr},
     nullptr, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 4, 0, 0, 0, 0, 0, 0, 0}},
    {"HALBMOND", 16,
     {"X.....x.X.....x.", nullptr, nullptr, "....x.......x...", nullptr, nullptr, "xxxx", nullptr, nullptr, "x.x."},
     nullptr, {0, 0, 0, 0, 0, 0, 6, 0, 0, 7}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"NEBELBANN", 16,
     {"X...X...X...X...", nullptr, "x...............", nullptr, "....X.......X...", "x.x.x.x", nullptr,
      "..x...x...x...x.", nullptr, nullptr},
     nullptr, {0, 0, 3, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 5, 0, 0, 0, 0}},
    {"KESSELFEUER", 32,
     {"X...X...X...X...X...X...X...X.X.", nullptr, nullptr, "....x.......x.......x.......x2x8",
      nullptr, nullptr, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x...", "..x...x...x...x...x...x...x.....",
      "X...............................", nullptr},
     nullptr, {}, {}},
};
} // namespace

void loadFactoryPatterns(Pattern *patterns)
{
    for (int i = 0; i < NPATTERN; ++i)
        patterns[i].clear();
    int n = (int)(sizeof(FACTORY) / sizeof(FACTORY[0]));
    for (int i = 0; i < n && i < NPATTERN; ++i) {
        const Def &d = FACTORY[i];
        Pattern &p = patterns[i];
        p.master = (uint8_t)d.master;
        std::strncpy(p.name, d.name, sizeof(p.name) - 1);
        for (int t = 0; t < NINST; ++t) {
            if (d.t[t])
                p.setTrack(t, d.t[t]);
            else
                p.t[t].len = (uint8_t)d.master;
            if (d.scale[t])
                p.t[t].scale = (uint8_t)(d.scale[t] - 1);
            if (d.dir[t])
                p.t[t].dir = (uint8_t)(d.dir[t] - 1);
        }
        if (d.gacc)
            for (int s = 0; d.gacc[s] && s < MAXSTEP; ++s)
                p.gacc[s] = d.gacc[s] == 'X';
    }
}
} // namespace hk
