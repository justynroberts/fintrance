// Pattern generator: writes a 16-step grid in one of twelve styles from a seed.
// A step holds a rung of the held chord (1..8, 0 is a rest), an accent and a tie into the previous note.
#pragma once
#include "Dsp.h"
#include "Params.h"

namespace tenet {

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
        case 6: { // Triplet: three-step cells rolling over the four-beat bar
            static const int cells[8][3] = {{0, 1, 2}, {0, 2, 1}, {2, 1, 0}, {0, 2, 4}, {0, 1, 3}, {1, 0, 2}, {0, 3, 2}, {0, 4, 2}};
            const int a = pick(8), b = pick(8), lift = pick(3), swap = 2 + pick(2);
            for (int i = 0; i < kArpSteps; ++i) {
                const int cell = i / 3;
                out[i].rung = clampRung(1 + (cell % swap == swap - 1 ? cells[b] : cells[a])[i % 3] + (cell * lift) / 3);
                out[i].accent = i % 3 == 0;
            }
            break;
        }
        case 7: { // Psy bass: rests on the kick, three driving notes after it
            const int gap = pick(4), top = pick(4), last = pick(4), turn = pick(3);
            for (int i = 0; i < kArpSteps; ++i) {
                const int beat = i / 4, s = i % 4;
                if (s == 0 || (gap == 1 && beat == 3 && s == 1) || (gap == 2 && (beat & 1) && s == 3)) continue;
                out[i].rung = 1; out[i].accent = s == 1 + (top & 1);
                if (s == 3 && ((top == 1 && (beat & 1)) || (top == 2 && beat == 3) || top == 3)) out[i].rung = 2 + (turn == 2);
                if (beat == 3 && s >= last) out[i].rung = clampRung(1 + turn + (s == 3));
            }
            break;
        }
        case 8: { // Stabs: a few syncopated hits for held chords, some of them held on
            static const char* hits[12] = {"x..x..x.....x...", "..x...x...x..x..", "x.....x..x......", "x..x......x..x..", "...x..x....x..x.", "x..x..x..x..x...",
                                           "x...x..x..x.....", "..x..x....x..x..", "x......x..x...x.", "x.x....x.x......", "....x..x....x.x.", "x..x.x....x..x.x"};
            const char* h = hits[pick(12)]; const int hold = pick(3);
            for (int i = 0; i < kArpSteps; ++i) {
                if (h[i] == 'x') { out[i].rung = 1; out[i].accent = i == 0 || pick(3) == 0; }
                else if (hold > 0 && i > 0 && h[i - 1] == 'x' && (hold == 2 || (i & 1))) { out[i].rung = 1; out[i].tie = true; }
            }
            break;
        }
        case 9: { // Call: a short phrase, then the same phrase with a new ending
            static const char* rhythm[6] = {"x.xx.x..", "x..x.xx.", "xx.x..x.", "x.x.xx..", "x..xx.x.", "xxx..x.."};
            const char* g = rhythm[pick(6)];
            int walk[8], at = pick(3);
            for (int& w : walk) { w = at; at = std::clamp(at + pick(5) - 2, 0, 5); }
            const int turn = pick(2) ? 2 : -2, from = 3 + pick(3);
            for (int i = 0; i < kArpSteps; ++i) {
                const int s = i & 7;
                if (g[s] != 'x') continue;
                out[i].rung = clampRung(1 + walk[s] + (i >= 8 && s >= from ? turn : 0)); out[i].accent = s == 0 || s == 5;
            }
            break;
        }
        case 10: { // Climb: a run that keeps rising, stepping back as it goes
            static const int moves[6][4] = {{1, 1, -1, 0}, {2, -1, 1, -1}, {1, 1, 1, -2}, {2, 1, -2, 0}, {1, -1, 2, -1}, {2, -1, 2, -2}};
            const int* m = moves[pick(6)]; const int start = 1 + pick(3), fall = pick(3), every = 2 + pick(3);
            int r2 = start;
            for (int i = 0; i < kArpSteps; ++i) {
                out[i].rung = clampRung(fall == 1 && i >= 12 ? r2 - (i - 11) : fall == 2 ? kArpRungs + 1 - r2 : r2);
                out[i].accent = i % 4 == 0;
                if (i < 12 || fall != 1) r2 = std::clamp(r2 + m[i % 4] + (i % (every * 2) == every ? 1 : 0), 1, kArpRungs);
            }
            break;
        }
        case 11: { // Euclid: hits spread as evenly as they will go, notes cycling against the rhythm
            static const int counts[6] = {5, 7, 9, 10, 11, 6};
            const int hits = counts[pick(6)], turn = pick(kArpSteps), cycle = 2 + pick(4), step = 1 + pick(2);
            int n = 0;
            for (int i = 0; i < kArpSteps; ++i) {
                if (((i + turn) * hits) % kArpSteps >= hits) continue;
                out[i].rung = clampRung(1 + (n * step) % (cycle + 1)); out[i].accent = n % cycle == 0; ++n;
            }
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

} // namespace tenet
