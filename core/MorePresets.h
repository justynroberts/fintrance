// The second bank of factory patches, in shorthand: "id=value" pairs, and "source>destination:amount" for the matrix.
// Each starts from a shared base for its kind; later values win. A name after @ is the pattern it opens with.
#pragma once
#include "Patterns.h"
#include <sstream>

namespace tenet {

struct ShortPatch { const char* name; const char* category; const char* spec; };

namespace detail {
#define SPACE " chOn=1 chMix=.3 dlOn=1 dlDiv=11 dlMix=.2 rvOn=1 rvMix=.27 "
inline const char* baseFor(const std::string& cat) {
    if (cat == "Lead") return "ampLevel=1 aPos=.667 env1A=.004 env1S=.8 env1R=.3 fltCutoff=9000" SPACE "wheel>cut:-.3 m1>cut:-.45 m2>rv:.5 m3>Adet:.4 m4>dl:.5 ";
    if (cat == "Pluck" || cat == "Pattern") return "ampLevel=1 aPos=.667 env1A=.001 env1D=.5 env1S=0 env1R=.4 env2A=.001 env2D=.24 env2S=0 fltCutoff=420 fltRes=.18" SPACE
                                 "env2>cut:.52 vel>cut:.12 m1>cut:.3 m2>rv:.5 m3>Apos:.4 m4>dl:.4 ";
    if (cat == "Bass") return "ampLevel=1 aPos=.667 voiceMode=1 aOct=-1 env1A=.001 env1D=.3 env1S=.5 env1R=.08 env2A=.001 env2D=.18 env2S=0 fltCutoff=240 fltRes=.2 "
                              "env2>cut:.4 vel>cut:.1 m1>cut:.35 m2>drv:.5 m3>Apos:.4 ";
    if (cat == "Pad") return "ampLevel=.9 aPos=.5 aUni=4 aDetune=.3 fltType=0 fltCutoff=5200 env1A=.9 env1D=1.5 env1S=.85 env1R=2.2 lfo1Rate=.12 lfo1Retrig=0" SPACE
                             "rvSize=.8 rvMix=.42 lfo1>Apos:.25 m1>cut:-.4 m2>rv:.4 m3>Apos:.4 m4>dl:.4 ";
    if (cat == "Keys") return "ampLevel=1 env1A=.002 env1D=1.4 env1S=.25 env1R=.4 fltType=0 fltCutoff=6500 env2A=.001 env2D=.5 env2S=0" SPACE "vel>cut:.15 m1>cut:-.4 m2>rv:.5 m3>Apos:.4 m4>dl:.4 ";
    return "ampLevel=1 env1A=.01 env1S=1 env1R=.8" SPACE "rvMix=.4 m1>cut:-.4 m2>rv:.4 m4>dl:.4 "; // FX
}
#undef SPACE

inline int shortSource(const std::string& s) {
    static const char* n[] = {"", "env1", "env2", "env3", "lfo1", "lfo2", "lfo3", "lfo4", "vel", "key", "rnd", "wheel", "touch", "bend", "m1", "m2", "m3", "m4"};
    for (int i = 1; i < kNumModSources; ++i) if (s == n[i]) return i;
    return -1;
}
inline int shortDest(const std::string& s) {
    static const char* n[] = {"", "Apitch", "Apos", "Awarp", "Alev", "Apan", "Adet", "Abl", "Bpitch", "Bpos", "Bwarp", "Blev", "Bpan", "Bdet", "Bbl",
                              "sub", "noise", "cut", "res", "drv", "amp", "pan", "r1", "r2", "r3", "r4", "dist", "ch", "dl", "fb", "rv"};
    for (int i = 1; i < kNumModDests; ++i) if (s == n[i]) return i;
    return -1;
}
} // namespace detail

inline const std::vector<ShortPatch>& shortPatches() {
    static const std::vector<ShortPatch> p = {
        // Wavetables: 9 Piano 10 E-piano 11 Clavinet 12 Drawbars 13 Ac guitar 14 El guitar 15 Distorted 16 Bass guitar 17 Cello 18 Violin
        // 19 Flute 20 Clarinet 21 Sax 22 Voice 23 Theremin 24 FM synth 25 Overtones 26 Chip 27 Arcade 28 Granular 29 Hand drawn 30 Birds
        // ---- leads ----
        {"Northern Line", "Lead", "aUni=7 aDetune=.42 aBlend=.6 bOn=1 bTable=14 bPos=.6 bUni=3 bDetune=.25 bLevel=.4"},
        {"Glass Anthem", "Lead", "aUni=6 aDetune=.35 bOn=1 bTable=4 bPos=.25 bOct=1 bLevel=.4 rvSize=.7"},
        {"Solo Violin", "Lead", "aTable=18 aPos=.6 voiceMode=2 glide=.06 fltCutoff=7000 env1A=.05 lfo1Rate=5.4 lfo1>Apitch:.0035 wheel>Apos:.4"},
        {"Velvet Sax", "Lead", "aTable=21 aPos=.55 voiceMode=2 glide=.04 fltCutoff=5200 env1A=.02 noiseOn=1 noiseLevel=.05 lfo1Rate=5 lfo1>Apitch:.003 vel>Apos:.3 aLevel=1"},
        {"Theremin Ghost", "Lead", "aTable=23 aPos=.5 voiceMode=2 glide=.18 env1A=.06 fltOn=0 lfo1Rate=5.8 lfo1>Apitch:.006 rvMix=.4 rvSize=.8"},
        {"Guitar Hero", "Lead", "aTable=15 aPos=.6 aUni=2 aDetune=.08 voiceMode=2 glide=.05 distOn=1 distDrive=.45 fltCutoff=6000 lfo1Rate=5.6 lfo1>Apitch:.003"},
        {"Arcade Lead", "Lead", "aTable=27 aPos=.4 aUni=2 aDetune=.12 fltOn=0 env1R=.1 chOn=0 rvMix=.15 lfo1Rate=6 wheel>Apos:.5 aLevel=1 aUni=1 bOn=1 bTable=27 bPos=.3 bFine=7 bLevel=.8"},
        {"Chip Champion", "Lead", "aTable=26 aPos=.5 bOn=1 bTable=26 bPos=.2 bOct=1 bLevel=.35 fltOn=0 env1R=.08 chOn=0 rvOn=0 dlMix=.25"},
        {"Wide Fifths", "Lead", "aUni=6 aDetune=.4 bOn=1 bPos=.667 bSemi=7 bUni=5 bDetune=.4 bLevel=.55 fltCutoff=8000"},
        {"Sync Siren", "Lead", "aWarpMode=2 aWarp=.3 aUni=3 aDetune=.2 lfo1Rate=.25 lfo1>Awarp:.3 distOn=1 distDrive=.25 fltCutoff=11000"},
        {"Bent Metal", "Lead", "aTable=24 aPos=.7 aWarpMode=1 aWarp=.25 aUni=4 aDetune=.3 env2A=.001 env2D=.6 env2>Awarp:.4 fltCutoff=8500"},
        {"Vocal Lead", "Lead", "aTable=22 aPos=.45 aUni=4 aDetune=.2 voiceMode=2 glide=.05 fltCutoff=6500 lfo1Rate=.6 lfo1>Apos:.25 aLevel=1 distOn=1 distDrive=.25"},
        {"Festival", "Lead", "aUni=8 aDetune=.6 aBlend=.75 aWidth=1 bOn=1 bPos=.9 bOct=-1 bUni=4 bDetune=.35 bLevel=.5 distOn=1 distDrive=.2 distMix=.4 fltCutoff=13000"},
        {"Lonely Flute", "Lead", "aTable=19 aPos=.7 voiceMode=2 glide=.05 env1A=.04 fltOn=0 noiseOn=1 noiseLevel=.07 noiseColor=.7 lfo1Rate=4.8 lfo1>amp:.12 rvMix=.38"},
        {"Resin", "Lead", "aTable=2 aPos=.5 aUni=5 aDetune=.35 env2A=.3 env2D=1 env2S=.4 env2>Apos:.35 fltCutoff=9500 aLevel=1 distOn=1 distDrive=.25"},
        {"Portamento Saw", "Lead", "voiceMode=2 glide=.22 aUni=3 aDetune=.15 subOn=1 subLevel=.4 fltCutoff=5000 fltRes=.25"},
        // ---- plucks ----
        {"Nylon", "Pluck", "aTable=13 aPos=.5 env1D=.9 env1R=.6 fltCutoff=1400 env2>cut:.05 chMix=.15"},
        {"Muted Electric", "Pluck", "aTable=14 aPos=.45 env1D=.35 fltCutoff=700 env2D=.12 dlMix=.3"},
        {"Clav Funk", "Pluck", "aTable=11 aPos=.6 env1D=.45 env1S=.15 env1R=.08 fltType=2 fltCutoff=900 fltRes=.4 chOn=0 rvMix=.12 aLevel=1"},
        {"Kalimba", "Pluck", "aTable=30 aPos=.15 bOn=1 bPos=0 bOct=2 bLevel=.25 env1D=.7 fltCutoff=1800 rvMix=.35"},
        {"Trance Classic", "Pluck", "aUni=7 aDetune=.4 bOn=1 bPos=.667 bOct=1 bUni=4 bLevel=.45 fltCutoff=300 env2D=.3 env2>cut:.08 env1D=.6"},
        {"Icicle", "Pluck", "aTable=24 aPos=.35 aOct=1 bOn=1 bTable=4 bPos=.3 bOct=1 bLevel=.4 env1D=.8 env1R=.9 fltCutoff=2200 rvSize=.8 rvMix=.42"},
        {"Pizzicato", "Pluck", "aTable=17 aPos=.5 aUni=3 aDetune=.12 env1D=.22 env1R=.2 fltCutoff=1100 rvMix=.3 aLevel=1 env1D=.4 fltCutoff=1700"},
        {"Rubber Band", "Pluck", "aTable=16 aPos=.7 aWarpMode=1 aWarp=.1 env2>Awarp:.35 env1D=.35 fltCutoff=800"},
        {"Coin Drop", "Pluck", "aTable=27 aPos=.25 aOct=1 fltOn=0 env1D=.25 env2D=.05 env2>Apitch:.12 dlMix=.35 dlFeedback=.55 aLevel=1 env1D=.7 distOn=1 distDrive=.3"},
        {"Deep Pluck", "Pluck", "aUni=3 aDetune=.2 bOn=1 bPos=.1 bOct=-1 bLevel=.6 fltCutoff=180 env2D=.18"},
        {"Grain Pluck", "Pluck", "aTable=28 aPos=.4 aUni=4 aDetune=.3 fltCutoff=700 env1D=.6 env2>Apos:.3 rvMix=.38"},
        {"Square Dance", "Pluck", "aPos=1 aUni=2 aDetune=.12 bOn=1 bTable=1 bPos=.5 bOct=1 bLevel=.35 env1D=.28 fltCutoff=600 env1D=.5 fltCutoff=1100 distOn=1 distDrive=.15"},
        // ---- bass ----
        {"Finger Bass", "Bass", "aTable=16 aPos=.55 fltCutoff=600 env1D=.7 env1S=.35 env1R=.12"},
        {"Upright", "Bass", "aTable=17 aPos=.15 bOn=1 bTable=16 bPos=.3 bOct=-1 bLevel=.6 fltCutoff=420 env1D=.6 env1S=.2 env1R=.15"},
        {"Slap Clav", "Bass", "aTable=11 aPos=.8 subOn=1 subLevel=.5 fltCutoff=500 fltRes=.35 env2D=.1 env2>cut:.15"},
        {"Psy Driver", "Bass", "aPos=.7 fltCutoff=150 fltRes=.3 env1D=.14 env1S=0 env1R=.04 env2D=.07 env2>cut:.2 fltDrive=.25 env1D=.2 distOn=1 distDrive=.15"},
        {"Growler", "Bass", "aTable=22 aPos=.7 aUni=2 aDetune=.1 aWidth=.2 subOn=1 subLevel=.6 distOn=1 distDrive=.5 fltCutoff=1500 lfo1Sync=1 lfo1Div=10 lfo1>Apos:.45"},
        {"Neuro", "Bass", "aTable=24 aPos=.6 aWarpMode=3 aWarp=.25 bOn=1 bPos=0 bLevel=0 subOn=1 subLevel=.65 distOn=1 distDrive=.55 fltType=6 fltCutoff=900 fltRes=.4 lfo1Sync=1 lfo1Div=8 lfo1>cut:.35 lfo1>Awarp:.2"},
        {"Warm Sub", "Bass", "aPos=.12 aOct=-1 subOn=1 subOct=-1 subLevel=.5 fltCutoff=900 env1S=.9 env1R=.15 env2>cut:-.4"},
        {"Donk", "Bass", "aTable=4 aPos=.35 env1D=.25 env1S=0 env1R=.1 fltCutoff=900 env2D=.06 env2>Apitch:.1"},
        {"Hollow Bass", "Bass", "aTable=20 aPos=.6 bOn=1 bPos=1 bOct=-1 bLevel=.4 fltCutoff=700 env1S=.7"},
        {"Fuzz Bass", "Bass", "aTable=15 aPos=.7 subOn=1 subLevel=.5 distOn=1 distDrive=.6 fltCutoff=1200 env1S=.8"},
        {"Detuned Reese", "Bass", "voiceMode=2 glide=.05 aUni=4 aDetune=.4 aWidth=.5 bOn=1 bPos=.667 bOct=-1 bUni=2 bDetune=.3 bLevel=.6 bWidth=.2 fltCutoff=700 env1S=1 env2>cut:-.4 lfo1Rate=.2 lfo1>cut:.12"},
        {"Pick Attack", "Bass", "aTable=16 aPos=.95 noiseOn=1 noiseLevel=0 env2D=.03 env2>noise:.4 fltCutoff=800 env1D=.5 env1S=.4"},
        // ---- pads ----
        {"Cathedral", "Pad", "aTable=12 aPos=.6 aUni=3 aDetune=.12 bOn=1 bTable=22 bPos=.3 bUni=4 bDetune=.25 bLevel=.45 rvSize=.95 rvMix=.5"},
        {"String Section", "Pad", "aTable=17 aPos=.6 aUni=7 aDetune=.35 bOn=1 bTable=18 bPos=.6 bOct=1 bUni=5 bDetune=.35 bLevel=.45 env1A=.45 env1R=1.2 fltCutoff=6500 lfo1>Apos:-.15"},
        {"Woodwind Mist", "Pad", "aTable=19 aPos=.6 bOn=1 bTable=20 bPos=.5 bUni=3 bDetune=.15 bLevel=.5 noiseOn=1 noiseLevel=.05 noiseColor=.7"},
        {"Aurora Field", "Pad", "aTable=8 aPos=.5 bOn=1 bTable=25 bPos=.3 bUni=3 bLevel=.25 lfo2Rate=.07 lfo2Retrig=0 lfo2>Bpos:.4 rvSize=.95 rvMix=.5"},
        {"Human Tide", "Pad", "aTable=22 aPos=.35 aUni=6 aDetune=.25 fltCutoff=4200 lfo1Rate=.08 env1A=1.4"},
        {"Slow Bloom", "Pad", "aPos=.667 aUni=6 aDetune=.4 fltCutoff=300 env2A=4 env2D=3 env2S=.5 env2R=2 env2>cut:.5 env1A=1.8 env1R=3"},
        {"Frozen Lake", "Pad", "aTable=4 aPos=.2 aOct=1 bOn=1 bTable=8 bPos=.6 bUni=4 bLevel=.5 fltCutoff=8000 rvSize=.9"},
        {"Granular Fog", "Pad", "aTable=28 aPos=.5 aUni=6 aDetune=.5 lfo1Shape=6 lfo1Rate=.6 lfo1>Apos:.3 fltCutoff=3200 rvMix=.5"},
        {"Tape Choir", "Pad", "aTable=3 aPos=.2 aUni=4 bOn=1 bTable=22 bPos=.6 bUni=4 bDetune=.3 bLevel=.5 lfo2Rate=.9 lfo2>Apitch:.0015 lfo2>Bpitch:-.0015 fltCutoff=3000"},
        {"Harmonium", "Pad", "aTable=12 aPos=.8 aUni=2 aDetune=.1 env1A=.15 env1R=.5 lfo1Rate=4 lfo1>Apos:-.2 lfo1>amp:.05 fltCutoff=3800"},
        {"Solar Wind", "Pad", "aTable=29 aPos=.4 aUni=5 noiseOn=1 noiseLevel=.18 noiseColor=.4 fltType=2 fltCutoff=1200 fltRes=.3 lfo2Rate=.09 lfo2Retrig=0 lfo2>cut:.25 aLevel=1 fltType=0 fltCutoff=2200"},
        {"Pulse Horizon", "Pad", "aTable=1 aPos=.3 aUni=6 aDetune=.4 lfo2Sync=1 lfo2Div=10 lfo2Shape=3 lfo2Retrig=0 lfo2>amp:.35 fltCutoff=5500"},
        {"Distant Engines", "Pad", "aTable=15 aPos=.3 aOct=-1 aUni=4 subOn=1 subLevel=.4 fltCutoff=700 fltRes=.25 lfo1>cut:.2 env1A=2 env1R=3"},
        {"Bird Island", "Pad", "aTable=30 aPos=.4 aUni=4 aDetune=.35 lfo2Shape=5 lfo2Rate=3 lfo2>Apos:.25 rvSize=.9 rvMix=.5"},
        // ---- keys ----
        {"Felt Piano", "Keys", "aTable=9 aPos=.3 aUni=2 aDetune=.05 env1D=1.6 env1S=.1 fltCutoff=2600 chOn=0 dlOn=0 rvMix=.3"},
        {"Bright Piano", "Keys", "aTable=9 aPos=.75 aUni=2 aDetune=.06 env1D=1.8 env1S=.15 env2>Apos:.2 fltCutoff=9000 dlOn=0"},
        {"Suitcase", "Keys", "aTable=10 aPos=.4 env1D=1.6 env1S=.3 vel>Apos:.35 lfo1Rate=4.6 lfo1>pan:.35 chMix=.4 fltCutoff=5000"},
        {"Wurly Bite", "Keys", "aTable=10 aPos=.7 env1D=1.1 env1S=.3 distOn=1 distDrive=.25 distMix=.5 lfo1Rate=5.6 lfo1>amp:.15 fltCutoff=5500"},
        {"Clavichord", "Keys", "aTable=11 aPos=.45 env1D=.9 env1S=.1 env1R=.1 chOn=0 dlOn=0 rvMix=.18"},
        {"Jazz Organ", "Keys", "aTable=12 aPos=.45 bOn=1 bTable=6 bPos=.3 bLevel=.4 env1D=.3 env1S=1 env1R=.06 lfo1Rate=6.4 lfo1>Apitch:.0018 lfo1>amp:.08 fltOn=0 chMix=.5"},
        {"Church Organ", "Keys", "aTable=12 aPos=.85 bOn=1 bTable=12 bPos=.4 bOct=-1 bLevel=.6 env1A=.03 env1S=1 env1R=.5 fltOn=0 rvSize=.95 rvMix=.5"},
        {"Toy Piano", "Keys", "aTable=30 aPos=.25 bOn=1 bTable=4 bPos=.15 bOct=1 bLevel=.35 env1D=.6 env1S=0 fltOn=0 rvMix=.2"},
        {"DX Tines", "Keys", "aTable=24 aPos=.25 bOn=1 bPos=0 bOct=2 bLevel=.12 env1D=1.5 env1S=.15 env2D=.25 env2>Apos:.3 vel>Apos:.2 chMix=.45"},
        {"Accordion", "Keys", "aTable=20 aPos=.8 aUni=3 aDetune=.16 bOn=1 bTable=21 bPos=.5 bOct=1 bLevel=.35 env1A=.03 env1S=1 env1R=.1 fltCutoff=7000 dlOn=0"},
        {"Vibraphone", "Keys", "aPos=0 bOn=1 bPos=0 bOct=2 bLevel=.2 env1D=2.4 env1S=0 env1R=1.2 lfo1Rate=5 lfo1>amp:.2 fltOn=0 rvMix=.35"},
        {"Harpsichord", "Keys", "aTable=11 aPos=.9 bOn=1 bTable=13 bPos=.8 bOct=1 bLevel=.45 env1D=1 env1S=0 env1R=.12 fltType=4 fltCutoff=180 chOn=0 dlOn=0"},
        // ---- fx ----
        {"Swarm", "FX", "aTable=30 aPos=.5 aUni=8 aDetune=1 lfo1Shape=5 lfo1Rate=11 lfo1>Apitch:.12 fltType=2 fltCutoff=2500 aLevel=1 fltType=0 fltCutoff=5000 distOn=1 distDrive=.3"},
        {"Submarine", "FX", "aPos=0 env1A=.001 env1D=1.6 env1S=0 env1R=1.5 fltOn=0 dlMix=.45 dlFeedback=.7 dlDiv=7 rvSize=.95 rvMix=.5"},
        {"Tape Stop", "FX", "aPos=.667 aUni=5 aDetune=.4 env2A=1.6 env2S=1 env2>Apitch:-.75 fltCutoff=6000 env1D=2 env1S=0"},
        {"Radio Search", "FX", "aTable=22 aPos=.5 aWarpMode=3 aWarp=.3 bOn=1 bPos=0 bLevel=0 noiseOn=1 noiseLevel=.25 lfo1Shape=5 lfo1Rate=5 lfo1>Apos:.5 lfo2Shape=6 lfo2Rate=.8 lfo2>Bpitch:.3 fltType=2 fltCutoff=1600 aLevel=1 distOn=1 distDrive=.3"},
        {"Uplifter", "FX", "aPos=.667 aUni=7 aDetune=.6 noiseOn=1 noiseLevel=.35 fltCutoff=300 env2A=5 env2S=1 env2>cut:.6 env2>Apitch:.25 env1A=.4"},
        {"Glitch Bits", "FX", "aTable=7 aPos=.8 lfo1Shape=5 lfo1Sync=1 lfo1Div=16 lfo1>Apitch:.25 lfo2Shape=5 lfo2Sync=1 lfo2Div=13 lfo2>Apos:.6 fltOn=0 dlMix=.3"},
        {"Thunder", "FX", "aOn=0 noiseOn=1 noiseLevel=1 noiseColor=.1 subOn=1 subOct=-2 subLevel=.5 env1A=.02 env1D=3 env1S=0 env1R=2.5 fltCutoff=500 env2A=.01 env2D=1.5 env2>cut:.3 rvSize=1 rvMix=.5"},
        {"Alien Speech", "FX", "aTable=3 aPos=.5 aUni=2 lfo1Shape=6 lfo1Rate=6 lfo1>Apos:.6 lfo2Shape=6 lfo2Rate=3 lfo2>Apitch:.12 fltOn=0"},
        // ---- patterns: sounds made to be driven by the grid ----
        {"Neon Runner", "Pattern", "aUni=5 aDetune=.35 bOn=1 bTable=26 bPos=.4 bOct=1 bLevel=.3 @Night Drive"},
        {"Mirror Mirror", "Pattern", "aTable=24 aPos=.4 aUni=3 aDetune=.2 bOn=1 bPos=.667 bUni=3 bLevel=.4 fltCutoff=600 @Palindrome"},
        {"Carousel", "Pattern", "aTable=12 aPos=.5 bOn=1 bTable=4 bPos=.2 bOct=1 bLevel=.4 fltCutoff=900 @Waltz Engine"},
        {"Three Card Trick", "Pattern", "aUni=4 aDetune=.3 fltCutoff=350 fltRes=.35 @Three Over Four"},
        {"Clockwork", "Pattern", "aTable=30 aPos=.2 bOn=1 bTable=9 bPos=.6 bOct=1 bLevel=.4 fltCutoff=1600 env1D=.35 @Music Box"},
        {"Rain on Tin", "Pattern", "aTable=4 aPos=.3 aOct=1 fltCutoff=2500 env1D=.6 dlMix=.4 dlFeedback=.55 @Raindrops"},
        {"Harbour Lights", "Pattern", "aTable=10 aPos=.5 env1D=.9 env1S=.2 fltCutoff=1800 chMix=.45 @Dotted Steps"},
        {"Marimba Circle", "Pattern", "aPos=.05 bOn=1 bPos=0 bOct=2 bLevel=.25 env1D=.35 fltOn=0 rvMix=.3 @Marimba Walk"},
        {"Seventh Heaven", "Pattern", "aUni=6 aDetune=.38 bOn=1 bTable=8 bPos=.4 bOct=1 bLevel=.35 @Seven Bridges"},
        {"Glass Stairs", "Pattern", "aTable=8 aPos=.3 aUni=3 aDetune=.2 fltCutoff=1200 env1D=.7 rvMix=.4 @Crystals"},
        {"Sunrise Lead", "Pattern", "aUni=7 aDetune=.45 bOn=1 bPos=.667 bOct=1 bUni=5 bLevel=.45 fltCutoff=6500 env2>cut:-.5 env1D=.5 env1S=.85 env1R=.3 @Sunrise"},
        {"Coming Home", "Pattern", "aTable=18 aPos=.6 aUni=5 aDetune=.25 bOn=1 bPos=.667 bUni=5 bLevel=.5 fltCutoff=5500 env2>cut:-.5 env1A=.01 env1S=.9 env1R=.35 @Homecoming"},
        {"Beacon", "Pattern", "aTable=2 aPos=.45 aUni=5 aDetune=.35 fltCutoff=6000 env2>cut:-.5 env1S=.85 env1R=.3 aLevel=1 distOn=1 distDrive=.2 @Lighthouse"},
        {"Duet", "Pattern", "aTable=20 aPos=.6 bOn=1 bTable=19 bPos=.6 bOct=1 bLevel=.5 fltCutoff=4000 env2>cut:-.4 env1S=.6 env1R=.2 @Two Voices"},
        {"Psy Tunnel", "Pattern", "aOct=-1 voiceMode=1 fltCutoff=150 fltRes=.3 env1D=.14 env1R=.04 env2D=.07 env2>cut:-.08 fltDrive=.25 chOn=0 dlOn=0 rvOn=0 env1D=.22 distOn=1 distDrive=.2 @Psy Gallop"},
        {"Goa Turn", "Pattern", "aTable=2 aPos=.35 aOct=-1 voiceMode=1 fltCutoff=170 fltRes=.45 env1D=.16 env1R=.04 env2D=.08 env2>cut:-.06 chOn=0 dlMix=.12 rvOn=0 aLevel=1 env1D=.22 distOn=1 distDrive=.35 @Psy Turn"},
        {"Acid Storm", "Pattern", "aPos=1 aOct=-1 voiceMode=2 glide=.06 fltCutoff=220 fltRes=.8 fltDrive=.4 env1S=.6 env1R=.06 env2D=.16 distOn=1 distDrive=.5 chOn=0 rvMix=.12 @Acid Rain"},
        {"Disco Octaves", "Pattern", "aTable=16 aPos=.7 aOct=-1 voiceMode=1 fltCutoff=500 env1D=.25 env1R=.05 chOn=0 dlOn=0 rvMix=.08 aLevel=1 env1D=.35 @Octave Bounce"},
        {"Broken Lights", "Pattern", "aUni=7 aDetune=.45 bOn=1 bTable=22 bPos=.4 bUni=4 bLevel=.4 fltCutoff=5000 env2>cut:-.5 env1S=1 env1R=.12 @Broken Gate"},
        {"Strobe Room", "Pattern", "aUni=6 aDetune=.4 bOn=1 bTable=15 bPos=.4 bUni=2 bLevel=.35 fltCutoff=1500 env2>cut:-.3 env1S=1 env1R=.06 lfo1Rate=.08 lfo1Retrig=0 lfo1>cut:.3 @Strobe"},
        {"Warehouse Piano", "Pattern", "aTable=9 aPos=.8 aUni=2 aDetune=.08 fltCutoff=7000 env2>cut:-.5 env1D=.8 env1S=.3 rvMix=.3 distOn=1 distDrive=.12 @Rave Piano"},
        {"Deep House Chord", "Pattern", "aTable=12 aPos=.4 bOn=1 bPos=.667 bUni=3 bLevel=.4 fltCutoff=600 env1D=.35 env2D=.2 dlMix=.32 @House Stabs"},
        {"Kingston", "Pattern", "aTable=14 aPos=.5 fltType=2 fltCutoff=900 env2>cut:-.4 env1D=.2 dlMix=.45 dlFeedback=.65 rvMix=.35 aLevel=1 env1D=.3 distOn=1 distDrive=.2 @Dub Skank"},
        {"Random Garden", "Pattern", "aTable=28 aPos=.3 aUni=3 aDetune=.25 bOn=1 bTable=30 bPos=.3 bOct=1 bLevel=.4 fltCutoff=1500 rnd>Apos:.3 rvMix=.4 @Dice"},
        // ==== third bank: add to the end only, projects and MIDI program changes refer to patches by number ====
        // 31 Oboe 32 Double bass 33 Plucked string 34 String box 35 Bit crushed 36 Sine harmonics 37 Symmetric 38 Raw 39 Linear 40 Snippets
        // 41 C604 42 Console 43 Wide set 44 Blended analogue 45 Gapped saw 46 Bright saw 47 Soft square 48 Soft triangle 49 Pulse set
        // ---- leads ----
        {"Skyline", "Lead", "aTable=46 aPos=.4 aUni=7 aDetune=.38 bOn=1 bTable=44 bPos=.5 bOct=-1 bUni=3 bDetune=.2 bLevel=.45 fltCutoff=10000"},
        {"Oboe Solo", "Lead", "aTable=31 aPos=.5 voiceMode=2 glide=.05 env1A=.05 fltCutoff=8000 lfo1Rate=5.2 lfo1>Apitch:.003 wheel>Apos:.4 rvMix=.36"},
        {"Gap Tooth", "Lead", "aTable=45 aPos=.5 aUni=5 aDetune=.3 lfo2Rate=.15 lfo2Retrig=0 lfo2>Apos:.4 fltCutoff=9000"},
        {"Midnight Sun", "Lead", "aTable=44 aPos=.7 aUni=6 aDetune=.42 aWidth=1 bOn=1 bTable=43 bPos=.3 bOct=1 bUni=3 bLevel=.35 rvSize=.85 rvMix=.36"},
        {"Laser Pointer", "Lead", "aTable=49 aPos=.6 aUni=2 aDetune=.1 env2A=.001 env2D=.09 env2>Apitch:.2 fltCutoff=9500 dlMix=.3"},
        {"Bitter Lead", "Lead", "aTable=35 aPos=.45 aUni=3 aDetune=.18 voiceMode=2 glide=.04 distOn=1 distDrive=.2 fltCutoff=7000 lfo1Rate=.4 lfo1>Apos:.3"},
        {"Soft Focus", "Lead", "aTable=47 aPos=.5 aUni=4 aDetune=.2 env1A=.03 fltType=0 fltCutoff=3800 rvMix=.4 rvSize=.75"},
        {"Console Hero", "Lead", "aTable=42 aPos=.7 bOn=1 bTable=42 bPos=.3 bSemi=7 bLevel=.4 fltOn=0 chOn=0 env1R=.08 lfo1Rate=6.2 lfo1>Apitch:.004 dlMix=.24"},
        {"Trance Whistle", "Lead", "aTable=48 aPos=.3 aOct=1 voiceMode=2 glide=.09 env1A=.02 noiseOn=1 noiseLevel=.04 noiseColor=.8 fltOn=0 lfo1Rate=5.5 lfo1>Apitch:.004 rvMix=.42 rvSize=.8"},
        {"Tearing Sync", "Lead", "aTable=46 aPos=.6 aWarpMode=2 aWarp=.15 env2A=.001 env2D=.9 env2S=.2 env2>Awarp:.55 aUni=2 aDetune=.12 distOn=1 distDrive=.3 fltCutoff=10500"},
        {"Octave Stack", "Lead", "aTable=44 aPos=.6 aUni=5 aDetune=.3 bOn=1 bTable=46 bPos=.5 bOct=1 bUni=5 bDetune=.35 bLevel=.55 subOn=1 subLevel=.35 fltCutoff=9000"},
        {"Raw Nerve", "Lead", "aTable=38 aPos=.65 aUni=4 aDetune=.26 fltType=3 fltCutoff=2400 fltRes=.3 lfo1Rate=.3 lfo1>cut:.2 distOn=1 distDrive=.35"},
        {"Heart Line", "Lead", "aTable=43 aPos=.35 aUni=5 aDetune=.3 bOn=1 bTable=22 bPos=.4 bUni=3 bDetune=.2 bLevel=.4 voiceMode=2 glide=.07 fltCutoff=6500"},
        {"Seven Seas", "Lead", "aPos=.667 aUni=8 aDetune=.5 aBlend=.7 bOn=1 bTable=48 bPos=.4 bOct=1 bUni=2 bLevel=.4 lfo2Rate=.2 lfo2Retrig=0 lfo2>cut:.12 fltCutoff=6000 rvMix=.38"},
        // ---- plucks ----
        {"Harp Strings", "Pluck", "aTable=33 aPos=.6 aUni=2 aDetune=.05 env1D=1.1 env1R=.9 fltCutoff=2200 rvMix=.38 rvSize=.7"},
        {"String Box Pluck", "Pluck", "aTable=34 aPos=.7 bOn=1 bTable=33 bPos=.4 bOct=1 bLevel=.4 env1D=.8 fltCutoff=1500 env2>cut:.1"},
        {"Pulse Point", "Pluck", "aTable=49 aPos=.3 aUni=3 aDetune=.2 fltCutoff=380 fltRes=.3 env1D=.4 dlMix=.3"},
        {"Sharp Edges", "Pluck", "aTable=46 aPos=.8 aUni=6 aDetune=.34 fltCutoff=320 env2D=.3 env2>cut:.12 env1D=.65"},
        {"Pebble", "Pluck", "aTable=36 aPos=.4 aOct=1 fltOn=0 env1D=.45 env2D=.04 env2>Apitch:.05 rvMix=.32 dlMix=.26"},
        {"Bit Pluck", "Pluck", "aTable=35 aPos=.6 aUni=2 aDetune=.1 aLevel=1 fltCutoff=1600 env1D=.6 distOn=1 distDrive=.15 dlDiv=13 dlMix=.3"},
        {"Two Tone Pluck", "Pluck", "aTable=44 aPos=.5 aUni=3 aDetune=.2 bOn=1 bTable=31 bPos=.6 bSemi=7 bLevel=.45 fltCutoff=500 env1D=.55"},
        {"Honey Drop", "Pluck", "aTable=48 aPos=.6 aUni=2 aDetune=.1 bOn=1 bPos=0 bOct=1 bLevel=.4 fltCutoff=1000 env1D=.65 chMix=.4 rvMix=.34"},
        {"Snap Pluck", "Pluck", "aTable=40 aPos=.4 noiseOn=1 noiseLevel=0 env3A=.0005 env3D=.02 env3S=0 env3>noise:.2 fltCutoff=800 env1D=.65 distOn=1 distDrive=.15"},
        {"Wide Pluck", "Pluck", "aTable=43 aPos=.5 aUni=7 aDetune=.45 aWidth=1 bOn=1 bTable=44 bPos=.6 bOct=1 bUni=5 bLevel=.35 fltCutoff=420 env1D=.6 rvMix=.36"},
        {"Bow and Release", "Pluck", "aTable=32 aPos=.7 aUni=2 aDetune=.06 env1D=1.1 env1R=.5 fltCutoff=1400 env2>Apos:.3 rvMix=.34"},
        // ---- bass ----
        {"Double Bass", "Bass", "aTable=32 aPos=.4 fltCutoff=700 env1D=.9 env1S=.3 env1R=.15 env2>Apos:.25 rvOn=1 rvMix=.08"},
        {"Square Root", "Bass", "aTable=47 aPos=.7 subOn=1 subLevel=.5 fltCutoff=380 env1S=.7 env2D=.14"},
        {"Pulse Bass", "Bass", "aTable=49 aPos=.25 aUni=2 aDetune=.08 aWidth=.2 fltCutoff=260 fltRes=.35 env2D=.13 env2>cut:.12"},
        {"Saw Tooth Bass", "Bass", "aTable=46 aPos=.5 bOn=1 bTable=46 bPos=.3 bFine=9 bLevel=.6 subOn=1 subLevel=.45 fltCutoff=300 fltDrive=.3"},
        {"Crushed Bass", "Bass", "aTable=35 aPos=.7 subOn=1 subLevel=.65 distOn=1 distDrive=.35 fltCutoff=900 env1S=.8"},
        {"Talking Low", "Bass", "aTable=22 aPos=.3 voiceMode=2 glide=.06 subOn=1 subLevel=.55 fltType=0 aLevel=1 fltCutoff=700 fltRes=.45 lfo1Sync=1 lfo1Div=11 lfo1>cut:.3 lfo1>Apos:.3 distOn=1 distDrive=.3 env1S=1"},
        {"Tunnel Bass", "Bass", "aTable=48 aPos=.8 aOct=-1 fltCutoff=800 env1S=1 env1R=.2 voiceMode=2 glide=.12 env2>cut:-.4 distOn=1 distDrive=.25"},
        {"Tech Stab Bass", "Bass", "aTable=41 aPos=.4 aLevel=1 fltCutoff=480 fltRes=.4 env1D=.32 env1S=0 env2D=.09 env2>cut:.15 distOn=1 distDrive=.2"},
        {"Wobble Plate", "Bass", "aTable=46 aPos=.7 aUni=3 aDetune=.2 aWidth=.3 subOn=1 subLevel=.6 env1S=1 fltCutoff=400 fltRes=.4 lfo1Sync=1 lfo1Div=10 lfo1>cut:.35 env2>cut:-.4 distOn=1 distDrive=.3"},
        {"Bell Bottom", "Bass", "aTable=4 aPos=.2 subOn=1 subLevel=.6 fltCutoff=1200 env1D=.8 env1S=.2 env2D=.3 env2>Apos:.4"},
        // ---- pads ----
        {"Oboe d'Amore", "Pad", "aTable=31 aPos=.4 aUni=4 aDetune=.2 bOn=1 bTable=20 bPos=.5 bUni=3 bDetune=.2 bLevel=.45 fltCutoff=4200"},
        {"Harp Halo", "Pad", "aTable=34 aPos=.5 aUni=5 aDetune=.25 bOn=1 bTable=33 bPos=.5 bOct=1 bUni=3 bLevel=.4 rvSize=.95 rvMix=.5"},
        {"Analogue Sunset", "Pad", "aTable=44 aPos=.4 aUni=6 aDetune=.35 fltType=1 fltCutoff=1400 fltRes=.15 lfo2Rate=.08 lfo2Retrig=0 lfo2>cut:.2 env1A=1.2"},
        {"Glacier", "Pad", "aTable=43 aPos=.6 aUni=5 aDetune=.4 aOct=1 bOn=1 bTable=47 bPos=.3 bUni=3 bLevel=.5 env1A=2.2 env1R=3.5 fltCutoff=6500 rvSize=.98 rvMix=.52"},
        {"Weather System", "Pad", "aTable=38 aPos=.3 aUni=6 aDetune=.45 noiseOn=1 noiseLevel=.1 noiseColor=.3 lfo2Shape=6 lfo2Rate=.3 lfo2>cut:.2 lfo3Shape=6 lfo3Rate=.2 lfo3>pan:.4 fltCutoff=1800"},
        {"Soft Machine", "Pad", "aTable=47 aPos=.4 aUni=4 aDetune=.22 bOn=1 bTable=48 bPos=.5 bOct=-1 bUni=2 bLevel=.6 fltCutoff=2600 lfo2Sync=1 lfo2Div=7 lfo2>amp:.18"},
        {"Bowed Glass", "Pad", "aTable=36 aPos=.7 aUni=3 aDetune=.12 bOn=1 bTable=8 bPos=.4 bOct=1 bUni=3 bLevel=.35 env1A=.7 fltCutoff=7500 lfo1Rate=.2 rvMix=.46"},
        {"Moving Water", "Pad", "aTable=39 aPos=.4 aUni=5 aDetune=.3 lfo2Shape=6 lfo2Rate=1.2 lfo2>Apos:.3 lfo3Rate=.13 lfo3Retrig=0 lfo3>cut:.2 fltCutoff=3000"},
        {"Old Cinema", "Pad", "aTable=32 aPos=.6 aUni=6 aDetune=.3 bOn=1 bTable=17 bPos=.5 bOct=1 bUni=4 bDetune=.3 bLevel=.45 lfo2Rate=.7 lfo2>Apitch:.002 fltCutoff=2400 env1A=.6"},
        {"Vapour", "Pad", "aTable=40 aPos=.3 aUni=6 aDetune=.5 fltType=2 fltCutoff=1500 fltRes=.2 lfo1>cut:.2 env1A=1.8 env1R=3 rvSize=.95 rvMix=.55 aLevel=1"},
        {"Two Suns", "Pad", "aTable=46 aPos=.3 aUni=4 aDetune=.3 aPan=-.5 bOn=1 bTable=45 bPos=.6 bUni=4 bDetune=.3 bPan=.5 bLevel=.6 lfo2Rate=.1 lfo2Retrig=0 lfo2>Bpos:.35 fltCutoff=3200"},
        {"Sleep Mode", "Pad", "aTable=48 aPos=.2 aUni=3 aDetune=.15 subOn=1 subLevel=.3 fltCutoff=1100 env1A=2.5 env1R=4 rvSize=.9 rvMix=.5 lfo1Rate=.06"},
        // ---- keys ----
        {"Upright Memory", "Keys", "aTable=9 aPos=.5 aUni=2 aDetune=.1 noiseOn=1 noiseLevel=.02 lfo1Rate=.6 lfo1>Apitch:.0012 fltCutoff=2200 env1D=1.4 env1S=.1 rvMix=.32 dlOn=0"},
        {"Analogue Keys", "Keys", "aTable=44 aPos=.5 aUni=2 aDetune=.12 env1D=.9 env1S=.45 fltType=1 fltCutoff=1600 env2>cut:.2 chMix=.4"},
        {"Dulcimer", "Keys", "aTable=33 aPos=.8 aUni=3 aDetune=.1 bOn=1 bTable=34 bPos=.5 bOct=1 bLevel=.35 env1D=1.3 env1S=0 env1R=.7 fltCutoff=8000 dlOn=0 rvMix=.32"},
        {"Glass Organ", "Keys", "aTable=36 aPos=.5 bOn=1 bTable=12 bPos=.3 bOct=1 bLevel=.35 env1A=.02 env1S=1 env1R=.25 fltOn=0 lfo1Rate=5.8 lfo1>amp:.1 chMix=.4"},
        {"Square Piano", "Keys", "aTable=47 aPos=.6 bOn=1 bTable=9 bPos=.6 bLevel=.6 env1D=1.2 env1S=.15 fltCutoff=3500 env2>cut:.12"},
        {"Late Night EP", "Keys", "aTable=10 aPos=.25 aUni=2 aDetune=.06 bOn=1 bPos=0 bOct=1 bLevel=.18 env1D=2 env1S=.25 fltCutoff=2600 lfo1Rate=3.8 lfo1>pan:.4 rvMix=.36"},
        {"Console Keys", "Keys", "aTable=42 aPos=.4 aUni=2 aDetune=.08 env1D=.7 env1S=.3 env1R=.12 fltCutoff=5000 chOn=0 dlMix=.22"},
        {"Steel Drum", "Keys", "aTable=24 aPos=.45 bOn=1 bTable=36 bPos=.6 bOct=1 bLevel=.4 env1D=.7 env1S=0 env2D=.05 env2>Apitch:.015 fltOn=0 rvMix=.3"},
        {"Chapel Reed", "Keys", "aTable=31 aPos=.7 aUni=2 aDetune=.08 bOn=1 bTable=12 bPos=.5 bOct=-1 bLevel=.5 env1A=.06 env1S=1 env1R=.4 fltCutoff=6000 rvSize=.9 rvMix=.46"},
        // ---- fx ----
        {"Falling Star", "FX", "aTable=36 aPos=.6 aOct=2 env2A=.001 env2D=3 env2S=0 env2>Apitch:.5 env1D=3 env1S=0 fltOn=0 dlMix=.45 dlFeedback=.7 rvSize=.95 rvMix=.5"},
        {"Long Fall", "FX", "aPos=.667 aUni=7 aDetune=.6 noiseOn=1 noiseLevel=.4 fltCutoff=300 env2A=.001 env2D=5 env2S=0 env2>cut:.6 env2>Apitch:.25 env1D=6 env1S=0"},
        {"Broken Modem", "FX", "aTable=35 aPos=.8 aLevel=1 distOn=1 distDrive=.3 lfo1Shape=5 lfo1Rate=14 lfo1>Apitch:.2 lfo2Shape=4 lfo2Rate=9 lfo2>amp:.4 lfo3Shape=5 lfo3Rate=4 lfo3>Apos:.5 fltType=2 fltCutoff=2200 fltRes=.3"},
        {"Deep Space Ping", "FX", "aTable=48 aPos=.1 aOct=1 env1A=.001 aLevel=1 env1D=.7 env1S=0 fltOn=0 dlDiv=7 dlMix=.5 dlFeedback=.8 rvSize=1 rvMix=.55"},
        {"Engine Room", "FX", "aTable=38 aPos=.7 aOct=-2 aUni=5 aDetune=.6 lfo1Shape=2 lfo1Rate=7 lfo1>amp:.4 fltCutoff=900 fltRes=.3 distOn=1 distDrive=.4 env1A=.5"},
        {"Static Rain", "FX", "aOn=0 noiseOn=1 noiseLevel=1 distOn=1 distDrive=.4 noiseColor=.9 lfo1Shape=5 lfo1Rate=18 lfo1>amp:.8 lfo2Shape=5 lfo2Rate=15 lfo2>pan:.8 fltType=0 fltCutoff=8000 rvMix=.45"},
        {"Riser in Fifths", "FX", "aTable=46 aPos=.5 aUni=5 aDetune=.4 bOn=1 bTable=46 bPos=.5 bSemi=7 bUni=5 bLevel=.6 env2A=4 env2S=1 env2>cut:.5 env2>Apitch:.25 env2>Bpitch:.25 fltCutoff=400 env1A=.3"},
        // ---- patterns: sounds made to be driven by the grid ----
        {"Afterglow Pluck", "Pattern", "aTable=44 aPos=.6 aUni=6 aDetune=.36 bOn=1 bTable=43 bPos=.4 bOct=1 bUni=3 bLevel=.35 fltCutoff=380 @Afterglow"},
        {"Coast Road", "Pattern", "aTable=46 aPos=.4 aUni=5 aDetune=.32 bOn=1 bTable=48 bPos=.4 bOct=1 bLevel=.4 fltCutoff=450 rvMix=.34 @Coastline"},
        {"Motorway", "Pattern", "aTable=45 aPos=.4 aUni=4 aDetune=.26 fltCutoff=320 fltRes=.3 env2D=.15 env1D=.3 @Fast Lane"},
        {"Double Helix", "Pattern", "aTable=37 aPos=.5 aUni=3 aDetune=.2 bOn=1 bTable=36 bPos=.5 bOct=1 bLevel=.4 fltCutoff=700 dlMix=.3 @Helix"},
        {"Polar Express", "Pattern", "aTable=43 aPos=.6 aUni=5 aDetune=.34 fltCutoff=500 rvMix=.38 rvSize=.8 @Northbound"},
        {"Eight Bar Climb", "Pattern", "aUni=7 aDetune=.42 bOn=1 bTable=46 bPos=.6 bOct=1 bUni=4 bLevel=.35 fltCutoff=350 m1>cut:.2 @Slow Climb"},
        {"Spun Silver", "Pattern", "aTable=33 aPos=.7 aUni=2 aDetune=.08 bOn=1 bTable=8 bPos=.5 bOct=1 bLevel=.3 fltCutoff=1500 env1D=.6 @Silver Thread"},
        {"Horizon Lead", "Pattern", "aTable=44 aPos=.7 aUni=7 aDetune=.42 bOn=1 bTable=46 bPos=.4 bOct=1 bUni=5 bLevel=.4 fltCutoff=6500 env2>cut:-.5 env1S=.85 env1R=.35 @Horizon Call"},
        {"Dawn Chorus", "Pattern", "aTable=31 aPos=.5 aUni=3 aDetune=.16 bOn=1 bTable=19 bPos=.6 bOct=1 bLevel=.45 fltCutoff=6000 env2>cut:-.5 env1A=.02 env1S=.85 env1R=.35 @First Light"},
        {"October", "Pattern", "aTable=9 aPos=.5 aUni=2 aDetune=.06 fltCutoff=3200 env2>cut:-.4 env1D=1.2 env1S=.2 env1R=.5 rvMix=.38 @Falling Leaves"},
        {"Unanswered", "Pattern", "aTable=22 aPos=.4 aUni=5 aDetune=.26 bOn=1 bPos=.667 bUni=4 bLevel=.4 fltCutoff=5000 env2>cut:-.5 env1A=.015 env1S=.9 env1R=.4 @Question"},
        {"Moon Bridge", "Pattern", "aTable=18 aPos=.5 aUni=4 aDetune=.22 bOn=1 bTable=34 bPos=.6 bLevel=.5 fltCutoff=5500 env2>cut:-.5 env1A=.02 env1S=.85 env1R=.4 rvMix=.38 @Half Moon"},
        {"Belfry", "Pattern", "aTable=4 aPos=.35 bOn=1 bTable=36 bPos=.5 bOct=1 bLevel=.35 fltOn=0 env1D=1.4 env1R=1.2 rvSize=.9 rvMix=.44 @Carillon"},
        {"Jar of Fireflies", "Pattern", "aTable=36 aPos=.4 aOct=1 bOn=1 bTable=30 bPos=.2 bLevel=.3 fltCutoff=3000 env1D=.4 dlMix=.42 dlFeedback=.6 rvMix=.4 @Fireflies"},
        {"Old Town", "Pattern", "aTable=13 aPos=.6 aUni=2 aDetune=.06 fltCutoff=1600 env1D=.5 rvMix=.3 @Cobbles"},
        {"Moth Dance", "Pattern", "aTable=48 aPos=.5 aUni=2 aDetune=.1 bOn=1 bPos=0 bOct=1 bLevel=.35 fltCutoff=1200 env1D=.35 chMix=.4 @Moth"},
        {"Cavern", "Pattern", "aTable=36 aPos=.2 aOct=1 fltOn=0 env1D=.35 dlDiv=8 dlMix=.45 dlFeedback=.65 rvSize=.98 rvMix=.5 @Dripping Tap"},
        {"Chimes at Night", "Pattern", "aTable=24 aPos=.3 aOct=1 bOn=1 bTable=8 bPos=.3 bLevel=.35 fltOn=0 env1D=.8 env1R=.8 rvSize=.85 rvMix=.46 @Wind Chime"},
        {"Hotel Lobby", "Pattern", "aTable=10 aPos=.35 env1D=.9 env1S=.2 fltCutoff=2400 chMix=.45 lfo1Rate=4 lfo1>pan:.3 @Late Checkout"},
        {"Tresillo", "Pattern", "aTable=43 aPos=.4 aUni=4 aDetune=.28 fltCutoff=450 fltRes=.28 @Tresillo Run"},
        {"Cat Nine", "Pattern", "aTable=49 aPos=.4 aUni=3 aDetune=.2 fltCutoff=420 fltRes=.35 dlMix=.28 @Nine Lives"},
        {"Last Bus Home", "Pattern", "aTable=47 aPos=.6 aOct=-1 voiceMode=1 subOn=1 subLevel=.5 fltCutoff=300 env1D=.35 env1R=.06 chOn=0 dlOn=0 rvMix=.08 @Night Bus"},
        {"Low Roller", "Pattern", "aTable=46 aPos=.5 aOct=-1 voiceMode=1 fltCutoff=260 fltRes=.25 env1D=.32 env1R=.05 env2D=.09 chOn=0 dlOn=0 rvOn=0 distOn=1 distDrive=.2 @Rolling Low"},
        {"Kinked", "Pattern", "aTable=49 aPos=.1 aOct=-1 voiceMode=2 glide=.06 fltCutoff=240 fltRes=.78 fltDrive=.35 env1S=.6 env1R=.06 env2D=.15 distOn=1 distDrive=.45 chOn=0 rvMix=.1 @Acid Kink"},
        {"Drip Feed", "Pattern", "aPos=.667 aOct=-1 voiceMode=2 glide=.08 fltCutoff=200 fltRes=.82 env1S=.5 env1R=.06 env2D=.2 distOn=1 distDrive=.35 chOn=0 dlMix=.25 rvMix=.14 @Acid Drip"},
        {"Two Step", "Pattern", "aTable=32 aPos=.5 aOct=-1 voiceMode=1 subOn=1 subLevel=.55 fltCutoff=420 env1D=.3 env1R=.06 chOn=0 dlOn=0 rvMix=.1 @Garage Skip"},
        {"Server Hall", "Pattern", "aTable=41 aPos=.5 aOct=-1 voiceMode=1 fltCutoff=260 fltRes=.4 env1D=.16 env1R=.04 env2D=.07 chOn=0 dlOn=0 rvMix=.1 distOn=1 distDrive=.3 @Machine Room"},
        {"Offbeat Glow", "Pattern", "aTable=44 aPos=.5 aUni=6 aDetune=.38 bOn=1 bTable=46 bPos=.4 bUni=4 bLevel=.4 fltCutoff=3500 env2>cut:-.4 env1S=.9 env1R=.2 @Offbeat Chords"},
        {"Gatekeeper", "Pattern", "aTable=43 aPos=.5 aUni=7 aDetune=.45 bOn=1 bTable=22 bPos=.5 bUni=4 bLevel=.4 fltCutoff=4500 env2>cut:-.5 env1S=1 env1R=.08 @Gate Runner"},
        {"Basement Chords", "Pattern", "aTable=12 aPos=.5 bOn=1 bTable=47 bPos=.4 bLevel=.5 fltCutoff=900 env2D=.18 env1D=.35 dlMix=.28 @Garage Chords"},
        {"Clave Organ", "Pattern", "aTable=6 aPos=.5 bOn=1 bTable=12 bPos=.6 bOct=1 bLevel=.35 fltCutoff=3500 env2>cut:-.4 env1D=.4 env1S=.4 env1R=.08 @Clave Chords"},
        {"Slot Machine", "Pattern", "aTable=42 aPos=.5 bOn=1 bTable=36 bPos=.5 bOct=1 bLevel=.35 fltCutoff=2500 env1D=.25 dlMix=.34 @Loose Change"},
    };
    return p;
}

// Expands one shorthand patch. Anything it cannot read is kept as an unknown id, which the patch check reports.
template <typename PatchType>
inline PatchType expandShortPatch(const ShortPatch& sp) {
    PatchType out{sp.name, sp.category, {}};
    std::string spec = std::string(detail::baseFor(sp.category)) + " " + sp.spec, pattern;
    if (const auto at = spec.find('@'); at != std::string::npos) { pattern = spec.substr(at + 1); spec.resize(at); }
    auto put = [&](int id, float v) { out.values.push_back({paramDef(id).id.c_str(), v}); };
    std::istringstream in(spec); std::string t; bool bad = false;
    std::vector<std::pair<std::pair<int, int>, float>> mods;
    while (in >> t) {
        const auto eq = t.find('='), gt = t.find('>'), co = t.find(':');
        if (eq != std::string::npos) {
            const int id = findParam(t.substr(0, eq));
            if (id < 0) bad = true; else put(id, std::strtof(t.c_str() + eq + 1, nullptr));
        } else if (gt != std::string::npos && co != std::string::npos) {
            const std::pair<int, int> route{detail::shortSource(t.substr(0, gt)), detail::shortDest(t.substr(gt + 1, co - gt - 1))};
            const float amt = std::strtof(t.c_str() + co + 1, nullptr);
            if (route.first < 0 || route.second < 0) { bad = true; continue; }
            bool merged = false;
            for (auto& m : mods) if (m.first == route) { m.second += amt; merged = true; } // tops up or cancels the base routing
            if (!merged) mods.push_back({route, amt});
        } else bad = true;
    }
    int slot = 0;
    for (const auto& m : mods) {
        if (std::abs(m.second) < 0.0005f) continue;
        if (slot >= kNumSlots) { bad = true; break; }
        put(slotParam(slot, sSrc), (float) m.first.first); put(slotParam(slot, sDst), (float) m.first.second); put(slotParam(slot, sAmt), m.second);
        ++slot;
    }
    if (!pattern.empty()) {
        const int i = findPattern(pattern);
        if (i < 0) bad = true;
        else { std::vector<float> v((size_t) kNumParams, 0.0f); applyNamedPattern(namedPatterns()[(size_t) i], v.data()); for (int id = pArpOn; id < kNumParams; ++id) if (id != pArpLatch && id != pArpStyle) put(id, v[(size_t) id]); }
    }
    if (bad) out.values.push_back({"unreadable", 0.0f});
    return out;
}

} // namespace tenet
