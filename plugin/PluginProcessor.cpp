#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace tenet;

juce::AudioProcessorValueTreeState::ParameterLayout TenetProcessor::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < kNumParams; ++i) {
        const ParamDef& d = paramDef(i);
        const juce::ParameterID pid(d.id, 1);
        switch (d.kind) {
            case Kind::Bool: layout.add(std::make_unique<juce::AudioParameterBool>(pid, d.name, d.def > 0.5f)); break;
            case Kind::Int: layout.add(std::make_unique<juce::AudioParameterInt>(pid, d.name, (int) d.min, (int) d.max, (int) d.def, juce::AudioParameterIntAttributes().withLabel(d.unit))); break;
            case Kind::Choice: {
                juce::StringArray names; for (const auto& c : *d.choices) names.add(c);
                layout.add(std::make_unique<juce::AudioParameterChoice>(pid, d.name, names, (int) d.def)); break;
            }
            case Kind::Float: {
                juce::NormalisableRange<float> range(d.min, d.max,
                    [i](float, float, float n) { return paramDef(i).fromNorm(n); },
                    [i](float, float, float v) { return paramDef(i).toNorm(v); });
                const juce::String unit(d.unit);
                auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction([unit](float v, int) {
                    if (unit == "%") return juce::String(juce::roundToInt(v * 100.0f)) + " %";
                    if (unit == "Hz") return v >= 1000.0f ? juce::String(v / 1000.0f, 2) + " kHz" : juce::String(v, v < 10.0f ? 2 : 0) + " Hz";
                    if (unit == "s") return v < 1.0f ? juce::String(v * 1000.0f, v < 0.01f ? 1 : 0) + " ms" : juce::String(v, 2) + " s";
                    if (unit == "ms") return juce::String(juce::roundToInt(v)) + " ms";
                    if (unit == "dB") return juce::String(v, 1) + " dB";
                    if (unit == "ct") return juce::String(juce::roundToInt(v)) + " ct";
                    return juce::String(v, 2);
                }).withValueFromStringFunction([unit](const juce::String& s) {
                    const float v = s.retainCharacters("0123456789.-").getFloatValue();
                    if (unit == "%") return v / 100.0f;
                    if (unit == "Hz" && s.containsIgnoreCase("k")) return v * 1000.0f;
                    if (unit == "s" && s.containsIgnoreCase("ms")) return v / 1000.0f;
                    return v;
                });
                layout.add(std::make_unique<juce::AudioParameterFloat>(pid, d.name, range, d.def, attrs)); break;
            }
        }
    }
    return layout;
}

TenetProcessor::TenetProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "FinTrance", createLayout()) { // the name up to v0.2: changing it would stop old projects loading
    rawParams.resize((size_t) kNumParams); ranged.resize((size_t) kNumParams);
    for (int i = 0; i < kNumParams; ++i) { rawParams[(size_t) i] = apvts.getRawParameterValue(paramDef(i).id); ranged[(size_t) i] = apvts.getParameter(paramDef(i).id); }
    for (int o = 0; o < kNumOscs; ++o) installFactorySync(o, (int) rawParams[(size_t) oscParam(o, oTable)]->load());
    setLatencySamples(Engine::latencySamples());
    startTimerHz(30);
}

TenetProcessor::~TenetProcessor() {
    stopTimer();
    pool.removeAllJobs(true, 5000);
}

bool TenetProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void TenetProcessor::prepareToPlay(double sampleRate, int) {
    engine.prepare(sampleRate);
    setLatencySamples(Engine::latencySamples());
}

void TenetProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    blockCounter.fetch_add(1, std::memory_order_relaxed);
    lastBlockMs.store(juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
    for (int i = 0; i < kNumParams; ++i) engine.params[i] = rawParams[(size_t) i]->load(std::memory_order_relaxed);
    for (int o = 0; o < kNumOscs; ++o) engine.setWavetable(o, slots[o].live.load(std::memory_order_acquire));
    bool playing = false; double ppq = 0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
        if (auto bpm = pos->getBpm()) engine.setTempo(*bpm);
        if (auto q = pos->getPpqPosition()) { playing = pos->getIsPlaying(); ppq = *q; }
    }
    engine.setTransport(playing, ppq);

    if (buffer.getNumChannels() < 2) { buffer.clear(); return; }
    float* l = buffer.getWritePointer(0); float* r = buffer.getWritePointer(1);
    int at = 0;
    for (const auto meta : midi) {
        const int t = juce::jlimit(0, n, meta.samplePosition);
        if (t > at) { engine.process(l + at, r + at, t - at); at = t; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isPitchWheel()) engine.pitchBend((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
        else if (m.isChannelPressure()) engine.aftertouch((float) m.getChannelPressureValue() / 127.0f);
        else if (m.isController()) {
            if (m.getControllerNumber() == 1) engine.modWheel((float) m.getControllerValue() / 127.0f);
            else if (m.getControllerNumber() == 64) engine.sustainPedal(m.getControllerValue() >= 64);
        }
        else if (m.isAllNotesOff()) engine.allNotesOff();
        else if (m.isAllSoundOff()) engine.panic();
        else if (m.isProgramChange()) pendingProgram.store(m.getProgramChangeNumber(), std::memory_order_relaxed);
    }
    if (n > at) engine.process(l + at, r + at, n - at);
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);

    float pl = 0, pr = 0;
    int w = scopeWrite.load(std::memory_order_relaxed);
    for (int i = 0; i < n; ++i) {
        pl = std::max(pl, std::abs(l[i])); pr = std::max(pr, std::abs(r[i]));
        scope[w] = 0.5f * (l[i] + r[i]); w = (w + 1) & (kScopeSize - 1);
    }
    scopeWrite.store(w, std::memory_order_relaxed);
    meterL.store(std::max(pl, meterL.load(std::memory_order_relaxed) * 0.92f), std::memory_order_relaxed);
    meterR.store(std::max(pr, meterR.load(std::memory_order_relaxed) * 0.92f), std::memory_order_relaxed);
}

// ---- wavetables ----------------------------------------------------------
void TenetProcessor::install(int osc, std::unique_ptr<Wavetable> wt, bool user, const juce::String& name, int factoryIndex) {
    const juce::ScopedLock sl(stateLock);
    TableSlot& s = slots[osc];
    s.live.store(wt.get(), std::memory_order_release);
    if (s.owned) retired.push_back({std::move(s.owned), blockCounter.load()});
    s.owned = std::move(wt);
    s.user = user; s.name = name; s.factoryIndex = factoryIndex;
    if (!user) { s.userFrames.clear(); s.userFrameCount = 0; }
    if (juce::MessageManager::existsAndIsCurrentThread()) collectGarbage(false);
}

void TenetProcessor::installFactorySync(int osc, int index) {
    const juce::ScopedLock sl(stateLock);
    ++slots[osc].generation;
    install(osc, makeFactoryTable(index), false, juce::String(tableNames()[(size_t) juce::jlimit(0, (int) tableNames().size() - 1, index)]), index);
}

void TenetProcessor::requestFactory(int osc, int index) {
    const juce::ScopedLock sl(stateLock);
    const int gen = ++slots[osc].generation;
    slots[osc].factoryIndex = index; // so the poll below does not ask twice
    pool.addJob([this, osc, index, gen] {
        auto wt = makeFactoryTable(index);
        const juce::ScopedLock inner(readyLock);
        ready.push_back({osc, gen, index, std::move(wt)});
    });
}

void TenetProcessor::collectGarbage(bool force) {
    const juce::ScopedLock sl(stateLock);
    // A retired table is freed once the audio thread has started two blocks since it was swapped out,
    // or when no audio callback has run for a second.
    const uint32_t now = blockCounter.load();
    const bool idle = juce::Time::getMillisecondCounter() - lastBlockMs.load() > 1000u;
    retired.erase(std::remove_if(retired.begin(), retired.end(), [&](const Retired& r) { return force || idle || now - r.block >= 2u; }), retired.end());
}

juce::String TenetProcessor::importWavetable(int osc, const juce::File& file) {
    juce::MemoryBlock mb;
    if (!file.existsAsFile() || file.getSize() > 64 * 1024 * 1024 || !file.loadFileAsData(mb)) return "Could not read " + file.getFileName();
    WavData w; std::string err;
    if (!parseWav((const uint8_t*) mb.getData(), mb.getSize(), w, err)) return juce::String(err);
    std::vector<float> frames;
    const int count = framesFromSamples(w, frames);
    const juce::ScopedLock sl(stateLock);
    ++slots[osc].generation;
    install(osc, buildWavetable(frames, count, file.getFileNameWithoutExtension().toStdString()), true, file.getFileNameWithoutExtension(), -1);
    slots[osc].userFrames = std::move(frames); slots[osc].userFrameCount = count;
    return {};
}

void TenetProcessor::stepTable(int osc, int delta) {
    const juce::ScopedLock sl(stateLock);
    const int count = (int) tableNames().size();
    const int cur = slots[osc].user ? (delta > 0 ? -1 : 0) : (int) rawParams[(size_t) oscParam(osc, oTable)]->load();
    selectTable(osc, ((cur + delta) % count + count) % count);
}

void TenetProcessor::selectTable(int osc, int next) {
    const juce::ScopedLock sl(stateLock);
    if (slots[osc].user) { slots[osc].user = false; slots[osc].factoryIndex = -1; }
    setParam(oscParam(osc, oTable), (float) next);
}

void TenetProcessor::setParam(int paramId, float realValue) {
    auto* p = ranged[(size_t) paramId];
    p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(realValue)); p->endChangeGesture();
}

void TenetProcessor::timerCallback() {
    const int prog = pendingProgram.exchange(-1);
    if (prog >= 0 && prog < getNumPrograms()) setCurrentProgram(prog);
    const juce::ScopedLock sl(stateLock);
    // a table parameter moved (automation, a click in the editor): build the new table off the message thread
    for (int o = 0; o < kNumOscs; ++o) {
        const int want = (int) rawParams[(size_t) oscParam(o, oTable)]->load();
        if (!slots[o].user && slots[o].factoryIndex != want) requestFactory(o, want);
    }
    std::vector<Ready> done;
    { const juce::ScopedLock inner(readyLock); done.swap(ready); }
    for (auto& r : done)
        if (r.generation == slots[r.osc].generation && !slots[r.osc].user)
            install(r.osc, std::move(r.wt), false, juce::String(tableNames()[(size_t) r.factoryIndex]), r.factoryIndex);
    collectGarbage(false);
}

// ---- patches and state ---------------------------------------------------
const juce::String TenetProcessor::getProgramName(int index) {
    const auto& p = factoryPatches();
    return index >= 0 && index < (int) p.size() ? juce::String(p[(size_t) index].name) : juce::String();
}

void TenetProcessor::setCurrentProgram(int index) {
    if (index < 0 || index >= getNumPrograms()) return;
    if (!juce::MessageManager::existsAndIsCurrentThread()) { pendingProgram.store(index); return; }
    const juce::ScopedLock sl(stateLock);
    if (restoring) { currentProgram = index; return; }
    std::vector<float> v((size_t) kNumParams);
    applyPatch(index, v.data());
    // Keep pattern: a running pattern always stays, and a patch without one never wipes the grid.
    const bool hold = keepPattern.load() && (rawParams[(size_t) pArpOn]->load() > 0.5f || !patchHasPattern(index));
    for (int i = 0; i < kNumParams; ++i) if (!hold || !isPatternParam(i)) ranged[(size_t) i]->setValueNotifyingHost(ranged[(size_t) i]->convertTo0to1(v[(size_t) i]));
    for (int o = 0; o < kNumOscs; ++o) installFactorySync(o, (int) v[(size_t) oscParam(o, oTable)]);
    currentProgram = index; currentPatchName = getProgramName(index);
}

juce::ValueTree TenetProcessor::buildState() {
    const juce::ScopedLock sl(stateLock);
    juce::ValueTree state = apvts.copyState();
    state.setProperty("program", currentProgram, nullptr);
    state.setProperty("patchName", currentPatchName, nullptr);
    state.setProperty("theme", uiTheme.load(), nullptr);
    state.setProperty("keepPattern", keepPattern.load(), nullptr);
    state.removeChild(state.getChildWithName("Tables"), nullptr);
    juce::ValueTree tables("Tables");
    for (int o = 0; o < kNumOscs; ++o) {
        const TableSlot& s = slots[o];
        if (!s.user || s.userFrames.empty()) continue;
        juce::ValueTree t("Table");
        t.setProperty("osc", o, nullptr); t.setProperty("name", s.name, nullptr); t.setProperty("frames", s.userFrameCount, nullptr);
        juce::MemoryOutputStream packed;
        { juce::GZIPCompressorOutputStream gz(packed, 6); gz.write(s.userFrames.data(), s.userFrames.size() * sizeof(float)); }
        t.setProperty("data", packed.getMemoryBlock().toBase64Encoding(), nullptr);
        tables.addChild(t, -1, nullptr);
    }
    state.addChild(tables, -1, nullptr);
    return state;
}

void TenetProcessor::applyState(const juce::ValueTree& stateIn) {
    const juce::ScopedLock sl(stateLock);
    juce::ValueTree state = stateIn.createCopy();
    const juce::ValueTree tables = state.getChildWithName("Tables");
    state.removeChild(tables, nullptr);
    restoring = true;
    apvts.replaceState(state);
    // JUCE keeps a switch's raw host value (0.88 counts as on) and skips the restore when the on/off state already matches.
    for (auto* p : ranged)
        if (p->isBoolean()) {
            const float snapped = p->getValue() >= 0.5f ? 1.0f : 0.0f;
            if (!same(p->getValue(), snapped)) p->setValueNotifyingHost(snapped);
        }
    restoring = false;
    currentProgram = juce::jlimit(0, getNumPrograms() - 1, (int) state.getProperty("program", 0));
    currentPatchName = state.getProperty("patchName", getProgramName(currentProgram)).toString();
    uiTheme.store((int) state.getProperty("theme", 0));
    keepPattern.store((bool) state.getProperty("keepPattern", true));
    bool restored[kNumOscs] = {};
    for (const auto& t : tables) {
        const int o = (int) t.getProperty("osc", -1), count = (int) t.getProperty("frames", 0);
        if (o < 0 || o >= kNumOscs || count < 1 || count > Wavetable::kMaxFrames) continue;
        juce::MemoryBlock packed;
        if (!packed.fromBase64Encoding(t.getProperty("data").toString())) continue;
        juce::MemoryInputStream in(packed, false);
        juce::GZIPDecompressorInputStream gz(in);
        std::vector<float> frames((size_t) count * Wavetable::kFrameSize);
        if (gz.read(frames.data(), (int) (frames.size() * sizeof(float))) != (int) (frames.size() * sizeof(float))) continue;
        const juce::String name = t.getProperty("name", "Imported").toString();
        ++slots[o].generation;
        install(o, buildWavetable(frames, count, name.toStdString()), true, name, -1);
        slots[o].userFrames = std::move(frames); slots[o].userFrameCount = count;
        restored[o] = true;
    }
    for (int o = 0; o < kNumOscs; ++o) if (!restored[o]) installFactorySync(o, (int) rawParams[(size_t) oscParam(o, oTable)]->load());
}

void TenetProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto xml = buildState().createXml()) copyXmlToBinary(*xml, destData);
}

void TenetProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        const auto tree = juce::ValueTree::fromXml(*xml);
        if (tree.isValid() && tree.hasType(apvts.state.getType())) applyState(tree);
    }
}

juce::File TenetProcessor::userPatchFolder() {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
#if JUCE_MAC
        .getChildFile("Application Support")
#endif
        .getChildFile("Tenet").getChildFile("Patches");
}

juce::StringArray TenetProcessor::userPatchNames() const {
    juce::StringArray names;
    for (const auto& f : userPatchFolder().findChildFiles(juce::File::findFiles, false, "*.ftpatch")) names.add(f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

juce::String TenetProcessor::saveUserPatch(const juce::String& nameIn) {
    const juce::String name = juce::File::createLegalFileName(nameIn.trim());
    if (name.isEmpty()) return "Give the patch a name";
    const juce::File dir = userPatchFolder();
    if (!dir.isDirectory() && !dir.createDirectory().wasOk()) return "Could not create " + dir.getFullPathName();
    { const juce::ScopedLock sl(stateLock); currentPatchName = name; }
    auto xml = buildState().createXml();
    if (!xml || !xml->writeTo(dir.getChildFile(name + ".ftpatch"))) return "Could not write the patch file";
    return {};
}

bool TenetProcessor::loadUserPatch(const juce::String& name) {
    auto xml = juce::XmlDocument::parse(userPatchFolder().getChildFile(name + ".ftpatch"));
    if (!xml) return false;
    const auto tree = juce::ValueTree::fromXml(*xml);
    if (!tree.isValid() || !tree.hasType(apvts.state.getType())) return false;
    const int theme = uiTheme.load();
    const bool keep = keepPattern.load(), hold = keep && rawParams[(size_t) pArpOn]->load() > 0.5f;
    std::vector<float> pattern;
    for (int i = pArpOn; i < kNumParams; ++i) pattern.push_back(rawParams[(size_t) i]->load());
    applyState(tree);
    uiTheme.store(theme); keepPattern.store(keep); // a patch does not change the look or this choice
    if (hold) for (int i = pArpOn; i < kNumParams; ++i) ranged[(size_t) i]->setValueNotifyingHost(ranged[(size_t) i]->convertTo0to1(pattern[(size_t) (i - pArpOn)]));
    const juce::ScopedLock sl(stateLock);
    currentPatchName = name;
    return true;
}

void TenetProcessor::loadPattern(int index) {
    const auto& all = namedPatterns();
    if (index < 0 || index >= (int) all.size()) return;
    std::vector<float> v((size_t) kNumParams, 0.0f);
    applyNamedPattern(all[(size_t) index], v.data());
    for (int i = pArpOn; i < kNumParams; ++i) if (i != pArpLatch && i != pArpStyle) setParam(i, v[(size_t) i]);
    lastPattern = index;
}

int TenetProcessor::patternIndex() const {
    std::vector<float> v((size_t) kNumParams);
    for (int i = 0; i < kNumParams; ++i) v[(size_t) i] = rawParams[(size_t) i]->load();
    return matchPattern(v.data());
}

juce::String TenetProcessor::patternName() const { const int i = patternIndex(); return i < 0 ? juce::String("Custom") : juce::String(namedPatterns()[(size_t) i].name); }

void TenetProcessor::stepPattern(int delta) {
    const int n = (int) namedPatterns().size(), now = patternIndex();
    loadPattern((((now < 0 ? lastPattern : now) + delta) % n + n) % n);
}

void TenetProcessor::stepPatch(int delta) {
    // factory patches first, then user patches, wrapping
    const juce::StringArray user = userPatchNames();
    const int nf = getNumPrograms(), total = nf + user.size();
    int cur = user.indexOf(patchName());
    cur = cur >= 0 ? nf + cur : currentProgram;
    const int next = ((cur + delta) % total + total) % total;
    if (next < nf) setCurrentProgram(next); else loadUserPatch(user[next - nf]);
}

juce::AudioProcessorEditor* TenetProcessor::createEditor() { return new TenetEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TenetProcessor(); }
