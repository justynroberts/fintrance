// CPU benchmark: worst-case patch, 16 voices with 8-voice unison on both oscillators and every effect on.
#include "../core/Engine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace fintrance;
int main(int argc, char** argv) {
    const int unison = argc > 1 ? std::atoi(argv[1]) : 8, voices = argc > 2 ? std::atoi(argv[2]) : 16;
    auto a = makeFactoryTable(2), b = makeFactoryTable(3);
    Engine e; e.prepare(48000); e.setWavetable(0, a.get()); e.setWavetable(1, b.get());
    for (int o = 0; o < 2; ++o) { e.params[oscParam(o, oOn)] = 1; e.params[oscParam(o, oUni)] = (float) unison; e.params[oscParam(o, oWarpMode)] = o ? 3.0f : 1.0f; e.params[oscParam(o, oWarp)] = 0.3f; }
    e.params[pSubOn] = e.params[pNoiseOn] = 1; e.params[pFltOn] = 1; e.params[pFltType] = 1; e.params[pFltCutoff] = 3000; e.params[pFltDrive] = 0.3f;
    e.params[pDistOn] = e.params[pChOn] = e.params[pDlOn] = e.params[pRvOn] = 1;
    for (int s = 0; s < 6; ++s) { e.params[slotParam(s, sSrc)] = (float) (msEnv2 + s); e.params[slotParam(s, sDst)] = (float) (s % 2 ? mdCutoff : mdAPos + s); e.params[slotParam(s, sAmt)] = 0.3f; }
    for (int i = 0; i < voices; ++i) e.noteOn(36 + i * 3, 0.9f);
    const int block = 256, seconds = 10; std::vector<float> l(block), r(block);
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 48000 * seconds / block; ++i) e.process(l.data(), r.data(), block);
    const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%d voices x %d unison x 2 oscs: %.2f s for %d s of audio = %.1f%% of one core (%d voices active)\n", voices, unison, el, seconds, 100.0 * el / seconds, e.activeVoices());
    return 0;
}
