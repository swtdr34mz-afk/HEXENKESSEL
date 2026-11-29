/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HEXENKESSEL) */
/* A pattern, as the HexDrums keeps one: ten tracks of up to 64 steps, and the global accent track. Each step on or
 * off, with its accent, its ratchets (1..8 hits inside the step), its odds (always; 1/8 .. 7/8 of the passes; or a
 * chance: 10 / 25 / 50 / 75 / 90 %) and its microtiming (up to half a step early or late). Each track its own length
 * (LAST), scale (its speed: 1/8 .. 4 times), play direction (forward, backward, ping-pong, ping-pong with the ends
 * twice, random) and shuffle; the master length (M1 .. M64, in sixteenths) after which every track starts again. */
#pragma once
#include <cstdint>
#include "Params.h"

namespace hk
{
constexpr int MAXSTEP = 64;
enum StepFlag : uint8_t { S_ON = 1, S_ACC = 2 };
enum Dir : uint8_t { DIR_FWD, DIR_BWD, DIR_PP, DIR_PP2, DIR_RND, NDIR };
constexpr int NSCALE = 8, SCALE_ONE = 4;
extern const float SCALE_SPEED[NSCALE];        /* 1/8, 1/4, 1/2, 3/4, 1, 3/2, 2, 4 */
extern const char *const SCALE_NAME[NSCALE];
extern const char *const DIR_NAME[NDIR];
constexpr int NODDS = 13;                      /* 0 always, 1..7 = n/8 of the passes, 8..12 = 10/25/50/75/90 % */
extern const char *const ODDS_NAME[NODDS];

struct Step {
    uint8_t f = 0;          /* StepFlag */
    uint8_t rep = 1;        /* the ratchets, 1..8 */
    uint8_t odds = 0;       /* 0..12 */
    int8_t shift = 0;       /* -50..+50: a percentage of a step */
};

struct Track {
    uint8_t len = 16;       /* 1..64 */
    uint8_t scale = SCALE_ONE;
    uint8_t dir = DIR_FWD;
    uint8_t shuffle = 0;    /* 0..7: none .. 50 % of a step late on the even steps */
};

struct Pattern {
    Step s[NINST][MAXSTEP];
    Track t[NINST];
    bool gacc[MAXSTEP];     /* the global accent: every voice on that step accented */
    uint8_t master = 16;    /* the master length, 1..64 sixteenths */
    char name[20] = {};
    Pattern() { clear(); }
    void clear()
    {
        for (auto &tr : s)
            for (auto &x : tr)
                x = Step();
        for (auto &tr : t)
            tr = Track();
        for (auto &a : gacc)
            a = false;
        master = 16;
        name[0] = 0;
    }
    bool empty() const
    {
        for (auto &tr : s)
            for (auto &x : tr)
                if (x.f & S_ON)
                    return false;
        return true;
    }
    /* a track written as text: '.' rest, 'x' a hit, 'X' accented, '2'..'8' ratchets, '?' a 50 % chance, '-' late
     * (a quarter of a step), '<' early; its length the text's (up to 64) */
    void setTrack(int track, const char *txt);
};
} // namespace hk
