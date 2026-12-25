// Named patterns, separate from the sounds. A pattern is the grid plus how it is played; picking one leaves the sound alone.
// Grid: one token per step: "." rest, "1".."8" rung, "_" tie, "!" after a rung for an accent.
#pragma once
#include "Params.h"

namespace tenet {

inline bool isPatternParam(int id) { return id >= pArpOn && id < kNumParams; }

struct NamedPattern {
    const char* name;
    const char* group;
    const char* grid;
    int mode = amPattern, rate = 3;
    float gate = 0.55f, swing = 0;
    int length = 16, rise = 0;
};

inline const std::vector<NamedPattern>& namedPatterns() {
    static const std::vector<NamedPattern> p = {
        // ---- rolling 16ths ----
        {"Roller", "Rolling", "1! 3 2 3  1! 4 2 4  1! 3 2 3  2! 5 3 4"},
        {"Sky Climber", "Rolling", "1! 2 3 2  1! 3 4 3  2! 3 4 3  2! 4 5 4", amPattern, 3, 0.5f, 0, 16, 4},
        {"Night Drive", "Rolling", "1! 2 4 2  3! 2 4 2  1! 2 5 2  3! 2 4 3"},
        {"Pinwheel", "Rolling", "5! 3 1 3  4! 3 1 3  5! 3 1 3  6! 4 2 4"},
        {"Tide", "Rolling", "1! 2 3 4  5! 4 3 2  1! 2 3 4  6! 5 4 3"},
        {"Glider", "Rolling", "3! 1 2 4  3! 1 2 5  3! 1 2 4  6! 5 4 2"},
        {"Slipstream", "Rolling", "1! 4 3 4  2! 4 3 5  1! 4 3 4  2! 6 5 4", amPattern, 3, 0.45f},
        {"Palindrome", "Rolling", "1! 2 3 5  4! 2 3 6  6! 3 2 4  5! 3 2 1"},
        // ---- melodies ----
        {"Anthem Line", "Melody", "3! _ .  4 _ .  3 _  5! _ .  4 _ .  3 _", amPattern, 3, 0.9f},
        {"Sunrise", "Melody", "1! _ _  2 _ _  3 _  4! _ _  5 _ _  6 _", amPattern, 3, 0.9f},
        {"Homecoming", "Melody", "5! _ _  4 _ _  3 _  4! _ _  3 _  2 _ _", amPattern, 3, 0.92f},
        {"Lighthouse", "Melody", "4! _ _ .  4 _ 5 _  6! _ _ .  5 _ 3 _", amPattern, 3, 0.9f},
        {"Letter Home", "Melody", "2! _ 3 _  5 _ _ .  4! _ 3 _  2 _ 1 _", amPattern, 3, 0.88f},
        {"Long Goodbye", "Melody", "6! _ _ _  5 _ _ _  4! _ _ _  3 _ 2 _", amPattern, 3, 0.96f},
        {"Skip Rope", "Melody", "3! . 3 5  . 4 . 3  2! . 2 4  . 3 . 1", amPattern, 3, 0.6f},
        {"Two Voices", "Melody", "1! . 5 .  2 . 6 .  1! . 5 .  3 . 7 _", amPattern, 3, 0.7f},
        // ---- plucks ----
        {"Dotted Steps", "Pluck", "1! . . 2  . . 3 .  . 4! . .  5 . . .", amPattern, 3, 0.5f},
        {"Raindrops", "Pluck", "5! . . 3  . . 6 .  . 4 . .  2! . 3 .", amPattern, 3, 0.4f},
        {"Stepping Stones", "Pluck", "1! . 2 .  . 3 . 4  . . 5! .  4 . 2 .", amPattern, 3, 0.45f},
        {"Ping", "Pluck", "4! . . .  . . 6 .  . . . 5!  . . . .", amPattern, 3, 0.35f},
        {"Music Box", "Pluck", "5! 6 7 .  6 5 . 3  5! 6 7 .  8 7 . 5", amPattern, 3, 0.4f},
        {"Marimba Walk", "Pluck", "1! . 3 4  . 3 . 2  1! . 3 5  . 4 3 .", amPattern, 3, 0.4f},
        {"Crystals", "Pluck", "8! . 6 .  7 . 5 .  6! . 4 .  5 . 3 .", amPattern, 5, 0.5f},
        // ---- threes ----
        {"Three Over Four", "Threes", "1! 2 3  1! 2 3  1! 2 4  1! 2 4  1! 3 5  4!"},
        {"Waltz Engine", "Threes", "1! 3 5  3 5 3  1! 4 6  4 6 4", amPattern, 3, 0.55f, 0, 12},
        {"Triplet Rush", "Threes", "1! 2 3  2! 3 4  3! 4 5  4! 3 2", amPattern, 4, 0.55f, 0, 12},
        {"Five Alive", "Threes", "1! 3 2 4 3  1! 3 2 5 4", amPattern, 3, 0.5f, 0, 10},
        {"Seven Bridges", "Threes", "1! 3 5 4  2! 4 3  1! 3 5 6  4! 3 2", amPattern, 3, 0.5f, 0, 14},
        // ---- bass ----
        {"Offbeat Pump", "Bass", ". . 1! .  . . 1! .  . . 1! .  . . 1! 1", amPattern, 3, 0.8f},
        {"Psy Gallop", "Bass", ". 1! 1 1  . 1! 1 1  . 1! 1 1  . 1! 1 1", amPattern, 3, 0.5f},
        {"Psy Turn", "Bass", ". 1! 1 1  . 1! 1 2  . 1! 1 1  . 1! 2 3", amPattern, 3, 0.5f},
        {"Acid Runner", "Bass", "1! 1 2 _  1 . 3! 1  1 2! _ 1  . 1 4! 2", amPattern, 3, 0.7f},
        {"Acid Rain", "Bass", "1! . 1 3  _ 1 . 2!  1 1 . 4!  _ 1 2 .", amPattern, 3, 0.75f},
        {"Octave Bounce", "Bass", "1! . 2 .  1! . 2 .  1! . 2 .  1! 1 2 1", amPattern, 3, 0.45f},
        {"Undertow", "Bass", "1! _ . 1  . . 1! _  . 1 . .  1! . 2 .", amPattern, 3, 0.75f},
        {"Heavy Boots", "Bass", "1! _ _ .  . . 1 .  1! _ . .  2 _ 1 .", amPattern, 3, 0.8f},
        // ---- chords ----
        {"Trance Gate", "Chords", "1! . 1 1  1! . 1 1  1! . 1 1  1! . 1 .", amChord, 3, 0.6f},
        {"Broken Gate", "Chords", "1! . 1 1  . 1 1 .  1! . 1 .  1 1 . 1", amChord, 3, 0.55f},
        {"Strobe", "Chords", "1! 1 1 1  1! 1 1 1  1! 1 1 1  1! 1 1 1", amChord, 3, 0.35f},
        {"Three Three Two", "Chords", "1! _ .  1 _ .  1 _  1! _ .  1 _ .  1 _", amChord, 3, 0.8f},
        {"House Stabs", "Chords", ". . 1! .  . 1 . .  . . 1! .  1 . . .", amChord, 3, 0.45f, 0.15f},
        {"Rave Piano", "Chords", "1! . . 1  . . 1! .  . 1 . 1!  . . 1 .", amChord, 3, 0.6f},
        {"Big Chords", "Chords", "1! _ _ _  _ _ . .  1! _ _ _  1 _ _ .", amChord, 3, 0.95f},
        {"Dub Skank", "Chords", ". . . .  1! . . .  . . . .  1! . . 1", amChord, 3, 0.35f, 0.2f},
        // ---- walking modes: the grid is only the rhythm ----
        {"Up", "Walk", "1! 1 1 1  1! 1 1 1  1! 1 1 1  1! 1 1 1", amUp},
        {"Down", "Walk", "1! 1 1 1  1! 1 1 1  1! 1 1 1  1! 1 1 1", amDown},
        {"Up and Down", "Walk", "1! 1 1 1  1! 1 1 1  1! 1 1 1  1! 1 1 1", amUpDown},
        {"Up in Threes", "Walk", "1! 1 .  1! 1 .  1! 1 .  1! 1 .  1! 1  1! .", amUp},
        {"Shuffle Walk", "Walk", "1! 1 1 1  1! . 1 1  1! 1 1 1  1! . 1 .", amUpDown, 3, 0.5f, 0.35f},
        {"Dice", "Walk", "1! . 1 1  . 1 1! .  1 1 . 1  1! . 1 1", amRandom, 3, 0.5f},
    };
    return p;
}

// Every pattern parameter a named pattern sets, in id order from pArpMode. Latch is left as the player has it.
inline void applyNamedPattern(const NamedPattern& np, float* params) {
    params[pArpOn] = 1; params[pArpMode] = (float) np.mode; params[pArpRate] = (float) np.rate;
    params[pArpGate] = np.gate; params[pArpSwing] = np.swing; params[pArpOct] = 1; params[pArpLen] = (float) np.length; params[pArpRise] = (float) np.rise;
    int step = 0;
    for (const char* c = np.grid; *c && step < kArpSteps; ++c) {
        if (*c == ' ') continue;
        const bool accent = c[1] == '!';
        params[stepParam(step, tNote)] = *c >= '1' && *c <= '8' ? (float) (*c - '0') : 0.0f;
        params[stepParam(step, tTie)] = *c == '_' ? 1.0f : 0.0f;
        params[stepParam(step, tAccent)] = accent ? 1.0f : 0.0f;
        if (accent) ++c;
        ++step;
    }
    for (; step < kArpSteps; ++step) for (int k = 0; k < kStepParamCount; ++k) params[stepParam(step, k)] = 0;
}

inline int findPattern(const std::string& name) {
    const auto& all = namedPatterns();
    for (int i = 0; i < (int) all.size(); ++i) if (name == all[(size_t) i].name) return i;
    return -1;
}

// The named pattern these parameter values amount to, or -1 once anything has been edited.
inline int matchPattern(const float* params) {
    std::vector<float> want((size_t) kNumParams);
    const auto& all = namedPatterns();
    for (int i = 0; i < (int) all.size(); ++i) {
        applyNamedPattern(all[(size_t) i], want.data());
        bool same = true;
        for (int id = pArpMode; id < kNumParams && same; ++id)
            if (id != pArpStyle) same = std::abs(params[id] - want[(size_t) id]) < 0.002f;
        if (same) return i;
    }
    return -1;
}

} // namespace tenet
