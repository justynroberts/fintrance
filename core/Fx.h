// Bus effects: half-band decimator, chorus, delay, reverb.
#pragma once
#include "Dsp.h"
#include <vector>

namespace fintrance {

// 2:1 decimator. 97-tap Kaiser-windowed half-band FIR; delay is 48 input samples (24 output samples).
struct Decimator {
    static constexpr int kTaps = 97, kHalf = 48, kLatencyOut = 24;
    float odd[kHalf / 2] = {};  // coefficients at centre offsets 1, 3, ... 47
    float buf[2][128] = {};
    uint32_t w = 0;
    Decimator() {
        auto bessel = [](double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; };
        const double beta = 9.0, pi = 3.14159265358979323846;
        for (int j = 0; j < kHalf / 2; ++j) {
            const int m = 2 * j + 1;
            const double r = m / (double) kHalf, win = bessel(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / bessel(beta);
            odd[j] = (float) (std::sin(pi * m / 2.0) / (pi * m) * win);
        }
        // normalise DC gain to exactly 1: 0.5 (centre) + 2 * sum(odd) = 1
        double s = 0; for (float c : odd) s += c;
        const float fix = (float) (0.25 / s);
        for (float& c : odd) c *= fix;
    }
    void reset() { for (auto& c : buf) for (float& x : c) x = 0; w = 0; }
    // in: 2n samples per channel, out: n samples per channel
    void process(const float* inL, const float* inR, float* outL, float* outR, int n) {
        for (int i = 0; i < n; ++i) {
            buf[0][w & 127] = inL[2 * i]; buf[1][w & 127] = inR[2 * i]; ++w;
            buf[0][w & 127] = inL[2 * i + 1]; buf[1][w & 127] = inR[2 * i + 1]; ++w;
            const uint32_t c = w - 1u - (uint32_t) kHalf; // centre sample
            float l = 0.5f * buf[0][c & 127], r = 0.5f * buf[1][c & 127];
            for (int j = 0; j < kHalf / 2; ++j) {
                const uint32_t m = (uint32_t) (2 * j + 1);
                l += odd[j] * (buf[0][(c - m) & 127] + buf[0][(c + m) & 127]);
                r += odd[j] * (buf[1][(c - m) & 127] + buf[1][(c + m) & 127]);
            }
            outL[i] = l; outR[i] = r;
        }
    }
};

struct DelayLine {
    std::vector<float> b;
    uint32_t mask = 0, w = 0;
    void resize(int minSize) { uint32_t n = 1; while (n < (uint32_t) minSize) n <<= 1; b.assign((size_t) n, 0.0f); mask = n - 1; w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.0f); }
    inline void push(float x) { b[(size_t) (w & mask)] = x; ++w; }
    inline float tap(float delay) const { // delay in samples behind the most recent push, >= 1
        const uint32_t d = (uint32_t) delay; const float f = delay - (float) d;
        const uint32_t i = w - 1u - d;
        return b[(size_t) (i & mask)] * (1.0f - f) + b[(size_t) ((i - 1u) & mask)] * f;
    }
    inline float tapInt(int delay) const { return b[(size_t) ((w - 1u - (uint32_t) delay) & mask)]; }
};

struct Chorus {
    DelayLine dl[2];
    float phase = 0, sr = 48000;
    void prepare(float sampleRate) { sr = sampleRate; for (auto& d : dl) d.resize((int) (sr * 0.05f)); phase = 0; }
    void process(float* l, float* r, int n, float rateHz, float depth, float mix) {
        const float inc = rateHz / sr, base1 = 0.007f * sr, base2 = 0.012f * sr, dep = depth * 0.004f * sr;
        for (int i = 0; i < n; ++i) {
            dl[0].push(l[i]); dl[1].push(r[i]);
            const float a = std::sin(2 * kPi * phase), b = std::sin(2 * kPi * (phase + 0.25f)), c = std::sin(2 * kPi * (phase + 0.5f)), d = std::sin(2 * kPi * (phase + 0.75f));
            const float wl = 0.5f * (dl[0].tap(base1 + dep * a) + dl[0].tap(base2 + dep * c));
            const float wr = 0.5f * (dl[1].tap(base1 + dep * b) + dl[1].tap(base2 + dep * d));
            l[i] += mix * (wl - 0.5f * l[i]);
            r[i] += mix * (wr - 0.5f * r[i]);
            phase += inc; if (phase >= 1.0f) phase -= 1.0f;
        }
    }
};

struct StereoDelay {
    DelayLine dl[2];
    float sr = 48000, cur = 0, lp[2] = {};
    void prepare(float sampleRate) { sr = sampleRate; for (auto& d : dl) d.resize((int) (sr * 8.2f)); cur = 0; lp[0] = lp[1] = 0; }
    void process(float* l, float* r, int n, float timeSec, float feedback, bool ping, float tone, float mix) {
        const float target = std::clamp(timeSec * sr, 8.0f, sr * 8.0f);
        if (cur <= 0) cur = target;
        const float coef = 1.0f - std::exp(-2 * kPi * (300.0f * std::pow(60.0f, tone)) / sr);
        for (int i = 0; i < n; ++i) {
            cur += (target - cur) * 0.0005f; // slewed time change glides like tape
            const float dL = dl[0].tap(cur), dR = dl[1].tap(cur);
            lp[0] += coef * (dL - lp[0]); lp[1] += coef * (dR - lp[1]);
            if (ping) {
                dl[0].push(0.5f * (l[i] + r[i]) + feedback * lp[1] + 1e-20f);
                dl[1].push(feedback * lp[0]);
            } else {
                dl[0].push(l[i] + feedback * lp[0] + 1e-20f);
                dl[1].push(r[i] + feedback * lp[1] + 1e-20f);
            }
            l[i] += mix * dL; r[i] += mix * dR;
        }
    }
};

// 8-line feedback delay network with a Householder mixing matrix.
struct Reverb {
    static constexpr int kLines = 8;
    DelayLine line[kLines], ap[4];
    float damp[kLines] = {}, gain[kLines] = {}, sr = 48000;
    int len[kLines] = {}, apLen[4] = {};
    float lastSize = -1;
    void prepare(float sampleRate) {
        sr = sampleRate;
        const float ms[kLines] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.3f, 67.1f, 73.9f};
        const float apMs[4] = {4.7f, 7.3f, 5.9f, 8.3f};
        for (int i = 0; i < kLines; ++i) { len[i] = (int) (ms[i] * 0.001f * sr) | 1; line[i].resize(len[i] + 4); damp[i] = 0; }
        for (int i = 0; i < 4; ++i) { apLen[i] = (int) (apMs[i] * 0.001f * sr) | 1; ap[i].resize(apLen[i] + 4); }
        lastSize = -1;
    }
    void process(float* l, float* r, int n, float size, float damping, float mix) {
        if (!same(size, lastSize)) {
            const float t60 = 0.3f * std::pow(40.0f, size);
            for (int i = 0; i < kLines; ++i) gain[i] = std::pow(10.0f, -3.0f * (float) len[i] / (sr * t60));
            lastSize = size;
        }
        const float dc = 1.0f - std::exp(-2 * kPi * (16000.0f * std::pow(0.06f, damping)) / sr);
        for (int i = 0; i < n; ++i) {
            float inL = l[i], inR = r[i];
            for (int a = 0; a < 2; ++a) { // two series allpass diffusers per side
                float d = ap[a].tapInt(apLen[a] - 1); float v = inL + 0.6f * d; ap[a].push(v); inL = d - 0.6f * v;
                d = ap[a + 2].tapInt(apLen[a + 2] - 1); v = inR + 0.6f * d; ap[a + 2].push(v); inR = d - 0.6f * v;
            }
            float out[kLines], sum = 0;
            for (int k = 0; k < kLines; ++k) {
                const float y = line[k].tapInt(len[k] - 1);
                damp[k] += dc * (y - damp[k]);
                out[k] = damp[k] * gain[k]; sum += out[k];
            }
            sum *= 2.0f / kLines;
            for (int k = 0; k < kLines; ++k) line[k].push((k & 1 ? inR : inL) * 0.5f + out[k] - sum + 1e-20f);
            const float wl = out[0] - out[2] + out[4] - out[6], wr = out[1] - out[3] + out[5] - out[7];
            l[i] += mix * (0.6f * wl - 0.35f * l[i]);
            r[i] += mix * (0.6f * wr - 0.35f * r[i]);
        }
    }
};

} // namespace fintrance
