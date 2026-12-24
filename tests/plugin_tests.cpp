// Plugin-level tests: state round trip, program change, wavetable import, editor construction.
#include "../plugin/PluginProcessor.h"
#include <cstdio>
using namespace fintrance;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static std::vector<float> render(FinTranceProcessor& p, int blocks) {
    p.setRateAndBufferSizeDetails(48000, 256); p.prepareToPlay(48000, 256);
    juce::AudioBuffer<float> buf(2, 256); std::vector<float> out;
    for (int b = 0; b < blocks; ++b) {
        juce::MidiBuffer midi;
        if (b == 0) { midi.addEvent(juce::MidiMessage::noteOn(1, 52, 0.8f), 0); midi.addEvent(juce::MidiMessage::noteOn(1, 59, 0.8f), 40); }
        if (b == blocks / 2) midi.addEvent(juce::MidiMessage::noteOff(1, 52), 10);
        buf.clear(); p.processBlock(buf, midi);
        out.insert(out.end(), buf.getReadPointer(0), buf.getReadPointer(0) + 256);
        out.insert(out.end(), buf.getReadPointer(1), buf.getReadPointer(1) + 256);
    }
    return out;
}

int main() {
    juce::ScopedJuceInitialiser_GUI gui;
    std::printf("state: every factory patch saves, reloads and renders identically\n");
    int differing = 0, silent = 0;
    for (int i = 0; i < (int) factoryPatches().size(); ++i) {
        FinTranceProcessor a; a.setCurrentProgram(i);
        juce::MemoryBlock state; a.getStateInformation(state);
        const auto ra = render(a, 120);
        FinTranceProcessor b; b.setStateInformation(state.getData(), (int) state.getSize());
        const auto rb = render(b, 120);
        if (ra != rb) { ++differing; float md = 0; for (size_t k = 0; k < ra.size(); ++k) md = std::max(md, std::abs(ra[k] - rb[k])); std::printf("  patch %d (%s) differs, max difference %.3e\n", i, factoryPatches()[(size_t) i].name, md);
            for (int q = 0; q < kNumParams; ++q) if (!same(a.raw(q)->load(), b.raw(q)->load())) std::printf("    %s %.9g vs %.9g\n", paramDef(q).id.c_str(), a.raw(q)->load(), b.raw(q)->load()); }
        float pk = 0; for (float x : ra) pk = std::max(pk, std::abs(x));
        if (pk < 1e-4f && juce::String(factoryPatches()[(size_t) i].category) != "FX") ++silent;
        CHECK(b.patchName() == a.patchName(), "patch name lost for %d", i);
    }
    CHECK(differing == 0, "%d patches render differently after reload", differing);
    CHECK(silent == 0, "%d patches are silent", silent);

    std::printf("import: user wavetable survives a state round trip\n");
    {
        std::vector<float> frames(2048 * 3), z;
        for (int f = 0; f < 3; ++f) for (int i = 0; i < 2048; ++i) frames[(size_t) (f * 2048 + i)] = (float) std::sin(2 * 3.14159265358979 * (f + 1) * i / 2048.0) * 0.5f;
        std::vector<float> mono = frames;
        // 16-bit mono WAV
        juce::MemoryOutputStream wav; wav.write("RIFF", 4); wav.writeInt(36 + (int) mono.size() * 2); wav.write("WAVEfmt ", 8); wav.writeInt(16); wav.writeShort(1); wav.writeShort(1);
        wav.writeInt(44100); wav.writeInt(88200); wav.writeShort(2); wav.writeShort(16); wav.write("data", 4); wav.writeInt((int) mono.size() * 2);
        for (float v : mono) wav.writeShort((short) std::lrint(v * 32767.0f));
        const juce::File tmp = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("fintrance_test_table.wav");
        tmp.replaceWithData(wav.getData(), wav.getDataSize());
        FinTranceProcessor a;
        const juce::String err = a.importWavetable(0, tmp);
        CHECK(err.isEmpty(), "import failed: %s", err.toRawUTF8());
        CHECK(a.tableIsUser(0) && a.displayTable(0) && a.displayTable(0)->numFrames == 3, "imported table has the wrong shape");
        CHECK(a.tableName(0) == "fintrance_test_table", "table name is %s", a.tableName(0).toRawUTF8());
        juce::MemoryBlock state; a.getStateInformation(state);
        const auto ra = render(a, 80);
        tmp.deleteFile(); // the state must carry the table by itself
        FinTranceProcessor b; b.setStateInformation(state.getData(), (int) state.getSize());
        CHECK(b.tableIsUser(0) && b.displayTable(0) && b.displayTable(0)->numFrames == 3, "table not restored from state");
        CHECK(render(b, 80) == ra, "imported table renders differently after reload");
        CHECK(a.importWavetable(1, juce::File("/definitely/not/here.wav")).isNotEmpty(), "missing file did not report an error");
        a.stepTable(0, 1);
        CHECK(!a.tableIsUser(0), "stepping to a factory table left the user flag set");
    }

    std::printf("programs: MIDI program change and bad state\n");
    {
        FinTranceProcessor p;
        CHECK(p.getNumPrograms() == (int) factoryPatches().size(), "program count");
        p.setCurrentProgram(8);
        CHECK(p.getCurrentProgram() == 8 && p.patchName() == "Uplift Pluck", "program 8 is %s", p.patchName().toRawUTF8());
        const char junk[] = "this is not a state";
        p.setStateInformation(junk, (int) sizeof junk);
        CHECK(p.getCurrentProgram() == 8, "junk state changed the patch");
        CHECK(p.getLatencySamples() == Engine::latencySamples(), "latency not reported");
    }

    std::printf("editor: builds and paints in both themes\n");
    {
        FinTranceProcessor p; p.setCurrentProgram(34); render(p, 60);
        for (int theme = 0; theme < 2; ++theme) {
            p.uiTheme.store(theme);
            std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor());
            CHECK(ed != nullptr && ed->getWidth() == 1180 && ed->getHeight() == 760, "editor size");
            if (ed) {
                const juce::Image img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
                // set FINTRANCE_SHOTS to a folder to keep the screenshots
                const juce::String dir = juce::SystemStats::getEnvironmentVariable("FINTRANCE_SHOTS", juce::File::getSpecialLocation(juce::File::tempDirectory).getFullPathName());
                const juce::File out = juce::File(dir).getChildFile(theme == 0 ? "fintrance-night.png" : "fintrance-day.png");
                juce::PNGImageFormat png; juce::FileOutputStream fos(out);
                if (fos.openedOk()) { fos.setPosition(0); fos.truncate(); png.writeImageToStream(img, fos); }
                CHECK(img.isValid(), "snapshot");
            }
        }
    }
    std::printf("\n%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
