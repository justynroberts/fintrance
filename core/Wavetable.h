// Wavetables: band-limited mipmaps, factory table generators, WAV import.
#pragma once
#include "Fft.h"
#include "Params.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>

namespace tenet {

struct Wavetable {
    static constexpr int kFrameSize = 2048;
    static constexpr int kLevels = 11;          // 1024, 512 ... 1 harmonics
    static constexpr int kStride = kFrameSize + 4; // one guard sample before, three after
    static constexpr int kMaxFrames = 256;

    std::string name;
    int numFrames = 0;
    std::vector<float> data;

    // Pointer to sample 0 of a frame; indices -1 .. kFrameSize + 2 are valid.
    const float* frame(int level, int f) const {
        return data.data() + ((size_t) level * (size_t) numFrames + (size_t) f) * kStride + 1;
    }
    static int harmonics(int level) { return 1024 >> level; }
    // Highest level-of-detail that keeps every harmonic under maxHarmonics.
    static int levelFor(double maxHarmonics) {
        int l = 0;
        while (l < kLevels - 1 && (double) harmonics(l) > maxHarmonics) ++l;
        return l;
    }
};

// frames: numFrames * 2048 samples, one cycle per frame.
inline std::unique_ptr<Wavetable> buildWavetable(const std::vector<float>& frames, int numFrames, std::string name) {
    const int N = Wavetable::kFrameSize;
    numFrames = std::clamp(numFrames, 1, Wavetable::kMaxFrames);
    auto wt = std::make_unique<Wavetable>();
    wt->name = std::move(name);
    wt->numFrames = numFrames;
    wt->data.assign((size_t) Wavetable::kLevels * (size_t) numFrames * Wavetable::kStride, 0.0f);
    std::vector<std::complex<double>> spec((size_t) N), work((size_t) N);
    double peak = 0;
    for (int f = 0; f < numFrames; ++f) {
        for (int i = 0; i < N; ++i) spec[(size_t) i] = frames[(size_t) f * N + (size_t) i];
        fft(spec, false);
        spec[0] = 0;              // no DC
        spec[(size_t) N / 2] = 0; // no Nyquist bin
        for (int l = 0; l < Wavetable::kLevels; ++l) {
            const int h = std::min(Wavetable::harmonics(l), N / 2 - 1);
            work = spec;
            for (int k = h + 1; k < N - h; ++k) work[(size_t) k] = 0;
            fft(work, true);
            float* dst = wt->data.data() + ((size_t) l * (size_t) numFrames + (size_t) f) * Wavetable::kStride + 1;
            for (int i = 0; i < N; ++i) {
                dst[i] = (float) work[(size_t) i].real();
                if (l == 0) peak = std::max(peak, std::abs(work[(size_t) i].real()));
            }
        }
    }
    const float scale = peak > 1e-9 ? (float) (1.0 / peak) : 1.0f;
    for (int l = 0; l < Wavetable::kLevels; ++l)
        for (int f = 0; f < numFrames; ++f) {
            float* dst = wt->data.data() + ((size_t) l * (size_t) numFrames + (size_t) f) * Wavetable::kStride + 1;
            for (int i = 0; i < N; ++i) dst[i] *= scale;
            dst[-1] = dst[N - 1];
            dst[N] = dst[0]; dst[N + 1] = dst[1]; dst[N + 2] = dst[2];
        }
    return wt;
}

// ---- factory tables ------------------------------------------------------
namespace detail {
// Build one cycle from sine-series harmonic amplitudes amp[1..] and phases.
inline void additive(const std::vector<double>& amp, const std::vector<double>& phase, float* out) {
    const int N = Wavetable::kFrameSize;
    std::vector<std::complex<double>> s((size_t) N);
    for (size_t k = 1; k < amp.size() && k < (size_t) N / 2; ++k) {
        const double ph = k < phase.size() ? phase[k] : 0.0;
        // amp * sin(kx + ph)
        // Not std::polar: amplitudes can be negative, which it leaves undefined (NaN on Apple's libc++).
        const double mag = amp[k] * 0.5 * N, ang = ph - 1.5707963267948966;
        const std::complex<double> c(mag * std::cos(ang), mag * std::sin(ang));
        s[k] = c;
        s[(size_t) N - k] = std::conj(c);
    }
    fft(s, true);
    for (int i = 0; i < N; ++i) out[i] = (float) s[(size_t) i].real();
}
// Sampled single cycles from Adventure Kid Waveforms (CC0), dark to bright. Written by tools/build_waves.cpp.
struct SampledTable { int frames; int16_t data[12 * 512]; };
inline constexpr SampledTable kSampledTables[] = {
#include "Waves.inc"
};
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
} // namespace detail

inline std::unique_ptr<Wavetable> makeFactoryTable(int index) {
    const int N = Wavetable::kFrameSize, H = 1024;
    const double pi = 3.14159265358979323846;
    index = std::clamp(index, 0, (int) tableNames().size() - 1);
    int F = 64;
    std::vector<float> fr;
    if (index >= kDrawnTables) { // 512 stored points per cycle, brought up to 2048 without adding harmonics
        const auto& t = detail::kSampledTables[index - kDrawnTables];
        fr.assign((size_t) t.frames * N, 0.0f);
        std::vector<std::complex<double>> small(512), big((size_t) N);
        for (int f = 0; f < t.frames; ++f) {
            for (int i = 0; i < 512; ++i) small[(size_t) i] = t.data[f * 512 + i] / 32768.0;
            fft(small, false);
            std::fill(big.begin(), big.end(), 0.0);
            for (int k = 1; k < 256; ++k) { big[(size_t) k] = small[(size_t) k]; big[(size_t) (N - k)] = small[(size_t) (512 - k)]; }
            fft(big, true);
            for (int i = 0; i < N; ++i) fr[(size_t) f * N + (size_t) i] = (float) big[(size_t) i].real();
        }
        return buildWavetable(fr, t.frames, tableNames()[(size_t) index]);
    }
    auto alloc = [&](int n) { F = n; fr.assign((size_t) F * N, 0.0f); };
    std::vector<double> amp((size_t) H, 0.0), ph((size_t) H, 0.0);
    auto clear = [&] { std::fill(amp.begin(), amp.end(), 0.0); std::fill(ph.begin(), ph.end(), 0.0); };
    switch (index) {
        case 0: { // sine > triangle > saw > square
            alloc(64);
            std::vector<std::vector<double>> key(4, std::vector<double>((size_t) H, 0.0));
            key[0][1] = 1;
            for (int k = 1; k < H; k += 2) key[1][(size_t) k] = (((k - 1) / 2) % 2 ? -1.0 : 1.0) * 0.81 / (k * (double) k);
            for (int k = 1; k < H; ++k) key[2][(size_t) k] = 0.64 / k;
            for (int k = 1; k < H; k += 2) key[3][(size_t) k] = 0.8 / k;
            for (int f = 0; f < F; ++f) {
                const double t = f / (double) (F - 1) * 3.0;
                const int a = std::min(2, (int) t);
                for (int k = 1; k < H; ++k) amp[(size_t) k] = detail::lerp(key[(size_t) a][(size_t) k], key[(size_t) a + 1][(size_t) k], t - a);
                detail::additive(amp, ph, &fr[(size_t) f * N]);
            }
            break;
        }
        case 1: { // pulse width 50% > 4%
            alloc(64);
            for (int f = 0; f < F; ++f) {
                const double d = detail::lerp(0.5, 0.04, f / (double) (F - 1));
                for (int k = 1; k < H; ++k) { amp[(size_t) k] = 2.0 / (k * pi) * std::sin(k * pi * d); ph[(size_t) k] = pi / 2; }
                detail::additive(amp, ph, &fr[(size_t) f * N]);
            }
            break;
        }
        case 2: { // saw with a resonant peak climbing the harmonics
            alloc(64);
            for (int f = 0; f < F; ++f) {
                const double c = std::pow(72.0, f / (double) (F - 1));
                for (int k = 1; k < H; ++k) {
                    const double w = std::max(1.0, c * 0.18), x = (k - c) / w;
                    amp[(size_t) k] = (1.0 / k) * (0.35 + 5.0 * std::exp(-x * x)) / (1.0 + std::pow(k / (c * 3.0 + 4.0), 4.0));
                }
                detail::additive(amp, ph, &fr[(size_t) f * N]);
            }
            break;
        }
        case 3: { // vowel formants A E I O U at a 110 Hz reference pitch
            alloc(64);
            const double vowels[5][3] = {{800, 1150, 2900}, {400, 1600, 2700}, {270, 2300, 3000}, {450, 800, 2830}, {325, 700, 2700}};
            for (int f = 0; f < F; ++f) {
                const double t = f / (double) (F - 1) * 4.0;
                const int a = std::min(3, (int) t);
                for (int k = 1; k < H; ++k) {
                    const double hz = k * 110.0;
                    double v = 0.02;
                    for (int j = 0; j < 3; ++j) {
                        const double fc = detail::lerp(vowels[a][j], vowels[a + 1][j], t - a), bw = 90.0 + 40.0 * j;
                        const double x = (hz - fc) / bw;
                        v += (j == 0 ? 1.0 : j == 1 ? 0.6 : 0.3) * std::exp(-0.5 * x * x);
                    }
                    amp[(size_t) k] = v / std::pow((double) k, 0.4) * (hz > 6000 ? std::exp(-(hz - 6000) / 1500.0) : 1.0);
                }
                detail::additive(amp, ph, &fr[(size_t) f * N]);
            }
            break;
        }
        case 4: { // sine phase-modulated by its third harmonic, index 0 > 5
            alloc(64);
            for (int f = 0; f < F; ++f) {
                const double idx = 5.0 * f / (double) (F - 1);
                for (int i = 0; i < N; ++i) { const double x = 2 * pi * i / N; fr[(size_t) f * N + (size_t) i] = (float) std::sin(x + idx * std::sin(3 * x)); }
            }
            break;
        }
        case 5: { // windowed sync sweep, slave ratio 1 > 8
            alloc(64);
            for (int f = 0; f < F; ++f) {
                const double r = detail::lerp(1.0, 8.0, f / (double) (F - 1));
                for (int i = 0; i < N; ++i) { const double x = i / (double) N; fr[(size_t) f * N + (size_t) i] = (float) (std::sin(2 * pi * x * r) * std::sin(pi * x)); }
            }
            break;
        }
        case 6: { // organ registrations
            alloc(48);
            const int bars[9] = {1, 2, 3, 4, 6, 8, 10, 12, 16};
            const double regs[6][9] = {{8, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 8, 0, 0, 0, 0, 0, 0}, {8, 6, 8, 8, 4, 0, 0, 0, 0},
                                       {8, 8, 8, 8, 8, 8, 8, 8, 8}, {4, 0, 8, 0, 6, 8, 0, 6, 8}};
            for (int f = 0; f < F; ++f) {
                const double t = f / (double) (F - 1) * 5.0;
                const int a = std::min(4, (int) t);
                clear();
                for (int j = 0; j < 9; ++j) amp[(size_t) bars[j]] = detail::lerp(regs[a][j], regs[a + 1][j], t - a) / 8.0;
                detail::additive(amp, ph, &fr[(size_t) f * N]);
            }
            break;
        }
        case 7: { // stepped, bit-reduced sine
            alloc(32);
            for (int f = 0; f < F; ++f) {
                const double t = f / (double) (F - 1);
                const int steps = (int) std::round(detail::lerp(64, 4, std::sqrt(t)));
                const double q = detail::lerp(16, 2, t);
                for (int i = 0; i < N; ++i) {
                    const double x = std::floor(i / (double) N * steps) / steps;
                    fr[(size_t) f * N + (size_t) i] = (float) (std::round(std::sin(2 * pi * x) * q) / q);
                }
            }
            break;
        }
        default: { // evolving random spectrum, fixed seed
            alloc(64);
            std::mt19937 rng(20261224u);
            std::uniform_real_distribution<double> u(0.0, 1.0);
            std::vector<double> p0((size_t) H), mult((size_t) H);
            for (int k = 1; k < H; ++k) { p0[(size_t) k] = u(rng) * 2 * pi; mult[(size_t) k] = 1 + (int) (u(rng) * 3); ph[(size_t) k] = u(rng) * 2 * pi; }
            for (int f = 0; f < F; ++f) {
                const double t = f / (double) F;
                for (int k = 1; k < 96; ++k) amp[(size_t) k] = (1.0 / std::pow((double) k, 0.9)) * std::pow(0.5 + 0.5 * std::sin(p0[(size_t) k] + 2 * pi * t * mult[(size_t) k]), 2.0);
                detail::additive(amp, ph, &fr[(size_t) f * N]);
            }
            break;
        }
    }
    return buildWavetable(fr, F, tableNames()[(size_t) index]);
}

// ---- WAV import ----------------------------------------------------------
struct WavData {
    std::vector<float> samples; // first channel only
    int sampleRate = 0;
    int clmFrameSize = 0;       // from a 'clm ' chunk, 0 when absent
};

inline bool parseWav(const uint8_t* b, size_t n, WavData& out, std::string& err) {
    auto u16 = [&](size_t o) { return (uint32_t) b[o] | ((uint32_t) b[o + 1] << 8); };
    auto u32 = [&](size_t o) { return u16(o) | (u16(o + 2) << 16); };
    if (n < 12 || std::memcmp(b, "RIFF", 4) != 0 || std::memcmp(b + 8, "WAVE", 4) != 0) { err = "Not a WAV file"; return false; }
    int fmt = 0, channels = 0, bits = 0;
    size_t dataOff = 0, dataLen = 0;
    for (size_t pos = 12; pos + 8 <= n;) {
        const uint32_t len = u32(pos + 4);
        const size_t body = pos + 8;
        if (body + len > n && std::memcmp(b + pos, "data", 4) != 0) break;
        if (std::memcmp(b + pos, "fmt ", 4) == 0 && len >= 16) {
            fmt = (int) u16(body); channels = (int) u16(body + 2); out.sampleRate = (int) u32(body + 4); bits = (int) u16(body + 14);
            if (fmt == 0xFFFE && len >= 26) fmt = (int) u16(body + 24); // WAVE_FORMAT_EXTENSIBLE sub-format
        } else if (std::memcmp(b + pos, "data", 4) == 0) {
            dataOff = body; dataLen = std::min((size_t) len, n - body);
        } else if (std::memcmp(b + pos, "clm ", 4) == 0 && len >= 7) {
            // "<!>2048 ..." : the digits after <!> are the frame size
            std::string s((const char*) b + body, std::min((size_t) len, (size_t) 16));
            const auto at = s.find("<!>");
            if (at != std::string::npos) out.clmFrameSize = std::atoi(s.c_str() + at + 3);
        }
        pos = body + len + (len & 1);
    }
    if (dataOff == 0 || channels < 1) { err = "WAV has no audio data"; return false; }
    const bool isFloat = fmt == 3, isPcm = fmt == 1;
    if (!((isPcm && (bits == 16 || bits == 24 || bits == 32)) || (isFloat && bits == 32))) { err = "Unsupported WAV encoding (use 16, 24, 32-bit PCM or 32-bit float)"; return false; }
    const size_t bytes = (size_t) bits / 8, frameBytes = bytes * (size_t) channels, count = dataLen / frameBytes;
    out.samples.resize(count);
    for (size_t i = 0; i < count; ++i) {
        const uint8_t* p = b + dataOff + i * frameBytes;
        float v;
        if (isFloat) { std::memcpy(&v, p, 4); }
        else if (bits == 16) v = (float) (int16_t) (p[0] | (p[1] << 8)) / 32768.0f;
        else if (bits == 24) v = (float) (((int32_t) ((uint32_t) p[0] << 8 | (uint32_t) p[1] << 16 | (uint32_t) p[2] << 24)) >> 8) / 8388608.0f;
        else v = (float) ((double) (int32_t) ((uint32_t) p[0] | (uint32_t) p[1] << 8 | (uint32_t) p[2] << 16 | (uint32_t) p[3] << 24) / 2147483648.0);
        out.samples[i] = v;
    }
    if (out.samples.empty()) { err = "WAV is empty"; return false; }
    return true;
}

// Split imported audio into 2048-sample frames. Returns the frame count.
inline int framesFromSamples(const WavData& w, std::vector<float>& frames) {
    const int N = Wavetable::kFrameSize;
    const size_t len = w.samples.size();
    int src = N;
    if (w.clmFrameSize >= 16 && w.clmFrameSize <= 8192 && len >= (size_t) w.clmFrameSize) src = w.clmFrameSize;
    else if (len % (size_t) N != 0) src = (int) std::min(len, (size_t) 1 << 20); // treat the whole file as one cycle
    const int count = std::clamp((int) (len / (size_t) src), 1, Wavetable::kMaxFrames);
    frames.assign((size_t) count * N, 0.0f);
    for (int f = 0; f < count; ++f) {
        const float* s = w.samples.data() + (size_t) f * (size_t) src;
        if (src == N) { std::copy(s, s + N, frames.begin() + (ptrdiff_t) ((size_t) f * N)); continue; }
        for (int i = 0; i < N; ++i) { // periodic linear resample of one cycle
            const double x = i * (double) src / N;
            const int i0 = (int) x;
            const double fr = x - i0;
            frames[(size_t) f * N + (size_t) i] = (float) (s[i0 % src] * (1 - fr) + s[(i0 + 1) % src] * fr);
        }
    }
    return count;
}

inline std::unique_ptr<Wavetable> wavetableFromWav(const uint8_t* bytes, size_t n, std::string name, std::string& err) {
    WavData w;
    if (!parseWav(bytes, n, w, err)) return nullptr;
    std::vector<float> frames;
    const int count = framesFromSamples(w, frames);
    return buildWavetable(frames, count, std::move(name));
}

// 16-bit stereo WAV writer for the offline tools and tests.
inline std::vector<uint8_t> encodeWav16(const std::vector<float>& l, const std::vector<float>& r, int sampleRate) {
    const uint32_t n = (uint32_t) l.size(), dataLen = n * 4;
    std::vector<uint8_t> o(44 + dataLen);
    auto p32 = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; ++i) o[at + (size_t) i] = (uint8_t) (v >> (8 * i)); };
    auto p16 = [&](size_t at, uint32_t v) { o[at] = (uint8_t) v; o[at + 1] = (uint8_t) (v >> 8); };
    std::memcpy(o.data(), "RIFF", 4); p32(4, 36 + dataLen); std::memcpy(o.data() + 8, "WAVEfmt ", 8);
    p32(16, 16); p16(20, 1); p16(22, 2); p32(24, (uint32_t) sampleRate); p32(28, (uint32_t) sampleRate * 4); p16(32, 4); p16(34, 16);
    std::memcpy(o.data() + 36, "data", 4); p32(40, dataLen);
    for (uint32_t i = 0; i < n; ++i) {
        const int a = (int) std::lrint(std::clamp(l[i], -1.0f, 1.0f) * 32767.0f), b = (int) std::lrint(std::clamp(r[i], -1.0f, 1.0f) * 32767.0f);
        p16(44 + (size_t) i * 4, (uint32_t) (a & 0xFFFF)); p16(46 + (size_t) i * 4, (uint32_t) (b & 0xFFFF));
    }
    return o;
}

#ifndef TENET_BUILDING_TABLES // the tool that writes Waves.inc has to compile before it is complete
static_assert(sizeof(detail::kSampledTables) / sizeof(detail::kSampledTables[0]) == 41, "one entry per sampled name in tableNames()");
#endif

} // namespace tenet
