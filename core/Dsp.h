// Small DSP building blocks shared by the voice and the effects.
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace fintrance {

constexpr float kPi = 3.14159265358979323846f;

// exact float comparison, spelled so it does not trip -Wfloat-equal
inline bool same(float a, float b) { return !(a < b) && !(a > b); }

inline float midiToHz(float note) { return 440.0f * std::exp2((note - 69.0f) / 12.0f); }
inline float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }

// Soft clip, close to tanh, cheap enough for per-sample use.
inline float softClip(float x) {
    x = std::clamp(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

struct Rng {
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }      // 0..1
    float bi() { return uni() * 2.0f - 1.0f; }                                 // -1..1
};

// Stateless hash to -1..1, used for sample-and-hold LFO steps.
inline float hashBipolar(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return (float) (x >> 8) * (2.0f / 16777216.0f) - 1.0f;
}

// ADSR with exponential segments. Attack reaches 1.0 in exactly `a` seconds;
// decay and release cover 99% of their distance in `d` and `r` seconds.
struct Envelope {
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float level = 0;
    void gate(bool on) { if (on) stage = Attack; else if (stage != Idle) stage = Release; }
    void reset() { stage = Idle; level = 0; }
    bool active() const { return stage != Idle; }
    float advance(float dt, float a, float d, float s, float r) {
        switch (stage) {
            case Attack:
                level += (1.2f - level) * (1.0f - std::exp(-dt * 1.7917595f / a));
                if (level >= 1.0f) { level = 1.0f; stage = Decay; }
                break;
            case Decay:
                level += (s - level) * (1.0f - std::exp(-dt * 4.6051702f / d));
                if (std::abs(level - s) < 1e-4f) { level = s; stage = Sustain; }
                break;
            case Sustain:
                level += (s - level) * (1.0f - std::exp(-dt * 200.0f));
                break;
            case Release:
                level -= level * (1.0f - std::exp(-dt * 4.6051702f / r));
                if (level < 1e-4f) { level = 0; stage = Idle; }
                break;
            case Idle: break;
        }
        return level;
    }
};

// One stage of a topology-preserving state variable filter.
struct Svf {
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    // Returns low, band, high through references; g = tan(pi fc / fs), k = 1/Q.
    inline void tick(float x, float g, float k, float& lp, float& bp, float& hp) {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

inline float lfoShape(int shape, double phaseTotal, uint32_t seed) {
    const double cyc = std::floor(phaseTotal);
    const float p = (float) (phaseTotal - cyc);
    switch (shape) {
        case 0: return std::sin(2.0f * kPi * p);
        case 1: return p < 0.25f ? 4.0f * p : p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f;
        case 2: return 2.0f * p - 1.0f;
        case 3: return 1.0f - 2.0f * p;
        case 4: return p < 0.5f ? 1.0f : -1.0f;
        case 5: return hashBipolar(seed + (uint32_t) (int64_t) cyc * 2654435761u);
        default: {
            const float a = hashBipolar(seed + (uint32_t) (int64_t) cyc * 2654435761u);
            const float b = hashBipolar(seed + (uint32_t) ((int64_t) cyc + 1) * 2654435761u);
            const float t = p * p * (3.0f - 2.0f * p);
            return a + (b - a) * t;
        }
    }
}

} // namespace fintrance
