// Engine acceptance tests. Plain C++, no host needed: build and run.
#include "../core/Engine.h"
#include <cstdio>
#include <functional>
#include <memory>
using namespace tenet;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static const double SR = 48000.0;
static std::unique_ptr<Wavetable> gTables[64];
static const Wavetable* table(int i) { if (!gTables[i]) gTables[i] = makeFactoryTable(i); return gTables[i].get(); }

struct Rig {
    Engine e;
    Rig() {
        e.prepare(SR); e.setWavetable(0, table(0)); e.setWavetable(1, table(0));
        e.params[oscParam(0, oPhaseRand)] = 0; e.params[oscParam(1, oPhaseRand)] = 0;
        e.params[pFltOn] = 0; e.params[pMaster] = 0;
    }
    std::vector<float> l, r;
    void render(double seconds, int block = 512) {
        const size_t n = (size_t) (seconds * SR), at = l.size();
        l.resize(at + n); r.resize(at + n);
        for (size_t i = 0; i < n; i += (size_t) block) e.process(l.data() + at + i, r.data() + at + i, (int) std::min((size_t) block, n - i));
    }
    bool finite(float bound) const { for (size_t i = 0; i < l.size(); ++i) if (!(std::abs(l[i]) < bound) || !(std::abs(r[i]) < bound)) return false; return true; }
};

static double blackmanHarris(size_t i, size_t n) {
    const double x = 2 * 3.14159265358979323846 * (double) i / (double) (n - 1);
    return 0.35875 - 0.48829 * std::cos(x) + 0.14128 * std::cos(2 * x) - 0.01168 * std::cos(3 * x);
}
static std::vector<double> spectrum(const float* x, size_t n) {
    std::vector<std::complex<double>> a(n);
    for (size_t i = 0; i < n; ++i) a[i] = x[i] * blackmanHarris(i, n);
    fft(a, false);
    std::vector<double> m(n / 2);
    for (size_t i = 0; i < n / 2; ++i) m[i] = std::abs(a[i]);
    return m;
}
// Windowed amplitude of a partial at an exact frequency.
static double partial(const float* x, size_t n, double hz) {
    std::complex<double> s = 0; double wsum = 0;
    for (size_t i = 0; i < n; ++i) { const double w = blackmanHarris(i, n); s += x[i] * w * std::polar(1.0, -2 * 3.14159265358979323846 * hz * (double) i / SR); wsum += w; }
    return 2.0 * std::abs(s) / wsum;
}
static float noteForHz(double hz) { return (float) (69.0 + 12.0 * std::log2(hz / 440.0)); }

static void testAliasing() {
    std::printf("aliasing: saw frame, C1 to C8, measured below 20 kHz\n");
    double worst = -999;
    for (int note = 24; note <= 108; note += 7) {
        Rig g; g.e.params[oscParam(0, oPos)] = 2.0f / 3.0f;
        g.e.noteOn(note, 1.0f); g.render(2.0);
        const size_t N = 65536;
        auto m = spectrum(g.l.data() + g.l.size() - N, N);
        const double f0 = midiToHz((float) note), binHz = SR / (double) N;
        const double fund = m[(size_t) std::llround(f0 / binHz)];
        double spur = 0;
        for (size_t b = (size_t) (30.0 / binHz); b < (size_t) (20000.0 / binHz); ++b) {
            const double hz = (double) b * binHz, k = std::round(hz / f0);
            if (k >= 1 && std::abs(hz - k * f0) < 8 * binHz) continue;
            spur = std::max(spur, m[b]);
        }
        const double db = 20 * std::log10(spur / fund + 1e-30);
        worst = std::max(worst, db);
        std::printf("  note %3d  %8.1f Hz  spurious %7.1f dB\n", note, f0, db);
    }
    CHECK(worst < -80.0, "worst inharmonic component %.1f dB, want under -80", worst);
}

static void testTuning() {
    std::printf("tuning: A4 on a sine frame\n");
    Rig g; g.e.params[oscParam(0, oPos)] = 0;
    g.e.noteOn(69, 1.0f); g.render(4.0);
    double first = -1, last = -1; int n = 0;
    for (size_t i = 48000; i + 1 < g.l.size(); ++i)
        if (g.l[i] <= 0 && g.l[i + 1] > 0) { const double t = (double) i + g.l[i] / (double) (g.l[i] - g.l[i + 1]); if (first < 0) first = t; last = t; ++n; }
    const double hz = (n - 1) / ((last - first) / SR), cents = 1200 * std::log2(hz / 440.0);
    std::printf("  measured %.5f Hz (%+.4f cents)\n", hz, cents);
    CHECK(std::abs(cents) < 0.1, "A4 is %.4f cents off", cents);
}

static void testMipBoundaries() {
    std::printf("mip switching: audible partials either side of each level boundary\n");
    double worst = -999;
    for (int lvl = 0; lvl < Wavetable::kLevels - 1; ++lvl) {
        const double fsw = SR / Wavetable::harmonics(lvl);
        if (fsw < 20 || fsw > 12000) continue;
        double amp[2][64] = {}; double f[2] = {fsw * 0.9995, fsw * 1.0005};
        int count = 0;
        for (int side = 0; side < 2; ++side) {
            Rig g; g.e.params[oscParam(0, oPos)] = 2.0f / 3.0f;
            g.e.params[oscParam(0, oFine)] = 0;
            const float note = noteForHz(f[side]);
            g.e.params[oscParam(0, oFine)] = (note - std::floor(note)) * 100.0f;
            g.e.noteOn((int) std::floor(note), 1.0f); g.render(1.5);
            const size_t N = 32768; const float* x = g.l.data() + g.l.size() - N;
            count = 0;
            for (int k = 1; k < 64 && k * f[side] < 20000; k += (k < 8 ? 1 : 7)) amp[side][count++] = partial(x, N, k * f[side]);
        }
        double d = 0;
        for (int i = 0; i < count; ++i) d = std::max(d, std::abs(amp[0][i] - amp[1][i]) / amp[0][0]);
        const double db = 20 * std::log10(d + 1e-30);
        worst = std::max(worst, db);
        std::printf("  level %2d > %2d at %8.1f Hz  partial change %7.1f dB\n", lvl, lvl + 1, fsw, db);
    }
    CHECK(worst < -90.0, "partials change by %.1f dB across a mip boundary, want under -90", worst);
}

static void testFilter() {
    std::printf("filter: full-resonance sweeps, every type\n");
    for (int type = 0; type < 7; ++type) {
        Rig g; g.e.params[pFltOn] = 1; g.e.params[pFltType] = (float) type; g.e.params[pFltRes] = 1; g.e.params[pFltDrive] = 0;
        g.e.params[oscParam(0, oPos)] = 2.0f / 3.0f; g.e.params[oscParam(0, oUni)] = 4;
        for (int n : {36, 48, 55, 64}) g.e.noteOn(n, 1.0f);
        std::vector<float> l(64), r(64); bool ok = true; float peak = 0;
        for (int b = 0; b < 6000; ++b) {
            const float t = (float) b / 1500.0f, tri = std::abs(2.0f * (t - std::floor(t + 0.5f)));
            g.e.params[pFltCutoff] = 20.0f * std::pow(1000.0f, b % 97 == 0 ? (float) (b % 2) : tri); // sweeps plus hard jumps
            g.e.process(l.data(), r.data(), 64);
            for (int i = 0; i < 64; ++i) { if (!std::isfinite(l[i]) || !std::isfinite(r[i])) ok = false; peak = std::max(peak, std::abs(l[i])); }
        }
        std::printf("  %-6s peak %.2f\n", filterTypeNames()[(size_t) type].c_str(), peak);
        CHECK(ok && peak < 40.0f, "filter type %d unstable (peak %.1f)", type, peak);
    }
}

static void testEnvelope() {
    std::printf("envelopes: stage times\n");
    const float dt = 16.0f / (float) SR;
    for (float a : {0.02f, 0.25f, 2.0f}) {
        Envelope e; e.gate(true); float t = 0;
        while (e.stage == Envelope::Attack && t < 30) { e.advance(dt, a, 1, 0.5f, 1); t += dt; }
        std::printf("  attack %.3f s measured %.4f s\n", a, t);
        CHECK(std::abs(t - a) / a < 0.05, "attack %.3f measured %.4f", a, t);
    }
    for (float d : {0.05f, 0.5f, 3.0f}) {
        Envelope e; e.stage = Envelope::Decay; e.level = 1; float t = 0;
        while (e.level - 0.5f > 0.005f && t < 30) { e.advance(dt, 0.01f, d, 0.5f, 1); t += dt; }
        std::printf("  decay  %.3f s measured %.4f s\n", d, t);
        CHECK(std::abs(t - d) / d < 0.05, "decay %.3f measured %.4f", d, t);
        Envelope r; r.stage = Envelope::Release; r.level = 0.5f; t = 0;
        while (r.level > 0.005f && t < 30) { r.advance(dt, 0.01f, 1, 0.5f, d); t += dt; }
        CHECK(std::abs(t - d) / d < 0.05, "release %.3f measured %.4f", d, t);
    }
}

static void testVoices() {
    std::printf("voices: 64 notes into 16 voices, then silence\n");
    Rig g; g.e.params[oscParam(0, oUni)] = 3;
    int maxV = 0;
    for (int i = 0; i < 64; ++i) { g.e.noteOn(30 + i, 0.8f); g.render(0.01, 64); maxV = std::max(maxV, g.e.activeVoices()); }
    CHECK(maxV == kMaxVoices, "peak voice count %d", maxV);
    for (int i = 0; i < 64; ++i) g.e.noteOff(30 + i);
    g.l.clear(); g.r.clear(); g.render(4.0);
    float tail = 0; for (size_t i = g.l.size() - 4800; i < g.l.size(); ++i) tail = std::max(tail, std::abs(g.l[i]));
    std::printf("  voices left %d, tail peak %.2e\n", g.e.activeVoices(), tail);
    CHECK(g.e.activeVoices() == 0, "%d voices still active", g.e.activeVoices());
    CHECK(tail < 1e-6f, "tail not silent: %.2e", tail);

    for (int mode = 1; mode <= 2; ++mode) { // mono and legato: note stack returns to the held note
        Rig m; m.e.params[pVoiceMode] = (float) mode; m.e.params[pGlide] = 0.05f;
        m.render(0.01); m.e.noteOn(60, 1); m.render(0.1); m.e.noteOn(67, 1); m.render(0.1);
        CHECK(m.e.activeVoices() == 1, "mode %d uses %d voices", mode, m.e.activeVoices());
        m.e.noteOff(67); m.render(0.3);
        CHECK(m.e.activeVoices() == 1, "mode %d dropped the held note", mode);
        m.e.noteOff(60); m.render(3.0);
        CHECK(m.e.activeVoices() == 0, "mode %d stuck note", mode);
    }
    Rig p; p.e.noteOn(60, 1); p.e.sustainPedal(true); p.e.noteOff(60); p.render(1.0);
    CHECK(p.e.activeVoices() == 1, "sustain pedal did not hold");
    p.e.sustainPedal(false); p.render(3.0);
    CHECK(p.e.activeVoices() == 0, "sustain pedal did not release");
}

static void testMatrix() {
    std::printf("matrix: every source into every destination at +100%% and -100%%\n");
    int bad = 0; float peak = 0;
    for (int src = 1; src < kNumModSources; ++src)
        for (int dst = 1; dst < kNumModDests; ++dst)
            for (float amt : {1.0f, -1.0f}) {
                Rig g;
                for (int o = 0; o < 2; ++o) { g.e.params[oscParam(o, oOn)] = 1; g.e.params[oscParam(o, oTable)] = 0; g.e.params[oscParam(o, oUni)] = 3; g.e.params[oscParam(o, oWarpMode)] = (float) (1 + o * 2); g.e.params[oscParam(o, oWarp)] = 0.5f; }
                g.e.params[pSubOn] = 1; g.e.params[pNoiseOn] = 1; g.e.params[pFltOn] = 1; g.e.params[pFltCutoff] = 2000; g.e.params[pFltRes] = 0.5f;
                g.e.params[pDistOn] = g.e.params[pChOn] = g.e.params[pDlOn] = g.e.params[pRvOn] = 1;
                for (int l = 0; l < kNumLfos; ++l) g.e.params[lfoParam(l, lRate)] = 9.0f + (float) l;
                for (int m = 0; m < kNumMacros; ++m) g.e.params[pMacroBase + m] = 1;
                g.e.modWheel(1); g.e.aftertouch(1); g.e.pitchBend(1);
                g.e.params[slotParam(0, sSrc)] = (float) src; g.e.params[slotParam(0, sDst)] = (float) dst; g.e.params[slotParam(0, sAmt)] = amt;
                g.e.noteOn(48, 1); g.e.noteOn(67, 0.6f); g.render(0.15, 96);
                g.e.noteOff(48); g.render(0.05, 96);
                if (!g.finite(8.0f)) ++bad;
                for (float x : g.l) if (std::isfinite(x)) peak = std::max(peak, std::abs(x));
            }
    std::printf("  %d routings, peak %.2f\n", (kNumModSources - 1) * (kNumModDests - 1) * 2, peak);
    CHECK(bad == 0, "%d routings produced non-finite or runaway output", bad);
}

static std::vector<uint8_t> makeWav(const std::vector<float>& x, int bits, bool isFloat, int clm) {
    std::vector<uint8_t> o; auto p32 = [&](uint32_t v) { for (int i = 0; i < 4; ++i) o.push_back((uint8_t) (v >> (8 * i))); };
    auto p16 = [&](uint32_t v) { o.push_back((uint8_t) v); o.push_back((uint8_t) (v >> 8)); };
    auto tag = [&](const char* t) { o.insert(o.end(), t, t + 4); };
    tag("RIFF"); p32(0); tag("WAVE"); tag("fmt "); p32(16); p16(isFloat ? 3 : 1); p16(1); p32(44100); p32(44100u * (uint32_t) bits / 8); p16((uint32_t) bits / 8); p16((uint32_t) bits);
    if (clm) { const std::string s = "<!>" + std::to_string(clm) + " 10000000 wavetable (test)"; tag("clm "); p32((uint32_t) s.size()); o.insert(o.end(), s.begin(), s.end()); if (s.size() & 1) o.push_back(0); }
    tag("data"); p32((uint32_t) (x.size() * (size_t) bits / 8));
    for (float v : x) {
        if (isFloat) { uint32_t u; std::memcpy(&u, &v, 4); p32(u); }
        else if (bits == 16) p16((uint32_t) (int32_t) std::lrint(v * 32767.0f));
        else if (bits == 24) { const int32_t q = (int32_t) std::lrint(v * 8388607.0f); o.push_back((uint8_t) q); o.push_back((uint8_t) (q >> 8)); o.push_back((uint8_t) (q >> 16)); }
        else p32((uint32_t) (int32_t) std::lrint((double) v * 2147483647.0));
    }
    return o;
}

static void testImport() {
    std::printf("import: WAV wavetables\n");
    const int frames = 5, N = 2048;
    std::vector<float> src((size_t) frames * N);
    for (int f = 0; f < frames; ++f) for (int i = 0; i < N; ++i) { const double x = 2 * 3.14159265358979 * i / N; src[(size_t) f * N + (size_t) i] = (float) (0.6 * std::sin(x) + 0.3 * std::sin((f + 2) * x)); }
    struct Fmt { int bits; bool fl; int clm; } fmts[] = {{16, false, 0}, {16, false, 2048}, {24, false, 2048}, {32, false, 0}, {32, true, 2048}, {32, true, 0}};
    for (auto& fm : fmts) {
        auto bytes = makeWav(src, fm.bits, fm.fl, fm.clm);
        WavData w; std::string err;
        const bool ok = parseWav(bytes.data(), bytes.size(), w, err);
        CHECK(ok, "parse failed: %s", err.c_str());
        std::vector<float> fr; const int count = ok ? framesFromSamples(w, fr) : 0;
        double maxErr = 0; for (size_t i = 0; i < fr.size() && i < src.size(); ++i) maxErr = std::max(maxErr, (double) std::abs(fr[i] - src[i]));
        std::printf("  %2d-bit %s clm %-4d frames %d max error %.2e\n", fm.bits, fm.fl ? "float" : "pcm  ", fm.clm, count, maxErr);
        CHECK(count == frames, "frame count %d", count);
        CHECK(maxErr < (fm.bits == 16 ? 1e-4 : 1e-6), "content error %.2e", maxErr);
        std::string e2; auto wt = wavetableFromWav(bytes.data(), bytes.size(), "t", e2);
        CHECK(wt && wt->numFrames == frames, "table build failed");
    }
    std::vector<float> one(600); for (size_t i = 0; i < one.size(); ++i) one[i] = (float) std::sin(2 * 3.14159265358979 * (double) i / 600.0);
    auto bytes = makeWav(one, 16, false, 0); std::string err; auto wt = wavetableFromWav(bytes.data(), bytes.size(), "single", err);
    CHECK(wt && wt->numFrames == 1, "single-cycle import");
    if (wt) { double e = 0; for (int i = 0; i < N; ++i) e = std::max(e, std::abs((double) wt->frame(0, 0)[i] - std::sin(2 * 3.14159265358979 * i / N))); CHECK(e < 0.01, "single-cycle resample error %.3f", e); }
    uint8_t junk[64] = {1, 2, 3}; CHECK(wavetableFromWav(junk, sizeof junk, "j", err) == nullptr, "junk accepted as WAV");
}

static void testDeterminism() {
    std::printf("determinism: two engines, same input\n");
    auto run = [](int block) { Rig g; for (int o = 0; o < 2; ++o) { g.e.params[oscParam(o, oOn)] = 1; g.e.params[oscParam(o, oUni)] = 5; g.e.params[oscParam(o, oPhaseRand)] = 1; }
        g.e.params[pFltOn] = 1; g.e.params[pFltCutoff] = 1800; g.e.params[pRvOn] = 1; g.e.params[pDlOn] = 1;
        g.e.params[slotParam(0, sSrc)] = msLfo1; g.e.params[slotParam(0, sDst)] = mdCutoff; g.e.params[slotParam(0, sAmt)] = 0.3f;
        g.e.noteOn(50, 1); g.e.noteOn(62, 0.7f); g.render(1.0, block); return g.l; };
    auto a = run(256), b = run(256), c = run(37);
    CHECK(a == b, "same block size gives different audio");
    double ea = 0, ec = 0; for (float x : a) ea += x * x; for (float x : c) ec += x * x;
    const double db = 10 * std::log10(ec / ea);
    std::printf("  level difference between 256 and 37 sample blocks: %.3f dB\n", db);
    CHECK(std::abs(db) < 0.5, "block size changes level by %.2f dB", db);
}

static void testTables() {
    std::printf("factory tables\n");
    for (int i = 0; i < (int) tableNames().size(); ++i) {
        const Wavetable* t = table(i); float pk = 0; double dc = 0; bool ok = true;
        for (int f = 0; f < t->numFrames; ++f) for (int s = 0; s < Wavetable::kFrameSize; ++s) { const float x = t->frame(0, f)[s]; pk = std::max(pk, std::abs(x)); dc += x; ok = ok && std::isfinite(x); }
        std::printf("  %-15s %3d frames  peak %.3f\n", t->name.c_str(), t->numFrames, pk);
        CHECK(ok && std::abs(pk - 1.0f) < 1e-3f && std::abs(dc / (t->numFrames * 2048.0)) < 1e-4, "table %d malformed", i);
    }
}

static void testPattern() {
    std::printf("pattern generator and arp\n");
    auto rig = [](int mode) { auto g = std::make_unique<Rig>(); g->e.setTempo(120); g->e.params[pArpOn] = 1; g->e.params[pArpMode] = (float) mode; g->e.params[pArpRate] = 3; return g; };
    auto notes = [](Rig& g, int from, int count) { std::vector<int> v; for (int i = from; i < from + count; ++i) v.push_back(g.e.arpLog[i & 63].note); return v; };
    { // the default grid over a C major triad, 16ths at 120 bpm: one bar is two seconds
        auto g = rig(amPattern); g->render(0.01); for (int n : {64, 60, 67}) g->e.noteOn(n, 0.8f); g->render(1.99);
        const std::vector<int> want{60, 67, 64, 67, 60, 72, 64, 72, 60, 67, 64, 67, 64, 76, 67, 72};
        CHECK(g->e.arpLogCount.load() == 16, "one bar played %u notes", g->e.arpLogCount.load());
        CHECK(notes(*g, 0, 16) == want, "default grid played the wrong notes");
        bool stepsOk = true; for (int i = 0; i < 16; ++i) stepsOk = stepsOk && g->e.arpLog[i].step == i;
        CHECK(stepsOk, "steps out of order");
        CHECK(g->e.arpLog[0].velocity > g->e.arpLog[1].velocity, "accent is not louder");
        for (int n : {64, 60, 67}) g->e.noteOff(n);
        g->render(3.0);
        CHECK(g->e.activeVoices() == 0, "stuck notes after release: %d", g->e.activeVoices());
    }
    { // rests and ties
        auto g = rig(amPattern); g->e.params[stepParam(1, tNote)] = 0; g->e.params[stepParam(2, tTie)] = 1; g->e.params[stepParam(3, tTie)] = 1;
        g->e.noteOn(60, 0.8f); g->render(0.5); // four steps: note, rest, tie (nothing to tie to, so silent), tie
        CHECK(g->e.arpLogCount.load() == 1, "rest and tie steps played %u notes", g->e.arpLogCount.load());
        auto h = rig(amPattern); h->e.params[stepParam(1, tTie)] = 1; h->e.params[pArpGate] = 0.3f;
        h->e.noteOn(60, 0.8f); h->render(0.2); // well past the first step's gate, inside the tied step
        CHECK(h->e.arpLogCount.load() == 1 && h->e.activeVoices() == 1, "tie did not hold the note");
    }
    { // classic modes over two octaves
        auto up = rig(amUp); up->e.params[pArpOct] = 2; for (int n : {60, 64, 67}) up->e.noteOn(n, 0.8f); up->render(0.99);
        CHECK(notes(*up, 0, 8) == (std::vector<int>{60, 64, 67, 72, 76, 79, 60, 64}), "up mode");
        auto dn = rig(amDown); for (int n : {60, 64, 67}) dn->e.noteOn(n, 0.8f); dn->render(0.49);
        CHECK(notes(*dn, 0, 4) == (std::vector<int>{67, 64, 60, 67}), "down mode");
        auto ud = rig(amUpDown); for (int n : {60, 64, 67}) ud->e.noteOn(n, 0.8f); ud->render(0.74);
        CHECK(notes(*ud, 0, 6) == (std::vector<int>{60, 64, 67, 64, 60, 64}), "up-down mode");
        auto pl = rig(amPlayed); for (int n : {67, 60, 64}) pl->e.noteOn(n, 0.8f); pl->render(0.49);
        CHECK(notes(*pl, 0, 4) == (std::vector<int>{67, 60, 64, 67}), "played-order mode");
        auto ch = rig(amChord); for (int n : {60, 64, 67}) ch->e.noteOn(n, 0.8f); ch->render(0.12);
        CHECK(ch->e.arpLogCount.load() == 3 && ch->e.activeVoices() == 3, "chord mode played %u notes", ch->e.arpLogCount.load());
    }
    { // latch keeps going after the keys come up; rise lifts the figure each bar
        auto g = rig(amPattern); g->e.params[pArpLatch] = 1; g->e.noteOn(60, 0.8f); g->e.noteOn(64, 0.8f); g->render(0.1); g->e.noteOff(60); g->e.noteOff(64); g->render(1.0);
        CHECK(g->e.arpLogCount.load() >= 8, "latch stopped after release");
        g->e.allNotesOff(); g->render(3.0);
        CHECK(g->e.activeVoices() == 0, "latch did not stop on all notes off");
        auto r = rig(amPattern); r->e.params[pArpRise] = 4; for (int n : {60, 64, 67}) r->e.noteOn(n, 0.8f); r->render(2.1);
        CHECK(r->e.arpLog[0].note == 60 && r->e.arpLog[16].note == 64, "rise: bar 2 starts on %d", r->e.arpLog[16].note);
    }
    { // host transport: steps follow song position, and switching the pattern off releases everything
        auto g = rig(amPattern); g->e.noteOn(60, 0.8f);
        std::vector<float> l(256), r(256); double ppq = 2.3;
        for (int b = 0; b < 200; ++b) { g->e.setTransport(true, ppq); g->e.process(l.data(), r.data(), 256); ppq += 256.0 / SR * 2.0; }
        CHECK(g->e.arpLog[0].step == 9, "first synced step is %d, want 9", g->e.arpLog[0].step);
        bool consecutive = true; const uint32_t c = g->e.arpLogCount.load();
        for (uint32_t i = 1; i < c && i < 16; ++i) { const int d = (g->e.arpLog[i].step - g->e.arpLog[i - 1].step + 16) % 16; consecutive = consecutive && d >= 1 && d <= 4; }
        CHECK(c >= 8 && consecutive, "synced steps skipped or repeated");
        g->e.params[pArpOn] = 0; g->render(3.0);
        CHECK(g->e.activeVoices() == 0, "switching the pattern off left notes sounding");
    }
    { // generator: repeatable, varied, well formed
        int distinct = 0, malformed = 0;
        for (int style = 0; style < (int) arpStyleNames().size(); ++style) {
            ArpStep prev[kArpSteps]; generatePattern(style, 1, prev);
            ArpStep again[kArpSteps]; generatePattern(style, 1, again);
            bool same = true; for (int i = 0; i < kArpSteps; ++i) same = same && prev[i].rung == again[i].rung && prev[i].accent == again[i].accent && prev[i].tie == again[i].tie;
            CHECK(same, "style %d is not repeatable", style);
            for (uint32_t seed = 2; seed < 40; ++seed) {
                ArpStep p[kArpSteps]; generatePattern(style, seed, p);
                int count = 0; bool diff = false;
                for (int i = 0; i < kArpSteps; ++i) {
                    if (p[i].rung < 0 || p[i].rung > kArpRungs) ++malformed;
                    if (p[i].tie && (i == 0 || p[i - 1].rung == 0)) ++malformed;
                    count += p[i].rung > 0 && !p[i].tie; diff = diff || p[i].rung != prev[i].rung || p[i].tie != prev[i].tie;
                }
                if (count == 0) ++malformed;
                distinct += diff; std::copy(p, p + kArpSteps, prev);
            }
        }
        std::printf("  %d of 456 consecutive seeds gave a new grid\n", distinct);
        CHECK(malformed == 0, "%d malformed generated steps", malformed);
        CHECK(distinct > 300, "generator repeats itself: %d distinct", distinct);
    }
}

int main() {
    testPattern(); testTables(); testTuning(); testAliasing(); testMipBoundaries(); testFilter(); testEnvelope(); testVoices(); testImport(); testDeterminism(); testMatrix();
    std::printf("\n%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
