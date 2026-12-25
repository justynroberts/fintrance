// Renders every factory patch, checks it is audible and inside the loudness window,
// and with --calibrate writes core/PresetLevels.inc so every patch lands on the same loudness.
#include "../core/Engine.h"
#include "../core/Presets.h"
#include <atomic>
#include <cstdio>
#include <fstream>
#include <thread>
using namespace tenet;

struct Result { float peak, loud; bool finite; int unknown; };

static Result render(int index, float masterDb, std::vector<float>* outL = nullptr, std::vector<float>* outR = nullptr) {
    static const std::vector<std::unique_ptr<Wavetable>> tabs = [] { std::vector<std::unique_ptr<Wavetable>> t; for (int i = 0; i < (int) tableNames().size(); ++i) t.push_back(makeFactoryTable(i)); return t; }();
    Engine e; e.prepare(48000);
    applyPatch(index, e.params);
    e.params[pMaster] = masterDb;
    for (int o = 0; o < 2; ++o) { const int t = (int) e.params[oscParam(o, oTable)]; e.setWavetable(o, tabs[(size_t) t].get()); }
    e.setTempo(138);
    const bool mono = (int) e.params[pVoiceMode] != 0;
    const std::string cat = factoryPatches()[(size_t) index].category;
    const int N = 48000 * 6, block = 128; std::vector<float> l((size_t) N), r((size_t) N);
    // a short phrase: bass patches play low single notes, everything else a triad then a higher triad
    struct Ev { int at, note; bool on; };
    std::vector<Ev> ev;
    const bool lowPattern = cat == "Pattern" && e.params[oscParam(0, oOct)] < 0;
    if (lowPattern) ev = {{0, 33, true}, {96000, 33, false}, {110000, 36, true}, {200000, 36, false}};
    else if (cat == "Bass") for (int i = 0; i < 8; ++i) { ev.push_back({i * 12000, 33 + (i % 3) * 5, true}); ev.push_back({i * 12000 + 9000, 33 + (i % 3) * 5, false}); }
    else if (mono || cat == "FX") { ev = {{0, 60, true}, {48000 * 4, 60, false}}; if (mono) ev = {{0, 60, true}, {40000, 60, false}, {48000, 67, true}, {88000, 67, false}, {96000, 72, true}, {180000, 72, false}}; }
    else ev = {{0, 57, true}, {0, 60, true}, {0, 64, true}, {96000, 57, false}, {96000, 60, false}, {96000, 64, false}, {110000, 62, true}, {110000, 65, true}, {110000, 69, true}, {110000, 74, true}, {200000, 62, false}, {200000, 65, false}, {200000, 69, false}, {200000, 74, false}};
    for (int at = 0; at < N; at += block) {
        for (auto& x : ev) if (x.at >= at && x.at < at + block) { if (x.on) e.noteOn(x.note, 0.8f); else e.noteOff(x.note); }
        e.process(l.data() + at, r.data() + at, block);
    }
    Result res{0, 0, true, 0};
    for (const auto& kv : factoryPatches()[(size_t) index].values) if (findParam(kv.first) < 0) ++res.unknown;
    const int win = 19200; double acc = 0, best = 0;
    for (int i = 0; i < N; ++i) {
        const float a = std::max(std::abs(l[(size_t) i]), std::abs(r[(size_t) i]));
        if (!std::isfinite(a)) res.finite = false;
        res.peak = std::max(res.peak, a);
        acc += 0.5 * ((double) l[(size_t) i] * l[(size_t) i] + (double) r[(size_t) i] * r[(size_t) i]);
        if (i >= win) acc -= 0.5 * ((double) l[(size_t) (i - win)] * l[(size_t) (i - win)] + (double) r[(size_t) (i - win)] * r[(size_t) (i - win)]);
        if (i >= win - 1) best = std::max(best, acc / win);
    }
    res.loud = (float) (10 * std::log10(best + 1e-30));
    if (outL) { *outL = l; *outR = r; }
    return res;
}

int main(int argc, char** argv) {
    const bool calibrate = argc > 1 && std::string(argv[1]) == "--calibrate";
    const std::string tour = argc > 2 && std::string(argv[1]) == "--tour" ? argv[2] : "";
    const float target = -17.0f;
    const auto& all = factoryPatches();
    std::vector<float> levels; int bad = 0; float lo = 99, hi = -99;
    std::vector<float> tl, tr;
    std::vector<float> masters(all.size()); std::vector<Result> results(all.size());
    std::atomic<int> next{0};
    auto work = [&] { for (int i; (i = next++) < (int) all.size();) {
            float master = calibrate ? 0.0f : (i < (int) patchMasterLevels().size() ? patchMasterLevels()[(size_t) i] : paramDef(pMaster).def);
            Result r = render(i, master);
            if (calibrate) {
                // the effects are linear after the bus distortion, so one correction step lands on the target
                master = std::clamp(target - r.loud, -24.0f, 6.0f);
                r = render(i, master);
                if (r.peak > 0.89f) { master -= 20 * std::log10(r.peak / 0.89f); r = render(i, master); }
                master = std::round(master * 10) / 10;
            }
    masters[(size_t) i] = master; results[(size_t) i] = r;
    } };
    std::vector<std::thread> pool; for (unsigned t = 0; t < std::clamp(std::thread::hardware_concurrency(), 2u, 8u) - 1; ++t) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    for (int i = 0; i < (int) all.size(); ++i) {
        const float master = masters[(size_t) i]; const Result r = results[(size_t) i];
        levels.push_back(master);
        const bool ok = r.finite && r.unknown == 0 && r.loud > -60 && r.peak < 1.0f;
        if (!ok) ++bad;
        lo = std::min(lo, r.loud); hi = std::max(hi, r.loud);
        std::printf("%2d %-16s %-6s master %+5.1f dB  loudness %6.1f dB  peak %5.2f %s\n", i, all[(size_t) i].name, all[(size_t) i].category, master, r.loud, r.peak, ok ? "" : (r.unknown ? "UNKNOWN PARAM" : "FAIL"));
        if (!tour.empty()) { std::vector<float> l, rr; render(i, master, &l, &rr); tl.insert(tl.end(), l.begin(), l.begin() + 48000 * 5); tr.insert(tr.end(), rr.begin(), rr.begin() + 48000 * 5); }
    }
    std::printf("%d patches, loudness window %.1f dB, %d failed\n", (int) all.size(), hi - lo, bad);
    if (calibrate) {
        std::ofstream f(argc > 2 ? argv[2] : "core/PresetLevels.inc");
        for (size_t i = 0; i < levels.size(); ++i) { char b[32]; std::snprintf(b, sizeof b, "%.1ff,", levels[i]); f << b << (i % 8 == 7 ? "\n" : " "); }
        f << "\n";
    }
    if (!tour.empty()) { auto w = encodeWav16(tl, tr, 48000); std::ofstream f(tour, std::ios::binary); f.write((const char*) w.data(), (std::streamsize) w.size()); }
    return bad || (!calibrate && hi - lo > 6.0f) ? 1 : 0;
}
