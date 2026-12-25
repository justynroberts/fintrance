#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../core/Engine.h"
#include "../core/Presets.h"

// One oscillator's wavetable. The message thread owns it; the audio thread only ever sees `live`.
struct TableSlot {
    std::atomic<const tenet::Wavetable*> live{nullptr};
    std::unique_ptr<tenet::Wavetable> owned;
    bool user = false;
    juce::String name;
    std::vector<float> userFrames; // source frames of an imported table, kept so it can be saved with the state
    int userFrameCount = 0;
    int factoryIndex = -1;
    int generation = 0;
};

class TenetProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    TenetProcessor();
    ~TenetProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tenet"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return (int) tenet::factoryPatches().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- used by the editor (message thread) ----
    juce::AudioProcessorValueTreeState apvts;
    tenet::Engine engine;
    // Tables are only ever freed on the message thread, so a pointer read there stays valid for the whole paint.
    const tenet::Wavetable* displayTable(int osc) const { const juce::ScopedLock sl(stateLock); return slots[osc].owned.get(); }
    juce::String tableName(int osc) const { const juce::ScopedLock sl(stateLock); return slots[osc].name; }
    bool tableIsUser(int osc) const { const juce::ScopedLock sl(stateLock); return slots[osc].user; }
    juce::String importWavetable(int osc, const juce::File& file); // returns an error message, empty on success
    void stepTable(int osc, int delta);
    juce::String patchName() const { const juce::ScopedLock sl(stateLock); return currentPatchName; }
    juce::StringArray userPatchNames() const;
    static juce::File userPatchFolder();
    juce::String saveUserPatch(const juce::String& name);
    bool loadUserPatch(const juce::String& name);
    void stepPatch(int delta);
    // Patterns are picked on their own. With keepPattern on, a running pattern also survives a change of sound.
    void loadPattern(int index);
    void stepPattern(int delta);
    int patternIndex() const;           // -1 once the grid or its settings have been edited
    juce::String patternName() const;
    void selectTable(int osc, int index);
    std::atomic<bool> keepPattern{true}; // saved with the state
    std::atomic<float>* raw(int paramId) const { return rawParams[(size_t) paramId]; }
    juce::RangedAudioParameter* param(int paramId) const { return ranged[(size_t) paramId]; }
    void setParam(int paramId, float realValue);

    // scope and meters, written by the audio thread
    static constexpr int kScopeSize = 4096;
    float scope[kScopeSize] = {};
    std::atomic<int> scopeWrite{0};
    std::atomic<float> meterL{0}, meterR{0};
    std::atomic<int> uiTheme{0}; // 0 night, 1 day; saved with the state

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void timerCallback() override;
    void install(int osc, std::unique_ptr<tenet::Wavetable> wt, bool user, const juce::String& name, int factoryIndex);
    void installFactorySync(int osc, int index);
    void requestFactory(int osc, int index);
    void collectGarbage(bool force);
    juce::ValueTree buildState();
    void applyState(const juce::ValueTree& state);

    TableSlot slots[tenet::kNumOscs];
    std::vector<std::atomic<float>*> rawParams;
    std::vector<juce::RangedAudioParameter*> ranged;
    int currentProgram = 0, lastPattern = 0;
    juce::String currentPatchName{"Init"};
    std::atomic<int> pendingProgram{-1};

    struct Retired { std::unique_ptr<tenet::Wavetable> wt; uint32_t block; };
    std::vector<Retired> retired;
    std::atomic<uint32_t> blockCounter{0}, lastBlockMs{0};

    struct Ready { int osc, generation, factoryIndex; std::unique_ptr<tenet::Wavetable> wt; };
    // Hosts may call setStateInformation off the message thread; this guards the table slots and patch name.
    // The audio thread never takes it.
    juce::CriticalSection stateLock;
    juce::CriticalSection readyLock;
    std::vector<Ready> ready;
    juce::ThreadPool pool{1};
    bool restoring = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TenetProcessor)
};
