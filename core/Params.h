// Tenet parameter table. Every parameter is defined once here; the JUCE layout,
// the modulation destinations and the factory patches are all derived from it.
#pragma once
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>

namespace tenet {

constexpr int kNumOscs = 2;
constexpr int kNumEnvs = 3;
constexpr int kNumLfos = 4;
constexpr int kNumMacros = 4;
constexpr int kNumSlots = 16;
constexpr int kMaxUnison = 8;
constexpr int kMaxVoices = 16;
constexpr int kArpSteps = 16;
constexpr int kArpRungs = 8;

// ---- parameter ids -------------------------------------------------------
enum OscParam { oOn, oTable, oPos, oOct, oSemi, oFine, oUni, oDetune, oBlend, oWidth, oPhaseRand,
                oWarpMode, oWarp, oLevel, oPan, kOscParamCount };
enum EnvParam { eA, eD, eS, eR, kEnvParamCount };
enum LfoParam { lShape, lRate, lSync, lDiv, lRetrig, kLfoParamCount };
enum SlotParam { sSrc, sDst, sAmt, kSlotParamCount };
enum StepParam { tNote, tAccent, tTie, kStepParamCount };

enum ParamId : int {
    pOscBase = 0,
    pSubOn = pOscBase + kNumOscs * kOscParamCount, pSubShape, pSubOct, pSubLevel,
    pNoiseOn, pNoiseColor, pNoiseLevel,
    pFltOn, pFltType, pFltCutoff, pFltRes, pFltDrive, pFltKey,
    pEnvBase,
    pLfoBase = pEnvBase + kNumEnvs * kEnvParamCount,
    pMacroBase = pLfoBase + kNumLfos * kLfoParamCount,
    pVoiceMode = pMacroBase + kNumMacros, pGlide, pBendRange, pAmpLevel, pAmpPan,
    pDistOn, pDistDrive, pDistMix,
    pChOn, pChRate, pChDepth, pChMix,
    pDlOn, pDlSync, pDlTime, pDlDiv, pDlFeedback, pDlPing, pDlTone, pDlMix,
    pRvOn, pRvSize, pRvDamp, pRvMix,
    pMaster,
    pSlotBase,
    pArpOn = pSlotBase + kNumSlots * kSlotParamCount, pArpLatch, pArpMode, pArpRate, pArpStyle, pArpGate, pArpSwing, pArpOct, pArpLen, pArpRise,
    pStepBase,
    kNumParams = pStepBase + kArpSteps * kStepParamCount
};

inline int oscParam(int osc, int which) { return pOscBase + osc * kOscParamCount + which; }
inline int envParam(int env, int which) { return pEnvBase + env * kEnvParamCount + which; }
inline int lfoParam(int lfo, int which) { return pLfoBase + lfo * kLfoParamCount + which; }
inline int slotParam(int slot, int which) { return pSlotBase + slot * kSlotParamCount + which; }
inline int stepParam(int step, int which) { return pStepBase + step * kStepParamCount + which; }

// ---- modulation sources and destinations --------------------------------
enum ModSource { msNone, msEnv1, msEnv2, msEnv3, msLfo1, msLfo2, msLfo3, msLfo4, msVelocity, msKeyTrack,
                 msRandom, msModWheel, msAftertouch, msPitchBend, msMacro1, msMacro2, msMacro3, msMacro4,
                 kNumModSources };
inline bool isGlobalSource(int s) { return s >= msModWheel || (s >= msLfo1 && s <= msLfo4); }

enum ModDest { mdNone,
               mdAPitch, mdAPos, mdAWarp, mdALevel, mdAPan, mdADetune, mdABlend,
               mdBPitch, mdBPos, mdBWarp, mdBLevel, mdBPan, mdBDetune, mdBBlend,
               mdSubLevel, mdNoiseLevel, mdCutoff, mdRes, mdDrive, mdAmpLevel, mdAmpPan,
               mdLfo1Rate, mdLfo2Rate, mdLfo3Rate, mdLfo4Rate,
               mdFirstGlobal,
               mdDistDrive = mdFirstGlobal, mdChMix, mdDlMix, mdDlFeedback, mdRvMix,
               kNumModDests };
constexpr int kOscDestCount = 7; // per-oscillator destinations, in the order above
constexpr float kPitchModRange = 48.0f; // semitones at 100%

// ---- choice lists --------------------------------------------------------
inline const std::vector<std::string>& warpModeNames() { static const std::vector<std::string> v{"Off", "Bend", "Sync", "FM"}; return v; }
inline const std::vector<std::string>& subShapeNames() { static const std::vector<std::string> v{"Sine", "Triangle", "Square"}; return v; }
inline const std::vector<std::string>& filterTypeNames() { static const std::vector<std::string> v{"LP 12", "LP 24", "BP 12", "BP 24", "HP 12", "HP 24", "Notch"}; return v; }
inline const std::vector<std::string>& lfoShapeNames() { static const std::vector<std::string> v{"Sine", "Triangle", "Saw up", "Saw down", "Square", "S&H", "Smooth"}; return v; }
inline const std::vector<std::string>& voiceModeNames() { static const std::vector<std::string> v{"Poly", "Mono", "Legato"}; return v; }
inline const std::vector<std::string>& divisionNames() {
    static const std::vector<std::string> v{"8 bars", "4 bars", "2 bars", "1 bar", "1/2", "1/2 D", "1/2 T", "1/4", "1/4 D", "1/4 T",
                                            "1/8", "1/8 D", "1/8 T", "1/16", "1/16 D", "1/16 T", "1/32"};
    return v;
}
inline float divisionBeats(int i) {
    static const float b[] = {32, 16, 8, 4, 2, 3, 4.0f / 3, 1, 1.5f, 2.0f / 3, 0.5f, 0.75f, 1.0f / 3, 0.25f, 0.375f, 1.0f / 6, 0.125f};
    return b[std::clamp(i, 0, 16)];
}
inline const std::vector<std::string>& arpModeNames() { static const std::vector<std::string> v{"Up", "Down", "Up-down", "Played", "Random", "Chord", "Pattern"}; return v; }
enum ArpMode { amUp, amDown, amUpDown, amPlayed, amRandom, amChord, amPattern };
inline const std::vector<std::string>& arpRateNames() { static const std::vector<std::string> v{"1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"}; return v; }
inline float arpRateBeats(int i) { static const float b[] = {1.0f, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f}; return b[std::clamp(i, 0, 5)]; }
inline const std::vector<std::string>& arpStyleNames() { static const std::vector<std::string> v{"Rolling", "Anthem", "Pluck", "Offbeat", "Gated", "Random",
                                                                                                                   "Triplet", "Psy bass", "Stabs", "Call", "Climb", "Euclid"}; return v; }
inline bool arpStyleIsChord(int style) { return style == 4 || style == 8; } // these write a rhythm for the whole chord
constexpr int kDrawnTables = 9; // the first tables are computed, the rest are sampled
inline const std::vector<std::string>& tableNames() {
    static const std::vector<std::string> v{"Basic shapes", "PWM", "Harmonic sweep", "Formant", "FM bell", "Sync sweep",
                                            "Organ", "Digital", "Spectral",
                                            // sampled single cycles, core/Waves.inc
                                            "Piano", "Electric piano", "Clavinet", "Drawbars", "Acoustic guitar", "Electric guitar", "Distorted",
                                            "Bass guitar", "Cello", "Violin", "Flute", "Clarinet", "Saxophone", "Voice", "Theremin", "FM synth",
                                            "Overtones", "Chip", "Arcade", "Granular", "Hand drawn", "Birds",
                                            "Oboe", "Double bass", "Plucked string", "String box", "Bit crushed", "Sine harmonics", "Symmetric", "Raw",
                                            "Linear", "Snippets", "C604", "Console", "Wide set", "Blended analogue", "Gapped saw", "Bright saw",
                                            "Soft square", "Soft triangle", "Pulse set"}; // add to the end only: projects refer to tables by number
    return v;
}
// The menu a table sits in.
inline const char* tableGroup(int i) {
    if (i < kDrawnTables) return "Drawn";
    if (i <= 23 || (i >= 31 && i <= 34)) return "Instruments";
    return i >= 44 ? "Analogue" : "Digital";
}
inline const std::vector<std::string>& modSourceNames() {
    static const std::vector<std::string> v{"None", "Env 1", "Env 2", "Env 3", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "Velocity", "Key track",
                                            "Random", "Mod wheel", "Aftertouch", "Pitch bend", "Macro 1", "Macro 2", "Macro 3", "Macro 4"};
    return v;
}
inline const std::vector<std::string>& modDestNames() {
    static const std::vector<std::string> v{"None",
        "A pitch", "A position", "A warp", "A level", "A pan", "A detune", "A blend",
        "B pitch", "B position", "B warp", "B level", "B pan", "B detune", "B blend",
        "Sub level", "Noise level", "Cutoff", "Resonance", "Drive", "Amp level", "Amp pan",
        "LFO 1 rate", "LFO 2 rate", "LFO 3 rate", "LFO 4 rate",
        "Dist drive", "Chorus mix", "Delay mix", "Delay feedback", "Reverb mix"};
    return v;
}

// ---- definitions ---------------------------------------------------------
enum class Kind { Float, Int, Bool, Choice };
enum class Skew { Linear, Log };

struct ParamDef {
    std::string id, name, unit;
    Kind kind = Kind::Float;
    Skew skew = Skew::Linear;
    float min = 0, max = 1, def = 0;
    const std::vector<std::string>* choices = nullptr;

    float toNorm(float v) const {
        v = std::clamp(v, min, max);
        if (skew == Skew::Log) return std::log(v / min) / std::log(max / min);
        return max > min ? (v - min) / (max - min) : 0.0f;
    }
    // Results are snapped to a fine decimal grid so that fromNorm(toNorm(v)) == v exactly.
    // Without that, a value drifts by one float step each time a host or a saved state round-trips it.
    float fromNorm(float n) const {
        n = std::clamp(n, 0.0f, 1.0f);
        if (skew == Skew::Log) {
            const double v = (double) min * std::pow((double) max / (double) min, (double) n);
            const double mag = std::pow(10.0, 5.0 - std::floor(std::log10(v)));
            return std::clamp((float) (std::round(v * mag) / mag), min, max);
        }
        if (kind != Kind::Float) return std::round(min + n * (max - min));
        const double step = ((double) max - (double) min) * 1e-6;
        return std::clamp((float) (std::round(((double) min + (double) n * ((double) max - (double) min)) / step) * step), min, max);
    }
};

namespace detail {
inline ParamDef F(std::string id, std::string name, float mn, float mx, float df, std::string unit = "", Skew sk = Skew::Linear) {
    ParamDef p; p.id = std::move(id); p.name = std::move(name); p.min = mn; p.max = mx; p.def = df; p.unit = std::move(unit); p.skew = sk; return p;
}
inline ParamDef I(std::string id, std::string name, int mn, int mx, int df, std::string unit = "") {
    ParamDef p = F(std::move(id), std::move(name), (float) mn, (float) mx, (float) df, std::move(unit)); p.kind = Kind::Int; return p;
}
inline ParamDef B(std::string id, std::string name, bool df) {
    ParamDef p = F(std::move(id), std::move(name), 0, 1, df ? 1.0f : 0.0f); p.kind = Kind::Bool; return p;
}
inline ParamDef C(std::string id, std::string name, const std::vector<std::string>& ch, int df) {
    ParamDef p = F(std::move(id), std::move(name), 0, (float) (ch.size() - 1), (float) df); p.kind = Kind::Choice; p.choices = &ch; return p;
}
inline std::vector<ParamDef> build() {
    std::vector<ParamDef> d((size_t) kNumParams);
    for (int o = 0; o < kNumOscs; ++o) {
        const std::string k = o == 0 ? "a" : "b", n = o == 0 ? "Osc A " : "Osc B ";
        auto set = [&](int w, ParamDef p) { d[(size_t) oscParam(o, w)] = std::move(p); };
        set(oOn, B(k + "On", n + "on", o == 0));
        set(oTable, C(k + "Table", n + "table", tableNames(), 0));
        set(oPos, F(k + "Pos", n + "position", 0, 1, 0.5f, "%"));
        set(oOct, I(k + "Oct", n + "octave", -3, 3, 0, "oct"));
        set(oSemi, I(k + "Semi", n + "semitone", -12, 12, 0, "st"));
        set(oFine, F(k + "Fine", n + "fine", -100, 100, 0, "ct"));
        set(oUni, I(k + "Uni", n + "unison", 1, kMaxUnison, 1));
        set(oDetune, F(k + "Detune", n + "detune", 0, 1, 0.25f, "%"));
        set(oBlend, F(k + "Blend", n + "blend", 0, 1, 0.5f, "%"));
        set(oWidth, F(k + "Width", n + "width", 0, 1, 0.8f, "%"));
        set(oPhaseRand, F(k + "PhaseRand", n + "phase random", 0, 1, 1.0f, "%"));
        set(oWarpMode, C(k + "WarpMode", n + "warp mode", warpModeNames(), 0));
        set(oWarp, F(k + "Warp", n + "warp", 0, 1, 0, "%"));
        set(oLevel, F(k + "Level", n + "level", 0, 1, 0.7f, "%"));
        set(oPan, F(k + "Pan", n + "pan", -1, 1, 0));
    }
    d[pSubOn] = B("subOn", "Sub on", false);
    d[pSubShape] = C("subShape", "Sub shape", subShapeNames(), 0);
    d[pSubOct] = I("subOct", "Sub octave", -2, 0, -1, "oct");
    d[pSubLevel] = F("subLevel", "Sub level", 0, 1, 0.6f, "%");
    d[pNoiseOn] = B("noiseOn", "Noise on", false);
    d[pNoiseColor] = F("noiseColor", "Noise colour", 0, 1, 0.5f, "%");
    d[pNoiseLevel] = F("noiseLevel", "Noise level", 0, 1, 0.3f, "%");
    d[pFltOn] = B("fltOn", "Filter on", true);
    d[pFltType] = C("fltType", "Filter type", filterTypeNames(), 1);
    d[pFltCutoff] = F("fltCutoff", "Filter cutoff", 20, 20000, 20000, "Hz", Skew::Log);
    d[pFltRes] = F("fltRes", "Filter resonance", 0, 1, 0.1f, "%");
    d[pFltDrive] = F("fltDrive", "Filter drive", 0, 1, 0, "%");
    d[pFltKey] = F("fltKey", "Filter key track", 0, 1, 0, "%");
    for (int e = 0; e < kNumEnvs; ++e) {
        const std::string k = "env" + std::to_string(e + 1), n = "Env " + std::to_string(e + 1) + " ";
        d[(size_t) envParam(e, eA)] = F(k + "A", n + "attack", 0.0005f, 20, e == 0 ? 0.002f : 0.01f, "s", Skew::Log);
        d[(size_t) envParam(e, eD)] = F(k + "D", n + "decay", 0.0005f, 20, 0.3f, "s", Skew::Log);
        d[(size_t) envParam(e, eS)] = F(k + "S", n + "sustain", 0, 1, e == 0 ? 0.8f : 0.0f, "%");
        d[(size_t) envParam(e, eR)] = F(k + "R", n + "release", 0.0005f, 20, 0.2f, "s", Skew::Log);
    }
    for (int l = 0; l < kNumLfos; ++l) {
        const std::string k = "lfo" + std::to_string(l + 1), n = "LFO " + std::to_string(l + 1) + " ";
        d[(size_t) lfoParam(l, lShape)] = C(k + "Shape", n + "shape", lfoShapeNames(), 0);
        d[(size_t) lfoParam(l, lRate)] = F(k + "Rate", n + "rate", 0.01f, 30, 2.0f, "Hz", Skew::Log);
        d[(size_t) lfoParam(l, lSync)] = B(k + "Sync", n + "sync", false);
        d[(size_t) lfoParam(l, lDiv)] = C(k + "Div", n + "division", divisionNames(), 7);
        d[(size_t) lfoParam(l, lRetrig)] = B(k + "Retrig", n + "retrigger", true);
    }
    for (int m = 0; m < kNumMacros; ++m)
        d[(size_t) (pMacroBase + m)] = F("macro" + std::to_string(m + 1), "Macro " + std::to_string(m + 1), 0, 1, 0, "%");
    d[pVoiceMode] = C("voiceMode", "Voice mode", voiceModeNames(), 0);
    d[pGlide] = F("glide", "Glide", 0, 2, 0, "s");
    d[pBendRange] = I("bendRange", "Bend range", 0, 24, 2, "st");
    d[pAmpLevel] = F("ampLevel", "Amp level", 0, 1, 0.7f, "%");
    d[pAmpPan] = F("ampPan", "Amp pan", -1, 1, 0);
    d[pDistOn] = B("distOn", "Distortion on", false);
    d[pDistDrive] = F("distDrive", "Distortion drive", 0, 1, 0.3f, "%");
    d[pDistMix] = F("distMix", "Distortion mix", 0, 1, 1.0f, "%");
    d[pChOn] = B("chOn", "Chorus on", false);
    d[pChRate] = F("chRate", "Chorus rate", 0.05f, 8, 0.6f, "Hz", Skew::Log);
    d[pChDepth] = F("chDepth", "Chorus depth", 0, 1, 0.5f, "%");
    d[pChMix] = F("chMix", "Chorus mix", 0, 1, 0.4f, "%");
    d[pDlOn] = B("dlOn", "Delay on", false);
    d[pDlSync] = B("dlSync", "Delay sync", true);
    d[pDlTime] = F("dlTime", "Delay time", 1, 2000, 375, "ms", Skew::Log);
    d[pDlDiv] = C("dlDiv", "Delay division", divisionNames(), 11);
    d[pDlFeedback] = F("dlFeedback", "Delay feedback", 0, 0.95f, 0.4f, "%");
    d[pDlPing] = B("dlPing", "Delay ping-pong", true);
    d[pDlTone] = F("dlTone", "Delay tone", 0, 1, 0.6f, "%");
    d[pDlMix] = F("dlMix", "Delay mix", 0, 1, 0.25f, "%");
    d[pRvOn] = B("rvOn", "Reverb on", false);
    d[pRvSize] = F("rvSize", "Reverb size", 0, 1, 0.5f, "%");
    d[pRvDamp] = F("rvDamp", "Reverb damping", 0, 1, 0.4f, "%");
    d[pRvMix] = F("rvMix", "Reverb mix", 0, 1, 0.25f, "%");
    d[pMaster] = F("master", "Master", -24, 6, -6, "dB");
    for (int s = 0; s < kNumSlots; ++s) {
        const std::string k = "mm" + std::to_string(s + 1), n = "Matrix " + std::to_string(s + 1) + " ";
        d[(size_t) slotParam(s, sSrc)] = C(k + "Src", n + "source", modSourceNames(), 0);
        d[(size_t) slotParam(s, sDst)] = C(k + "Dst", n + "destination", modDestNames(), 0);
        d[(size_t) slotParam(s, sAmt)] = F(k + "Amt", n + "amount", -1, 1, 0);
    }
    d[pArpOn] = B("arpOn", "Pattern on", false);
    d[pArpLatch] = B("arpLatch", "Pattern latch", false);
    d[pArpMode] = C("arpMode", "Pattern mode", arpModeNames(), amPattern);
    d[pArpRate] = C("arpRate", "Pattern rate", arpRateNames(), 3);
    d[pArpStyle] = C("arpStyle", "Pattern style", arpStyleNames(), 0);
    d[pArpGate] = F("arpGate", "Pattern gate", 0.05f, 1, 0.6f, "%");
    d[pArpSwing] = F("arpSwing", "Pattern swing", 0, 0.75f, 0, "%");
    d[pArpOct] = I("arpOct", "Pattern octaves", 1, 4, 1, "oct");
    d[pArpLen] = I("arpLen", "Pattern length", 1, kArpSteps, kArpSteps, "steps");
    d[pArpRise] = I("arpRise", "Pattern rise", 0, 8, 0, "bars");
    // default grid: a rolling 16th figure over the held chord, accent on each beat
    static const int roll[kArpSteps] = {1, 3, 2, 3, 1, 4, 2, 4, 1, 3, 2, 3, 2, 5, 3, 4};
    for (int t = 0; t < kArpSteps; ++t) {
        const std::string k = "step" + std::to_string(t + 1), n = "Step " + std::to_string(t + 1) + " ";
        d[(size_t) stepParam(t, tNote)] = I(k + "Note", n + "note", 0, kArpRungs, roll[t]);
        d[(size_t) stepParam(t, tAccent)] = B(k + "Accent", n + "accent", t % 4 == 0);
        d[(size_t) stepParam(t, tTie)] = B(k + "Tie", n + "tie", false);
    }
    return d;
}
} // namespace detail

inline const std::vector<ParamDef>& paramDefs() { static const std::vector<ParamDef> d = detail::build(); return d; }
inline const ParamDef& paramDef(int id) { return paramDefs()[(size_t) id]; }
inline int findParam(const std::string& id) {
    const auto& d = paramDefs();
    for (int i = 0; i < kNumParams; ++i) if (d[(size_t) i].id == id) return i;
    return -1;
}

// The parameter that provides the base value for a destination, or -1 (pitch has no single base).
inline int destParam(int dest) {
    if (dest >= mdAPitch && dest <= mdBBlend) {
        const int o = (dest - mdAPitch) / kOscDestCount, w = (dest - mdAPitch) % kOscDestCount;
        static const int map[kOscDestCount] = {-1, oPos, oWarp, oLevel, oPan, oDetune, oBlend};
        return map[w] < 0 ? -1 : oscParam(o, map[w]);
    }
    switch (dest) {
        case mdSubLevel: return pSubLevel;   case mdNoiseLevel: return pNoiseLevel;
        case mdCutoff: return pFltCutoff;    case mdRes: return pFltRes;       case mdDrive: return pFltDrive;
        case mdAmpLevel: return pAmpLevel;   case mdAmpPan: return pAmpPan;
        case mdLfo1Rate: return lfoParam(0, lRate); case mdLfo2Rate: return lfoParam(1, lRate);
        case mdLfo3Rate: return lfoParam(2, lRate); case mdLfo4Rate: return lfoParam(3, lRate);
        case mdDistDrive: return pDistDrive; case mdChMix: return pChMix;      case mdDlMix: return pDlMix;
        case mdDlFeedback: return pDlFeedback; case mdRvMix: return pRvMix;
        default: return -1;
    }
}

} // namespace tenet
