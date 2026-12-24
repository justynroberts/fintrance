// The FinTrance synth engine: voices, modulation matrix, oversampled bus, effects.
// No JUCE, no allocation after prepare(), safe to call from an audio thread.
#pragma once
#include "Arp.h"
#include "Dsp.h"
#include "Fx.h"
#include "Params.h"
#include "Wavetable.h"
#include <array>
#include <atomic>

namespace fintrance {

constexpr int kChunk = 16;            // control block, in host samples
constexpr int kChunkOS = kChunk * 2;  // the same block at the oversampled rate
constexpr int kFmDelay = kChunkOS;    // fixed modulator delay for oscillator FM, in oversampled samples

struct OscState {
    double phase[kMaxUnison] = {};
    float gL[kMaxUnison] = {}, gR[kMaxUnison] = {};
    float ratio[kMaxUnison] = {};
    double inc = 0;
    float pos = 0, warp = 0;
    float hist[64] = {};
    uint32_t histW = 0;
};

struct Voice {
    bool active = false, gate = false, sustained = false, fresh = true;
    int note = 60;
    float velocity = 1, pitch = 60, pitchTarget = 60, random = 0;
    uint64_t age = 0;
    Envelope env[kNumEnvs];
    double lfoPhase[kNumLfos] = {};
    uint32_t seed = 1;
    OscState osc[kNumOscs];
    double subPhase = 0;
    Rng noise;
    float noiseLp = 0;
    Svf svf[2][2];
    float g = 0, k = 2, drive = 0, ampL = 0, ampR = 0, subLevel = 0, noiseLevel = 0;
    float src[kNumModSources] = {};
};

class Engine {
public:
    float params[kNumParams];
    // Written once per block for the editor.
    std::atomic<float> dispPos[kNumOscs], dispEnv[kNumEnvs], dispLfo[kNumLfos], dispCutoff{1.0f};
    std::atomic<int> dispVoices{0};
    std::atomic<double> dispLfoPhase[kNumLfos];
    std::atomic<int> dispArpStep{-1};
    // The last notes the pattern generator played, for tests and the editor.
    struct ArpEvent { int step, note; float velocity; };
    ArpEvent arpLog[64] = {};
    std::atomic<uint32_t> arpLogCount{0};

    Engine() {
        for (int i = 0; i < kNumParams; ++i) params[i] = paramDef(i).def;
        for (auto& a : dispPos) a = 0.0f;
        for (auto& a : dispEnv) a = 0.0f;
        for (auto& a : dispLfo) a = 0.0f;
        for (auto& a : dispLfoPhase) a = 0.0;
    }

    void prepare(double sampleRate) {
        sr = (float) sampleRate; srOS = sr * 2.0f;
        chorus.prepare(sr); delay.prepare(sr); reverb.prepare(sr); decim.reset();
        for (auto& v : voices) v = Voice();
        for (size_t i = 0; i < voices.size(); ++i) { voices[i].noise.s = 0x1234567u + (uint32_t) i * 7919u; voices[i].seed = 0xABCDu + (uint32_t) i * 104729u; }
        stackSize = 0; smoothInit = false; masterGain = 0; lastMode = -1;
        heldCount = keysDown = arpNoteCount = 0; arpPos = 0; arpLastStep = kNoStep; arpGateOff = 1e300; arpWasOn = false; arpSeq = 0;
        for (auto& p : gLfoPhase) p = 0;
    }
    static int latencySamples() { return Decimator::kLatencyOut; }

    void setWavetable(int osc, const Wavetable* wt) { tables[osc] = wt; }
    const Wavetable* wavetable(int osc) const { return tables[osc]; }
    void setTempo(double bpm) { tempo = bpm > 20 ? (float) bpm : 120.0f; }
    // Call once per host block: when the transport runs the pattern locks to the song position.
    void setTransport(bool playing, double ppq) { if (playing != hostPlaying) arpLastStep = kNoStep; hostPlaying = playing; if (playing) arpPos = ppq; }
    void pitchBend(float v) { bend = std::clamp(v, -1.0f, 1.0f); }
    void modWheel(float v) { wheel = std::clamp(v, 0.0f, 1.0f); }
    void aftertouch(float v) { pressure = std::clamp(v, 0.0f, 1.0f); }
    void sustainPedal(bool down) {
        pedal = down;
        if (!down) for (auto& v : voices) if (v.sustained) { v.sustained = false; release(v); }
    }
    void allNotesOff() { heldCount = keysDown = arpNoteCount = 0; stackSize = 0; for (auto& v : voices) { v.sustained = false; release(v); } }
    void panic() { heldCount = keysDown = arpNoteCount = 0; stackSize = 0; for (auto& v : voices) { v.active = v.gate = v.sustained = false; for (auto& e : v.env) e.reset(); } }
    int activeVoices() const { int n = 0; for (auto& v : voices) n += v.active; return n; }

    void noteOn(int note, float vel) {
        if (params[pArpOn] > 0.5f) {
            if (keysDown == 0 && (params[pArpLatch] > 0.5f || heldCount == 0)) { heldCount = 0; arpSeq = 0; if (!hostPlaying) { arpPos = 0; arpLastStep = kNoStep; } }
            ++keysDown;
            for (int i = 0; i < heldCount; ++i) if (held[i].note == note) { held[i].velocity = vel; return; }
            if (heldCount < kHeld) held[heldCount++] = {note, vel};
            return;
        }
        playOn(note, vel);
    }
    void noteOff(int note) {
        if (params[pArpOn] > 0.5f) {
            keysDown = std::max(0, keysDown - 1);
            if (params[pArpLatch] > 0.5f) return;
            for (int i = 0; i < heldCount; ++i) if (held[i].note == note) { for (int j = i; j < heldCount - 1; ++j) held[j] = held[j + 1]; --heldCount; break; }
            return;
        }
        playOff(note);
    }

private:
    void playOn(int note, float vel) {
        const int mode = (int) params[pVoiceMode];
        if (mode == 0) {
            Voice* v = nullptr;
            for (auto& c : voices) if (c.active && c.note == note) { v = &c; break; }
            if (!v) for (auto& c : voices) if (!c.active) { v = &c; break; }
            if (!v) { // steal: oldest released voice, else oldest
                for (auto& c : voices) if (!c.gate && (!v || c.age < v->age)) v = &c;
                if (!v) for (auto& c : voices) if (!v || c.age < v->age) v = &c;
            }
            start(*v, note, vel, false);
            return;
        }
        for (int i = 0; i < stackSize; ++i) if (stack[i] == note) { for (int j = i; j < stackSize - 1; ++j) stack[j] = stack[j + 1]; --stackSize; break; }
        if (stackSize == kStack) { for (int j = 0; j < kStack - 1; ++j) stack[j] = stack[j + 1]; --stackSize; }
        stack[stackSize++] = note;
        Voice& v = voices[0];
        const bool overlapping = v.active && v.gate;
        if (mode == 2 && overlapping) { v.note = note; v.pitchTarget = (float) note; v.velocity = vel; return; }
        start(v, note, vel, v.active && (mode == 1 || overlapping));
    }

    void playOff(int note) {
        const int mode = (int) params[pVoiceMode];
        if (mode == 0) {
            for (auto& v : voices) if (v.active && v.gate && v.note == note) { if (pedal) v.sustained = true; else release(v); }
            return;
        }
        for (int i = 0; i < stackSize; ++i) if (stack[i] == note) { for (int j = i; j < stackSize - 1; ++j) stack[j] = stack[j + 1]; --stackSize; break; }
        Voice& v = voices[0];
        if (!v.active || !v.gate) return;
        if (stackSize == 0) { if (pedal) v.sustained = true; else release(v); return; }
        const int back = stack[stackSize - 1];
        if (back != v.note) {
            v.note = back; v.pitchTarget = (float) back;
            if (mode == 1) for (auto& e : v.env) e.gate(true);
        }
    }

public:
    // Renders n samples. MIDI is applied by the caller between calls.
    void process(float* outL, float* outR, int n) {
        const int mode = (int) params[pVoiceMode];
        if (mode != lastMode) { if (lastMode >= 0) allNotesOff(); lastMode = mode; }
        int done = 0;
        while (done < n) {
            const int m = std::min(kChunk, n - done);
            chunk(outL + done, outR + done, m);
            done += m;
        }
        dispVoices.store(activeVoices(), std::memory_order_relaxed);
    }

private:
    static constexpr int kStack = 16;
    float sr = 48000, srOS = 96000, tempo = 120, bend = 0, wheel = 0, pressure = 0;
    bool pedal = false;
    const Wavetable* tables[kNumOscs] = {nullptr, nullptr};
    std::array<Voice, kMaxVoices> voices;
    int stack[kStack] = {}, stackSize = 0, lastMode = -1;
    uint64_t ageCounter = 0;
    Rng rng;
    double gLfoPhase[kNumLfos] = {};
    Decimator decim;
    Chorus chorus; StereoDelay delay; Reverb reverb;
    float masterGain = 0;
    bool smoothInit = false;
    float baseNorm[kNumModDests] = {};  // smoothed, normalised base value per destination
    float macroSm[kNumMacros] = {};
    // per-chunk scratch
    struct Slot { int src, dst; float amt; };
    Slot slots[kNumSlots]; int numSlots = 0;
    float busL[kChunkOS], busR[kChunkOS], tmpL[kChunkOS], tmpR[kChunkOS], fmBuf[kNumOscs][kChunkOS];
    // pattern generator state
    static constexpr int kHeld = 16;
    static constexpr long long kNoStep = -(1LL << 62);
    struct Held { int note; float velocity; };
    Held held[kHeld] = {};
    int heldCount = 0, keysDown = 0, arpNotes[kHeld] = {}, arpNoteCount = 0, arpSeq = 0;
    double arpPos = 0, arpGateOff = 1e300;
    long long arpLastStep = kNoStep;
    bool hostPlaying = false, arpWasOn = false;

    void arpRelease() { for (int i = 0; i < arpNoteCount; ++i) playOff(arpNotes[i]); arpNoteCount = 0; }

    // Runs once per control block, before the voices render.
    void arpAdvance(int m) {
        const bool on = params[pArpOn] > 0.5f;
        if (on != arpWasOn) {
            if (on) { stackSize = 0; for (auto& v : voices) { v.sustained = false; release(v); } }
            else { arpRelease(); heldCount = keysDown = 0; }
            arpWasOn = on; arpLastStep = kNoStep; dispArpStep.store(-1, std::memory_order_relaxed);
        }
        if (!on) return;
        const double advance = (double) m * (double) tempo / 60.0 / (double) sr;
        if (heldCount == 0) {
            if (arpNoteCount > 0) arpRelease();
            arpLastStep = kNoStep; arpGateOff = 1e300; dispArpStep.store(-1, std::memory_order_relaxed);
            arpPos += advance;
            return;
        }
        const double S = (double) arpRateBeats((int) params[pArpRate]);
        const double swing = (double) params[pArpSwing] * 0.5 * S; // late 16ths, up to 3/8 of a step
        long long k = (long long) std::floor(arpPos / S);
        if ((k & 1) && arpPos < (double) k * S + swing) --k;
        const int len = std::clamp((int) params[pArpLen], 1, kArpSteps);
        if (k != arpLastStep) {
            const int step = (int) (((k % len) + len) % len);
            const int rung = (int) params[stepParam(step, tNote)];
            const bool accent = params[stepParam(step, tAccent)] > 0.5f, tie = params[stepParam(step, tTie)] > 0.5f;
            const float gate = params[pArpGate];
            if (!(tie && arpNoteCount > 0)) {
                int old[kHeld]; const int oldCount = arpNoteCount;
                std::copy(arpNotes, arpNotes + oldCount, old);
                const bool legato = gate >= 0.995f; // full gate overlaps notes, which glides in the legato voice mode
                if (!legato) arpRelease();
                arpNoteCount = 0;
                if (rung > 0 && !tie) arpTrigger(step, rung, accent);
                if (legato) for (int i = 0; i < oldCount; ++i) { bool keep = false; for (int j = 0; j < arpNoteCount; ++j) keep = keep || arpNotes[j] == old[i]; if (!keep) playOff(old[i]); }
            }
            const double start = (double) k * S + ((k & 1) ? swing : 0.0);
            const int next = (step + 1) % len;
            const bool nextTies = params[stepParam(next, tTie)] > 0.5f;
            arpGateOff = (gate >= 0.995f || nextTies) ? 1e300 : start + (double) gate * S;
            arpLastStep = k;
            dispArpStep.store(step, std::memory_order_relaxed);
        }
        if (arpPos >= arpGateOff) { arpRelease(); arpGateOff = 1e300; }
        arpPos += advance;
    }

    void arpTrigger(int step, int rung, bool accent) {
        const int n = heldCount, mode = (int) params[pArpMode], oct = std::clamp((int) params[pArpOct], 1, 4), total = n * oct;
        Held sorted[kHeld]; std::copy(held, held + n, sorted);
        std::sort(sorted, sorted + n, [](const Held& a, const Held& b) { return a.note < b.note; });
        float base = 0; for (int i = 0; i < n; ++i) base += held[i].velocity; base /= (float) n;
        const float vel = accent ? std::min(1.0f, base * 1.25f) : base * 0.78f;
        // rise: the whole figure climbs one chord tone per bar, then starts again
        const int riseBars = (int) params[pArpRise];
        const int lift = riseBars > 0 ? (int) (((long long) std::floor(arpPos / 4.0) % riseBars + riseBars) % riseBars) : 0;
        auto ladder = [&](const Held* src, int r) { return src[r % n].note + 12 * (r / n); };
        auto play = [&](int note) {
            note = std::clamp(note, 0, 127);
            if (arpNoteCount < kHeld) arpNotes[arpNoteCount++] = note;
            playOn(note, vel);
            const uint32_t c = arpLogCount.load(std::memory_order_relaxed);
            arpLog[c & 63u] = {step, note, vel};
            arpLogCount.store(c + 1, std::memory_order_relaxed);
        };
        switch (mode) {
            case amChord: for (int i = 0; i < n; ++i) play(sorted[i].note); break;
            case amPattern: play(ladder(sorted, rung - 1 + lift)); break;
            case amDown: play(ladder(sorted, total - 1 - (arpSeq % total) + lift)); break;
            case amUpDown: { const int period = std::max(1, 2 * total - 2), p = arpSeq % period; play(ladder(sorted, (p < total ? p : period - p) + lift)); break; }
            case amPlayed: play(ladder(held, (arpSeq % total) + lift)); break;
            case amRandom: play(ladder(sorted, (int) (rng.next() % (uint32_t) total) + lift)); break;
            default: play(ladder(sorted, (arpSeq % total) + lift)); break;
        }
        ++arpSeq;
    }


    void release(Voice& v) { if (v.active && v.gate) { v.gate = false; for (auto& e : v.env) e.gate(false); } }

    void start(Voice& v, int note, float vel, bool glideFromCurrent) {
        const bool wasActive = v.active;
        v.note = note; v.velocity = vel; v.pitchTarget = (float) note;
        if (!(glideFromCurrent && params[pGlide] > 0.0005f)) v.pitch = (float) note;
        v.random = rng.bi();
        v.age = ++ageCounter;
        v.gate = true; v.sustained = false; v.active = true;
        for (auto& e : v.env) e.gate(true);
        if (!wasActive) {
            v.fresh = true;
            for (int o = 0; o < kNumOscs; ++o) {
                const float pr = params[oscParam(o, oPhaseRand)];
                for (int u = 0; u < kMaxUnison; ++u) v.osc[o].phase[u] = (double) (rng.uni() * pr);
                std::fill(std::begin(v.osc[o].hist), std::end(v.osc[o].hist), 0.0f);
            }
            v.subPhase = 0; v.noiseLp = 0;
            for (auto& ch : v.svf) for (auto& s : ch) s.reset();
            for (auto& e : v.env) { e.level = 0; }
            for (auto& p : v.lfoPhase) p = 0;
            v.seed = rng.next();
        }
    }

    float lfoRateHz(int l, float rateParamValue) const {
        if (params[lfoParam(l, lSync)] > 0.5f) return tempo / 60.0f / divisionBeats((int) params[lfoParam(l, lDiv)]);
        return rateParamValue;
    }

    void chunk(float* outL, float* outR, int m) {
        arpAdvance(m);
        const int nOS = m * 2;
        const float dt = (float) m / sr;
        // ---- smoothed base values ----
        const float sm = smoothInit ? 1.0f - std::exp(-dt / 0.010f) : 1.0f;
        for (int d = 1; d < kNumModDests; ++d) {
            const int p = destParam(d);
            if (p < 0) continue;
            const float t = paramDef(p).toNorm(params[p]);
            baseNorm[d] += (t - baseNorm[d]) * sm;
        }
        for (int i = 0; i < kNumMacros; ++i) macroSm[i] += (params[pMacroBase + i] - macroSm[i]) * sm;
        smoothInit = true;
        // ---- active matrix slots ----
        numSlots = 0;
        for (int s = 0; s < kNumSlots; ++s) {
            const int src = (int) params[slotParam(s, sSrc)], dst = (int) params[slotParam(s, sDst)];
            const float amt = params[slotParam(s, sAmt)];
            if (src > msNone && src < kNumModSources && dst > mdNone && dst < kNumModDests && !same(amt, 0.0f)) slots[numSlots++] = {src, dst, amt};
        }
        // ---- global sources and destinations ----
        float gsrc[kNumModSources] = {};
        for (int l = 0; l < kNumLfos; ++l) {
            gsrc[msLfo1 + l] = lfoShape((int) params[lfoParam(l, lShape)], gLfoPhase[l], 77u + (uint32_t) l);
            gLfoPhase[l] += (double) (lfoRateHz(l, params[lfoParam(l, lRate)]) * dt);
            dispLfo[l].store(gsrc[msLfo1 + l], std::memory_order_relaxed);
            dispLfoPhase[l].store(gLfoPhase[l], std::memory_order_relaxed);
        }
        gsrc[msModWheel] = wheel; gsrc[msAftertouch] = pressure; gsrc[msPitchBend] = bend;
        for (int i = 0; i < kNumMacros; ++i) gsrc[msMacro1 + i] = macroSm[i];
        float gacc[kNumModDests] = {};
        for (int s = 0; s < numSlots; ++s)
            if (slots[s].dst >= mdFirstGlobal && isGlobalSource(slots[s].src)) gacc[slots[s].dst] += slots[s].amt * gsrc[slots[s].src];
        auto gval = [&](int d) { return paramDef(destParam(d)).fromNorm(std::clamp(baseNorm[d] + gacc[d], 0.0f, 1.0f)); };

        // ---- voices ----
        std::fill(busL, busL + nOS, 0.0f); std::fill(busR, busR + nOS, 0.0f);
        const Voice* newest = nullptr;
        for (auto& v : voices) {
            if (!v.active) continue;
            renderVoice(v, gsrc, nOS, dt);
            if (v.active && (!newest || v.age > newest->age)) newest = &v;
        }
        if (newest) {
            for (int o = 0; o < kNumOscs; ++o) dispPos[o].store(newest->osc[o].pos, std::memory_order_relaxed);
            for (int e = 0; e < kNumEnvs; ++e) dispEnv[e].store(newest->env[e].level, std::memory_order_relaxed);
        } else {
            for (int o = 0; o < kNumOscs; ++o) dispPos[o].store(baseNorm[o == 0 ? mdAPos : mdBPos], std::memory_order_relaxed);
            for (int e = 0; e < kNumEnvs; ++e) dispEnv[e].store(0.0f, std::memory_order_relaxed);
        }

        // ---- distortion on the oversampled bus, then down to the host rate ----
        if (params[pDistOn] > 0.5f) {
            const float drv = gval(mdDistDrive), pre = 1.0f + drv * drv * 24.0f, post = 1.0f / std::sqrt(pre), mix = params[pDistMix];
            for (int i = 0; i < nOS; ++i) {
                busL[i] += mix * (softClip(busL[i] * pre) * post - busL[i]);
                busR[i] += mix * (softClip(busR[i] * pre) * post - busR[i]);
            }
        }
        decim.process(busL, busR, outL, outR, m);
        if (params[pChOn] > 0.5f) chorus.process(outL, outR, m, params[pChRate], params[pChDepth], gval(mdChMix));
        if (params[pDlOn] > 0.5f) {
            const float t = params[pDlSync] > 0.5f ? 60.0f / tempo * divisionBeats((int) params[pDlDiv]) : params[pDlTime] * 0.001f;
            delay.process(outL, outR, m, t, gval(mdDlFeedback), params[pDlPing] > 0.5f, params[pDlTone], gval(mdDlMix));
        }
        if (params[pRvOn] > 0.5f) reverb.process(outL, outR, m, params[pRvSize], params[pRvDamp], gval(mdRvMix));
        const float mg = dbToGain(params[pMaster]), step = (mg - masterGain) / (float) m;
        for (int i = 0; i < m; ++i) { masterGain += step; outL[i] *= masterGain; outR[i] *= masterGain; }
    }

    void renderVoice(Voice& v, const float* gsrc, int nOS, float dt) {
        // ---- sources ----
        float a[kNumEnvs];
        for (int e = 0; e < kNumEnvs; ++e)
            a[e] = v.env[e].advance(dt, params[envParam(e, eA)], params[envParam(e, eD)], params[envParam(e, eS)], params[envParam(e, eR)]);
        float* src = v.src;
        std::copy(gsrc, gsrc + kNumModSources, src);
        src[msEnv1] = a[0]; src[msEnv2] = a[1]; src[msEnv3] = a[2];
        for (int l = 0; l < kNumLfos; ++l)
            if (params[lfoParam(l, lRetrig)] > 0.5f) src[msLfo1 + l] = lfoShape((int) params[lfoParam(l, lShape)], v.lfoPhase[l], v.seed + (uint32_t) l);
        src[msVelocity] = v.velocity;
        src[msKeyTrack] = std::clamp(((float) v.note - 60.0f) / 60.0f, -1.0f, 1.0f);
        src[msRandom] = v.random;
        // ---- matrix ----
        float acc[kNumModDests] = {};
        for (int s = 0; s < numSlots; ++s) acc[slots[s].dst] += slots[s].amt * src[slots[s].src];
        auto val = [&](int d) { return paramDef(destParam(d)).fromNorm(std::clamp(baseNorm[d] + acc[d], 0.0f, 1.0f)); };
        auto norm = [&](int d) { return std::clamp(baseNorm[d] + acc[d], 0.0f, 1.0f); };
        for (int l = 0; l < kNumLfos; ++l) v.lfoPhase[l] += (double) (lfoRateHz(l, val(mdLfo1Rate + l)) * dt);

        // ---- pitch ----
        const float glide = params[pGlide];
        if (glide > 0.0005f) v.pitch += (v.pitchTarget - v.pitch) * (1.0f - std::exp(-dt * 4.0f / glide)); else v.pitch = v.pitchTarget;
        const float basePitch = v.pitch + bend * params[pBendRange];

        std::fill(tmpL, tmpL + nOS, 0.0f); std::fill(tmpR, tmpR + nOS, 0.0f);
        const bool fresh = v.fresh;
        // FM modulators are read with a fixed delay so the result does not depend on the host block size.
        for (int o = 0; o < kNumOscs; ++o) {
            const OscState& other = v.osc[1 - o];
            for (int i = 0; i < nOS; ++i) fmBuf[o][i] = other.hist[(other.histW + (uint32_t) i - (uint32_t) kFmDelay) & 63u];
        }
        for (int o = 0; o < kNumOscs; ++o) {
            OscState& os = v.osc[o];
            const Wavetable* wt = tables[o];
            const int dB = o == 0 ? mdAPitch : mdBPitch;
            const bool on = params[oscParam(o, oOn)] > 0.5f && wt != nullptr;
            const float pitch = basePitch + params[oscParam(o, oOct)] * 12.0f + params[oscParam(o, oSemi)] + params[oscParam(o, oFine)] * 0.01f + acc[dB] * kPitchModRange;
            const double incT = (double) std::min(midiToHz(pitch), sr * 0.45f) / (double) srOS;
            const float posT = norm(dB + 1), warpT = norm(dB + 2), level = norm(dB + 3), pan = val(dB + 4), det = norm(dB + 5), blend = norm(dB + 6);
            const int U = std::clamp((int) params[oscParam(o, oUni)], 1, kMaxUnison);
            // unison spread, gains and pans
            float tgL[kMaxUnison], tgR[kMaxUnison], sumSq = 0, gU[kMaxUnison];
            const float spreadCents = std::pow(det, 1.5f) * 50.0f, width = params[oscParam(o, oWidth)];
            const float gC = blend <= 0.5f ? 1.0f : 2.0f * (1.0f - blend), gS = std::min(1.0f, 2.0f * blend);
            for (int u = 0; u < U; ++u) {
                const float d = U > 1 ? 2.0f * (float) u / (float) (U - 1) - 1.0f : 0.0f;
                const bool centre = U == 1 || std::abs(d) < (U % 2 ? 0.01f : 1.0f / (float) (U - 1) + 0.01f);
                os.ratio[u] = std::exp2(d * spreadCents / 1200.0f);
                gU[u] = centre ? gC : gS; sumSq += gU[u] * gU[u];
            }
            const float normG = level * level * (sumSq > 1e-9f ? 1.0f / std::sqrt(sumSq) : 0.0f) * (on ? 1.0f : 0.0f);
            for (int u = 0; u < U; ++u) {
                const float d = U > 1 ? 2.0f * (float) u / (float) (U - 1) - 1.0f : 0.0f;
                const float p = std::clamp(pan + d * width * ((u & 1) ? -1.0f : 1.0f), -1.0f, 1.0f), ang = (p + 1.0f) * 0.25f * kPi;
                tgL[u] = gU[u] * normG * std::cos(ang) * 1.41421356f; tgR[u] = gU[u] * normG * std::sin(ang) * 1.41421356f;
            }
            if (fresh) { os.inc = incT; os.pos = posT; os.warp = warpT; for (int u = 0; u < U; ++u) { os.gL[u] = tgL[u]; os.gR[u] = tgR[u]; } }
            const int warpMode = (int) params[oscParam(o, oWarpMode)];
            float oL[kChunkOS], oR[kChunkOS];
            std::fill(oL, oL + nOS, 0.0f); std::fill(oR, oR + nOS, 0.0f);
            float prevSum = 0, mono[kChunkOS], gM[kMaxUnison];
            for (int u = 0; u < U; ++u) { prevSum += os.gL[u] + os.gR[u]; gM[u] = sumSq > 1e-9f ? gU[u] / std::sqrt(sumSq) : 0.0f; }
            std::fill(mono, mono + nOS, 0.0f);
            // an oscillator that is silent in the mix still runs when the other one uses it as an FM modulator
            const bool feedsFm = (int) params[oscParam(1 - o, oWarpMode)] == 3 && params[oscParam(1 - o, oOn)] > 0.5f;
            if (on && (normG > 0.0f || prevSum > 0.0f || feedsFm)) {
                const int F = wt->numFrames;
                const float posScale = (float) (F - 1), inv = 1.0f / (float) nOS;
                const float posStep = (posT - os.pos) * inv, warpStep = (warpT - os.warp) * inv;
                const double incStep = (incT - os.inc) * (double) inv;
                // sync and bend raise the effective bandwidth, so pick a duller mip for them
                const float wMax = std::max(os.warp, warpT);
                const double bw = warpMode == 2 ? 1.0 + 7.0 * wMax : warpMode == 1 ? std::exp2(3.0 * wMax) : 1.0;
                for (int u = 0; u < U; ++u) {
                    const double r = os.ratio[u];
                    const int lvl = Wavetable::levelFor(0.5 / (std::max(os.inc, incT) * r * bw));
                    const float* base = wt->frame(lvl, 0);
                    double ph = os.phase[u], inc = os.inc * r;
                    const double dInc = incStep * r;
                    float gl = os.gL[u], gr = os.gR[u];
                    const float dgl = (tgL[u] - gl) * inv, dgr = (tgR[u] - gr) * inv;
                    const float* fm = fmBuf[o];
                    const float gm = gM[u];
                    for (int i = 0; i < nOS; ++i) {
                        float p = (float) ph;
                        if (warpMode != 0) {
                            const float w = os.warp + warpStep * (float) i;
                            if (warpMode == 1) { const float kb = std::exp2(3.0f * w); p = p / (p + kb * (1.0f - p)); }
                            else if (warpMode == 2) { p *= 1.0f + 7.0f * w; p -= (float) (int) p; }
                            else { p += w * w * 2.0f * fm[i]; p -= std::floor(p); }
                        }
                        const float x = p * (float) Wavetable::kFrameSize;
                        const int i0 = (int) x; const float fr = x - (float) i0;
                        const float fp = (os.pos + posStep * (float) i) * posScale;
                        const int f0 = F > 1 ? std::min((int) fp, F - 2) : 0;
                        const float w = F > 1 ? fp - (float) f0 : 0.0f;
                        const float* A = base + (size_t) f0 * Wavetable::kStride + i0;
                        const float* B = F > 1 ? A + Wavetable::kStride : A;
                        const float ym = A[-1] + w * (B[-1] - A[-1]), y0 = A[0] + w * (B[0] - A[0]), y1 = A[1] + w * (B[1] - A[1]), y2 = A[2] + w * (B[2] - A[2]);
                        // 4-point, 3rd-order interpolator optimised for 2x-oversampled data (Niemitalo).
                        // Every mip level in use holds at most a quarter-band of harmonics, which is what it expects.
                        const float z = fr - 0.5f, e1 = y1 + y0, o1 = y1 - y0, e2 = y2 + ym, o2 = y2 - ym;
                        const float c0 = e1 * 0.45868970870461956f + e2 * 0.04131401926395584f;
                        const float c1 = o1 * 0.48068024766578432f + o2 * 0.17577925564495955f;
                        const float c2 = e1 * -0.246185007019907091f + e2 * 0.24614027139700284f;
                        const float c3 = o1 * -0.36030925263849456f + o2 * 0.10174985775982505f;
                        const float s = ((c3 * z + c2) * z + c1) * z + c0;
                        oL[i] += s * gl; oR[i] += s * gr; mono[i] += s * gm;
                        gl += dgl; gr += dgr;
                        ph += inc; inc += dInc;
                        if (ph >= 1.0) ph -= 1.0;
                    }
                    os.phase[u] = ph; os.gL[u] = tgL[u]; os.gR[u] = tgR[u];
                }
            } else {
                // keep phases moving so an oscillator switched on mid-note is not phase-locked to note start
                for (int u = 0; u < U; ++u) { double ph = os.phase[u] + incT * os.ratio[u] * nOS; os.phase[u] = ph - std::floor(ph); os.gL[u] = tgL[u]; os.gR[u] = tgR[u]; }
            }
            os.inc = incT; os.pos = posT; os.warp = warpT;
            for (int i = 0; i < nOS; ++i) {
                os.hist[(os.histW + (uint32_t) i) & 63u] = mono[i];
                tmpL[i] += oL[i]; tmpR[i] += oR[i];
            }
            os.histW += (uint32_t) nOS;
        }

        // ---- sub and noise ----
        const float subT = params[pSubOn] > 0.5f ? norm(mdSubLevel) : 0.0f, noiseT = params[pNoiseOn] > 0.5f ? norm(mdNoiseLevel) : 0.0f;
        if (fresh) { v.subLevel = subT * subT; v.noiseLevel = noiseT * noiseT; }
        const float invN = 1.0f / (float) nOS;
        if (subT > 0.0f || v.subLevel > 0.0f) {
            const double inc = (double) midiToHz(basePitch + params[pSubOct] * 12.0f) / (double) srOS;
            const int shape = (int) params[pSubShape];
            float lv = v.subLevel; const float dl = (subT * subT - lv) * invN;
            double ph = v.subPhase;
            for (int i = 0; i < nOS; ++i) {
                const float p = (float) ph;
                float s;
                if (shape == 0) s = std::sin(2.0f * kPi * p);
                else if (shape == 1) s = p < 0.25f ? 4.0f * p : p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f;
                else {
                    s = p < 0.5f ? 1.0f : -1.0f;
                    auto blep = [&](float t) { const float d = (float) inc; if (t < d) { t /= d; return t + t - t * t - 1.0f; } if (t > 1.0f - d) { t = (t - 1.0f) / d; return t * t + t + t + 1.0f; } return 0.0f; };
                    s += blep(p); float q = p + 0.5f; if (q >= 1.0f) q -= 1.0f; s -= blep(q);
                    s *= 0.7f;
                }
                tmpL[i] += s * lv; tmpR[i] += s * lv; lv += dl;
                ph += inc; if (ph >= 1.0) ph -= 1.0;
            }
            v.subPhase = ph; v.subLevel = subT * subT;
        }
        if (noiseT > 0.0f || v.noiseLevel > 0.0f) {
            const float col = params[pNoiseColor];
            const float c = 1.0f - std::exp(-2.0f * kPi * (200.0f * std::pow(100.0f, std::min(1.0f, col * 2.0f))) / srOS), hpMix = std::max(0.0f, col * 2.0f - 1.0f);
            float lv = v.noiseLevel; const float dl = (noiseT * noiseT - lv) * invN;
            for (int i = 0; i < nOS; ++i) {
                const float wn = v.noise.bi();
                v.noiseLp += c * (wn - v.noiseLp);
                const float s = v.noiseLp + hpMix * (wn - 2.0f * v.noiseLp);
                tmpL[i] += s * lv; tmpR[i] += s * lv; lv += dl;
            }
            v.noiseLevel = noiseT * noiseT;
        }

        // ---- filter ----
        const float cutN = norm(mdCutoff);
        if (params[pFltOn] > 0.5f) {
            const float fc = std::clamp(paramDef(pFltCutoff).fromNorm(cutN) * std::exp2(params[pFltKey] * (v.pitch - 60.0f) / 12.0f), 16.0f, std::min(22000.0f, srOS * 0.45f));
            const int type = (int) params[pFltType];
            const bool two = type == 1 || type == 3 || type == 5;
            const float res = norm(mdRes);
            float q = 0.707f * std::pow(42.0f, res);
            if (two) q = std::pow(q, 0.62f);
            const float gT = std::tan(kPi * fc / srOS), kT = 1.0f / q, drvT = norm(mdDrive);
            if (fresh) { v.g = gT; v.k = kT; v.drive = drvT; }
            float g = v.g, k = v.k, drv = v.drive;
            const float dg = (gT - g) * invN, dk = (kT - k) * invN, dd = (drvT - drv) * invN;
            const bool driven = drvT > 0.0f || v.drive > 0.0f;
            for (int i = 0; i < nOS; ++i) {
                float xl = tmpL[i] + 1e-18f, xr = tmpR[i] + 1e-18f;
                if (driven) { const float pre = 1.0f + drv * 8.0f, post = 1.0f / (1.0f + drv * 1.6f); xl = softClip(xl * pre) * post; xr = softClip(xr * pre) * post; }
                float lp, bp, hp;
                for (int c = 0; c < 2; ++c) {
                    float x = c == 0 ? xl : xr;
                    for (int st = 0; st < (two ? 2 : 1); ++st) {
                        v.svf[c][st].tick(x, g, k, lp, bp, hp);
                        switch (type) { case 0: case 1: x = lp; break; case 2: case 3: x = bp; break; case 4: case 5: x = hp; break; default: x = lp + hp; break; }
                    }
                    (c == 0 ? tmpL[i] : tmpR[i]) = x;
                }
                g += dg; k += dk; drv += dd;
            }
            v.g = gT; v.k = kT; v.drive = drvT;
        }
        if (&v == &voices[0] || v.age == ageCounter) dispCutoff.store(cutN, std::memory_order_relaxed);

        // ---- amp ----
        const float lvl = norm(mdAmpLevel), pan = val(mdAmpPan), ang = (pan + 1.0f) * 0.25f * kPi;
        const float gain = a[0] * (0.25f + 0.75f * v.velocity) * lvl * lvl;
        const float tL = gain * std::cos(ang) * 1.41421356f, tR = gain * std::sin(ang) * 1.41421356f;
        if (fresh) { v.ampL = 0; v.ampR = 0; }
        float gl = v.ampL, gr = v.ampR;
        const float dgl = (tL - gl) * invN, dgr = (tR - gr) * invN;
        for (int i = 0; i < nOS; ++i) { busL[i] += tmpL[i] * gl; busR[i] += tmpR[i] * gr; gl += dgl; gr += dgr; }
        v.ampL = tL; v.ampR = tR;
        v.fresh = false;
        if (!v.env[0].active()) { v.active = false; v.gate = false; }
    }
};

} // namespace fintrance
