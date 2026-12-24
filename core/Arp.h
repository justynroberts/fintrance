// Pattern generator: writes a 16-step grid in one of six styles from a seed.
// A step holds a rung of the held chord (1..8, 0 is a rest), an accent and a tie into the previous note.
#pragma once
#include "Dsp.h"
#include "Params.h"

namespace fintrance {

struct ArpStep { int rung = 0; bool accent = false, tie = false; };

inline void generatePattern(int style, uint32_t seed, ArpStep out[kArpSteps]) {
    Rng r; r.s = seed * 2654435761u + 0x9E3779B9u; if (r.s == 0) r.s = 1;
    for (int i = 0; i < 4; ++i) r.next();
    auto pick = [&](int n) { return (int) (r.next() % (uint32_t) n); };
    for (int i = 0; i < kArpSteps; ++i) out[i] = ArpStep();
    auto clampRung = [](int v) { return std::clamp(v, 1, kArpRungs); };
    switch (style) {
        case 0: { // Rolling: constant 16ths, a four-note cell per beat that lifts through the bar
            static const int cells[8][4] = {{0, 2, 1, 2}, {0, 1, 2, 1}, {0, 2, 1, 3}, {0, 3, 1, 2}, {0, 1, 2, 3}, {0, 2, 3, 2}, {2, 1, 0, 1}, {0, 2, 0, 3}};
            static const int lifts[6][4] = {{0, 0, 1, 0}, {0, 1, 1, 2}, {0, 1, 0, 2}, {0, 0, 1, 2}, {0, 1, 2, 3}, {0, 2, 1, 3}};
            const int a = pick(8), b = pick(8), l = pick(6), form = pick(3);
            for (int beat = 0; beat < 4; ++beat) {
                const int* cell = cells[(form == 0 ? (beat == 2) : form == 1 ? (beat & 1) : (beat == 3)) ? b : a];
                for (int i = 0; i < 4; ++i) { out[beat * 4 + i].rung = clampRung(1 + cell[i] + lifts[l][beat]); out[beat * 4 + i].accent = i == 0; }
            }
            break;
        }
        case 1: { // Anthem: long notes in 3-3-2 style groups, a line that climbs to a peak and falls
            static const int groups[5][6] = {{3, 3, 2, 3, 3, 2}, {3, 3, 2, 2, 2, 4}, {4, 2, 2, 3, 3, 2}, {3, 3, 4, 2, 2, 2}, {6, 2, 3, 3, 2, 0}};
            static const int lines[5][6] = {{2, 3, 4, 5, 4, 3}, {3, 4, 3, 5, 6, 4}, {1, 3, 4, 3, 5, 4}, {4, 3, 5, 4, 6, 5}, {2, 4, 3, 5, 4, 2}};
            const int g = pick(5), l = pick(5), shift = pick(2);
            int at = 0;
            for (int i = 0; i < 6 && at < kArpSteps; ++i) {
                const int len = groups[g][i]; if (len == 0) break;
                out[at].rung = clampRung(lines[l][i] + shift); out[at].accent = i == 0 || i == 3;
                for (int k = 1; k < len && at + k < kArpSteps; ++k) { out[at + k].rung = out[at].rung; out[at + k].tie = k < len - 1 || len <= 2; }
                if (len >= 3) { out[at + len - 1].rung = 0; out[at + len - 1].tie = false; }
                at += len;
            }
            break;
        }
        case 2: { // Pluck: single hits on a dotted grid, stepping up the chord
            static const int groups[4][6] = {{3, 3, 3, 3, 4, 0}, {3, 3, 2, 3, 3, 2}, {3, 3, 3, 3, 2, 2}, {2, 3, 3, 2, 3, 3}};
            const int g = pick(4), start = 1 + pick(2), dir = pick(3);
            int at = 0;
            for (int i = 0; i < 6 && at < kArpSteps; ++i) {
                const int len = groups[g][i]; if (len == 0) break;
                const int walk = dir == 0 ? i : dir == 1 ? (i < 3 ? i : 5 - i) : (i % 3) + (i / 3);
                out[at].rung = clampRung(start + walk); out[at].accent = at % 4 == 0;
                at += len;
            }
            break;
        }
        case 3: { // Offbeat: the bass sits between the kicks
            const int pickup = pick(4), hi = pick(3);
            for (int beat = 0; beat < 4; ++beat) {
                out[beat * 4 + 2].rung = 1; out[beat * 4 + 2].accent = true;
                if (pickup == 1 || (pickup == 2 && (beat & 1)) || (pickup == 3 && beat == 3)) out[beat * 4 + 3].rung = hi == 0 ? 1 : hi + 1;
            }
            break;
        }
        case 4: { // Gated: a trance-gate rhythm for held chords
            static const char* gates[6] = {"x.xxx.xxx.xxx.x.", "xx.xx.x.xx.xx.x.", "x.x.xx.xx.x.xxx.", "xxx.xx.xxxx.xx.x", "x..xx.x.x..xx.xx", "x.xxxx.xx.xxxx.x"};
            const char* g = gates[pick(6)];
            for (int i = 0; i < kArpSteps; ++i) { if (g[i] == 'x') out[i].rung = 1; out[i].accent = i % 4 == 0 && g[i] == 'x'; }
            break;
        }
        default: { // Random
            for (int i = 0; i < kArpSteps; ++i) {
                const int roll = pick(100);
                if (roll < 20 && i > 0) continue;
                out[i].rung = 1 + pick(5); out[i].accent = pick(4) == 0;
                if (roll > 86 && i > 0 && out[i - 1].rung > 0) { out[i].tie = true; out[i].rung = out[i - 1].rung; }
            }
            if (out[0].rung == 0) out[0].rung = 1;
            break;
        }
    }
}

} // namespace fintrance
