// Factory patches. Each one lists only what differs from the parameter defaults.
// Master levels come from PresetLevels.inc, written by tools/patch_levels.
#pragma once
#include "MorePresets.h"
#include <string>

namespace tenet {

struct Patch {
    const char* name;
    const char* category;
    std::vector<std::pair<const char*, float>> values;
};

#define MM(n, s, d, a) {"mm" #n "Src", (float) (s)}, {"mm" #n "Dst", (float) (d)}, {"mm" #n "Amt", (float) (a)}
#define FX_SPACE(dl, rv) {"chOn", 1}, {"dlOn", 1}, {"dlMix", (float) (dl)}, {"rvOn", 1}, {"rvMix", (float) (rv)}

inline const std::vector<Patch>& basePatches() {
    static const std::vector<Patch> p = {
        {"Init", "Init", {}},
        // ---- leads ----
        {"Skyline Saws", "Lead", {{"aPos", 0.667f}, {"aUni", 7}, {"aDetune", 0.45f}, {"aBlend", 0.6f}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", 1}, {"bUni", 5}, {"bDetune", 0.4f}, {"bLevel", 0.5f},
            {"fltCutoff", 9000}, {"env1A", 0.004f}, {"env1D", 0.4f}, {"env1S", 0.8f}, {"env1R", 0.35f}, FX_SPACE(0.22, 0.25), {"dlDiv", 11}, {"rvSize", 0.6f},
            MM(1, msVelocity, mdCutoff, 0.1), MM(2, msModWheel, mdCutoff, -0.3), MM(3, msMacro1, mdCutoff, -0.45), MM(4, msMacro2, mdRvMix, 0.5), MM(5, msMacro3, mdADetune, 0.4), MM(6, msMacro4, mdDlMix, 0.5)}},
        {"Anthem Gate", "Lead", {{"aPos", 0.667f}, {"aUni", 7}, {"aDetune", 0.5f}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", -1}, {"bUni", 3}, {"bDetune", 0.3f}, {"bLevel", 0.55f},
            {"fltCutoff", 7000}, {"env1A", 0.01f}, {"env1S", 1.0f}, {"env1R", 0.25f}, {"lfo1Shape", 3}, {"lfo1Sync", 1}, {"lfo1Div", 13}, {"lfo1Retrig", 0}, FX_SPACE(0.2, 0.3), {"dlDiv", 11},
            MM(1, msLfo1, mdAmpLevel, 0.45), MM(2, msMacro1, mdCutoff, -0.4), MM(3, msMacro2, mdRvMix, 0.5), MM(4, msModWheel, mdCutoff, -0.3)}},
        {"Sync Screamer", "Lead", {{"aPos", 0.667f}, {"aWarpMode", 2}, {"aWarp", 0.15f}, {"aUni", 2}, {"aDetune", 0.12f}, {"voiceMode", 2}, {"glide", 0.05f}, {"fltCutoff", 12000},
            {"env2A", 0.001f}, {"env2D", 0.7f}, {"env2S", 0.2f}, {"distOn", 1}, {"distDrive", 0.35f}, {"dlOn", 1}, {"dlMix", 0.25f}, {"rvOn", 1}, {"rvMix", 0.18f},
            MM(1, msEnv2, mdAWarp, 0.55), MM(2, msModWheel, mdAWarp, 0.3), MM(3, msMacro1, mdAWarp, 0.5), MM(4, msMacro2, mdRvMix, 0.5), MM(5, msLfo1, mdAPitch, 0.003), {"lfo1Rate", 5.5f}}},
        {"Hoover Rise", "Lead", {{"aTable", 1}, {"aPos", 0.3f}, {"aUni", 6}, {"aDetune", 0.7f}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", -1}, {"bUni", 4}, {"bDetune", 0.6f}, {"bLevel", 0.6f},
            {"fltCutoff", 6000}, {"fltRes", 0.2f}, {"env1A", 0.02f}, {"env1R", 0.3f}, {"env2A", 0.001f}, {"env2D", 0.18f}, {"env2S", 0}, {"lfo1Rate", 3.2f}, {"chOn", 1}, {"chMix", 0.5f}, {"rvOn", 1}, {"rvMix", 0.2f},
            MM(1, msEnv2, mdAPitch, -0.12), MM(2, msEnv2, mdBPitch, -0.12), MM(3, msLfo1, mdAPos, 0.25), MM(4, msMacro1, mdCutoff, -0.4), MM(5, msMacro2, mdRvMix, 0.5)}},
        {"Whistle", "Lead", {{"ampLevel", 1.0f}, {"aPos", 0.05f}, {"voiceMode", 2}, {"glide", 0.08f}, {"fltOn", 0}, {"env1A", 0.03f}, {"env1R", 0.25f}, {"lfo1Rate", 5.2f}, {"noiseOn", 1}, {"noiseLevel", 0.08f}, {"noiseColor", 0.8f},
            {"dlOn", 1}, {"dlMix", 0.3f}, {"rvOn", 1}, {"rvMix", 0.3f}, MM(1, msLfo1, mdAPitch, 0.004), MM(2, msModWheel, mdAPitch, 0.006), MM(3, msMacro1, mdAPos, 0.3), MM(4, msMacro2, mdRvMix, 0.5)}},
        {"Supersaw Wall", "Lead", {{"aPos", 0.667f}, {"aUni", 8}, {"aDetune", 0.55f}, {"aBlend", 0.7f}, {"aWidth", 1}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", 1}, {"bUni", 8}, {"bDetune", 0.5f}, {"bBlend", 0.7f}, {"bLevel", 0.45f},
            {"subOn", 1}, {"subLevel", 0.4f}, {"fltType", 0}, {"fltCutoff", 14000}, {"env1A", 0.006f}, {"env1R", 0.5f}, FX_SPACE(0.18, 0.35), {"rvSize", 0.7f},
            MM(1, msMacro1, mdCutoff, -0.5), MM(2, msMacro2, mdRvMix, 0.5), MM(3, msMacro3, mdADetune, 0.4), MM(4, msMacro3, mdBDetune, 0.4)}},
        {"8-Bit Hero", "Lead", {{"aTable", 7}, {"aPos", 0.35f}, {"fltOn", 0}, {"env1A", 0.001f}, {"env1D", 0.2f}, {"env1S", 0.6f}, {"env1R", 0.08f}, {"lfo1Shape", 4}, {"lfo1Rate", 12},
            {"dlOn", 1}, {"dlMix", 0.25f}, {"dlDiv", 10}, MM(1, msModWheel, mdAPos, 0.5), MM(2, msMacro1, mdAPos, 0.6), MM(3, msMacro2, mdDlMix, 0.5), MM(4, msEnv2, mdAPos, 0.2)}},
        // ---- plucks ----
        {"Uplift Pluck", "Pluck", {{"ampLevel", 1.0f}, {"aPos", 0.667f}, {"aUni", 5}, {"aDetune", 0.35f}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", 1}, {"bUni", 3}, {"bDetune", 0.3f}, {"bLevel", 0.4f},
            {"fltCutoff", 260}, {"fltRes", 0.22f}, {"env1A", 0.001f}, {"env1D", 0.55f}, {"env1S", 0}, {"env1R", 0.45f}, {"env2A", 0.001f}, {"env2D", 0.26f}, {"env2S", 0}, {"env2R", 0.26f},
            FX_SPACE(0.3, 0.3), {"dlDiv", 11}, MM(1, msEnv2, mdCutoff, 0.62), MM(2, msVelocity, mdCutoff, 0.12), MM(3, msMacro1, mdCutoff, 0.3), MM(4, msMacro2, mdRvMix, 0.5), MM(5, msMacro3, mdDlMix, 0.4)}},
        {"Plucked Glass", "Pluck", {{"ampLevel", 1.0f}, {"aTable", 8}, {"aPos", 0.2f}, {"aUni", 3}, {"aDetune", 0.2f}, {"fltType", 0}, {"fltCutoff", 900}, {"env1A", 0.001f}, {"env1D", 0.9f}, {"env1S", 0}, {"env1R", 0.7f},
            {"env2A", 0.001f}, {"env2D", 0.4f}, {"env2S", 0}, FX_SPACE(0.28, 0.4), {"rvSize", 0.7f}, MM(1, msEnv2, mdCutoff, 0.45), MM(2, msEnv2, mdAPos, 0.5), MM(3, msMacro1, mdAPos, 0.5), MM(4, msMacro2, mdRvMix, 0.5)}},
        {"Arp Sparkle", "Pluck", {{"ampLevel", 1.0f}, {"aTable", 4}, {"aPos", 0.25f}, {"bOn", 1}, {"bPos", 0.333f}, {"bOct", 1}, {"bLevel", 0.35f}, {"fltType", 0}, {"fltCutoff", 5000}, {"env1A", 0.001f}, {"env1D", 0.3f}, {"env1S", 0}, {"env1R", 0.3f},
            {"env2A", 0.001f}, {"env2D", 0.15f}, {"env2S", 0}, {"dlOn", 1}, {"dlMix", 0.35f}, {"dlDiv", 11}, {"dlFeedback", 0.5f}, {"rvOn", 1}, {"rvMix", 0.25f},
            MM(1, msEnv2, mdAPos, 0.4), MM(2, msVelocity, mdAPos, 0.2), MM(3, msMacro1, mdAPos, 0.5), MM(4, msMacro2, mdDlMix, 0.4)}},
        {"Stab Chords", "Pluck", {{"ampLevel", 1.0f}, {"aPos", 0.667f}, {"aUni", 4}, {"aDetune", 0.3f}, {"bOn", 1}, {"bPos", 1.0f}, {"bUni", 2}, {"bDetune", 0.2f}, {"bLevel", 0.4f}, {"fltCutoff", 500}, {"fltRes", 0.15f},
            {"env1A", 0.001f}, {"env1D", 0.3f}, {"env1S", 0.15f}, {"env1R", 0.2f}, {"env2A", 0.001f}, {"env2D", 0.18f}, {"env2S", 0.1f}, {"chOn", 1}, {"rvOn", 1}, {"rvMix", 0.3f},
            MM(1, msEnv2, mdCutoff, 0.5), MM(2, msMacro1, mdCutoff, 0.3), MM(3, msMacro2, mdRvMix, 0.5)}},
        {"Organ Stab", "Pluck", {{"ampLevel", 1.0f}, {"aTable", 6}, {"aPos", 0.7f}, {"bOn", 1}, {"bTable", 6}, {"bPos", 0.2f}, {"bOct", -1}, {"bLevel", 0.6f}, {"fltType", 0}, {"fltCutoff", 6000}, {"env1A", 0.001f}, {"env1D", 0.25f}, {"env1S", 0.5f}, {"env1R", 0.12f},
            {"chOn", 1}, {"chMix", 0.5f}, {"rvOn", 1}, {"rvMix", 0.2f}, MM(1, msMacro1, mdAPos, -0.6), MM(2, msMacro2, mdRvMix, 0.5), MM(3, msVelocity, mdAPos, 0.15)}},
        // ---- bass ----
        {"Offbeat Bass", "Bass", {{"aPos", 0.667f}, {"aOct", -1}, {"subOn", 1}, {"subOct", -1}, {"subLevel", 0.75f}, {"voiceMode", 1}, {"fltCutoff", 160}, {"fltRes", 0.18f}, {"fltDrive", 0.2f},
            {"env1A", 0.001f}, {"env1D", 0.28f}, {"env1S", 0.3f}, {"env1R", 0.08f}, {"env2A", 0.001f}, {"env2D", 0.16f}, {"env2S", 0},
            MM(1, msEnv2, mdCutoff, 0.4), MM(2, msMacro1, mdCutoff, 0.3), MM(3, msMacro2, mdDrive, 0.6)}},
        {"Rolling Bass", "Bass", {{"ampLevel", 1.0f}, {"aPos", 0.8f}, {"aOct", -1}, {"aUni", 2}, {"aDetune", 0.1f}, {"aWidth", 0.2f}, {"subOn", 1}, {"subLevel", 0.6f}, {"voiceMode", 1}, {"fltCutoff", 220}, {"fltRes", 0.3f},
            {"env1A", 0.001f}, {"env1D", 0.2f}, {"env1S", 0.2f}, {"env1R", 0.06f}, {"env2A", 0.001f}, {"env2D", 0.11f}, {"env2S", 0},
            MM(1, msEnv2, mdCutoff, 0.38), MM(2, msVelocity, mdCutoff, 0.1), MM(3, msMacro1, mdCutoff, 0.3), MM(4, msMacro2, mdRes, 0.5)}},
        {"Acid Line", "Bass", {{"aPos", 0.667f}, {"aOct", -1}, {"voiceMode", 2}, {"glide", 0.06f}, {"fltCutoff", 180}, {"fltRes", 0.8f}, {"fltDrive", 0.35f}, {"env1A", 0.001f}, {"env1D", 0.3f}, {"env1S", 0.6f}, {"env1R", 0.08f},
            {"env2A", 0.001f}, {"env2D", 0.2f}, {"env2S", 0}, {"distOn", 1}, {"distDrive", 0.4f}, {"dlOn", 1}, {"dlMix", 0.15f}, {"dlDiv", 11},
            MM(1, msEnv2, mdCutoff, 0.45), MM(2, msVelocity, mdCutoff, 0.2), MM(3, msMacro1, mdCutoff, 0.4), MM(4, msMacro2, mdRes, -0.5), MM(5, msModWheel, mdCutoff, 0.3)}},
        {"Reese Engine", "Bass", {{"aPos", 0.667f}, {"aOct", -1}, {"aFine", -14}, {"aUni", 2}, {"aDetune", 0.2f}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", -1}, {"bFine", 14}, {"bUni", 2}, {"bDetune", 0.2f}, {"bLevel", 0.7f},
            {"voiceMode", 2}, {"glide", 0.04f}, {"fltCutoff", 700}, {"fltRes", 0.25f}, {"fltDrive", 0.3f}, {"env1A", 0.004f}, {"env1S", 1}, {"env1R", 0.15f}, {"lfo1Rate", 0.15f}, {"lfo1Retrig", 0}, {"distOn", 1}, {"distDrive", 0.3f},
            MM(1, msLfo1, mdCutoff, 0.12), MM(2, msMacro1, mdCutoff, 0.35), MM(3, msModWheel, mdCutoff, 0.3)}},
        {"Wobble Sweep", "Bass", {{"aTable", 2}, {"aPos", 0.3f}, {"aOct", -1}, {"subOn", 1}, {"subLevel", 0.6f}, {"voiceMode", 2}, {"fltCutoff", 600}, {"fltRes", 0.3f}, {"env1A", 0.003f}, {"env1S", 1}, {"env1R", 0.1f},
            {"lfo1Sync", 1}, {"lfo1Div", 10}, {"lfo1Shape", 1}, {"distOn", 1}, {"distDrive", 0.3f},
            MM(1, msLfo1, mdAPos, 0.3), MM(2, msLfo1, mdCutoff, 0.2), MM(3, msMacro1, mdLfo1Rate, 0.3), MM(4, msMacro2, mdAPos, 0.4), MM(5, msModWheel, mdCutoff, 0.3)}},
        {"Vowel Bass", "Bass", {{"aTable", 3}, {"aPos", 0.1f}, {"aOct", -1}, {"aUni", 2}, {"aDetune", 0.1f}, {"subOn", 1}, {"subLevel", 0.5f}, {"voiceMode", 2}, {"glide", 0.03f}, {"fltOn", 0}, {"env1A", 0.003f}, {"env1S", 1}, {"env1R", 0.1f},
            {"lfo1Sync", 1}, {"lfo1Div", 7}, {"lfo1Shape", 2}, {"distOn", 1}, {"distDrive", 0.25f}, MM(1, msLfo1, mdAPos, 0.45), MM(2, msMacro1, mdAPos, 0.6), MM(3, msModWheel, mdAPos, 0.5)}},
        {"Sub Roller", "Bass", {{"aPos", 0.15f}, {"aOct", -2}, {"subOn", 1}, {"subOct", -1}, {"subLevel", 0.5f}, {"voiceMode", 1}, {"fltCutoff", 500}, {"fltDrive", 0.25f}, {"env1A", 0.002f}, {"env1D", 0.3f}, {"env1S", 0.7f}, {"env1R", 0.06f},
            MM(1, msMacro1, mdAPos, 0.5), MM(2, msMacro2, mdDrive, 0.6)}},
        // ---- pads ----
        {"Dream Strings", "Pad", {{"aPos", 0.667f}, {"aUni", 7}, {"aDetune", 0.3f}, {"aWidth", 1}, {"bOn", 1}, {"bTable", 1}, {"bPos", 0.2f}, {"bUni", 4}, {"bDetune", 0.25f}, {"bLevel", 0.5f}, {"fltType", 0}, {"fltCutoff", 3200},
            {"env1A", 0.7f}, {"env1D", 1.0f}, {"env1S", 0.85f}, {"env1R", 1.6f}, {"lfo1Rate", 0.2f}, {"lfo1Retrig", 0}, {"chOn", 1}, {"chMix", 0.5f}, {"rvOn", 1}, {"rvMix", 0.4f}, {"rvSize", 0.75f},
            MM(1, msLfo1, mdBPos, 0.2), MM(2, msMacro1, mdCutoff, 0.25), MM(3, msMacro2, mdRvMix, 0.5), MM(4, msModWheel, mdCutoff, 0.2)}},
        {"Glass Pad", "Pad", {{"aTable", 8}, {"aPos", 0.3f}, {"aUni", 4}, {"aDetune", 0.25f}, {"aWidth", 1}, {"bOn", 1}, {"bTable", 8}, {"bPos", 0.7f}, {"bOct", 1}, {"bUni", 3}, {"bLevel", 0.4f}, {"fltType", 0}, {"fltCutoff", 5000},
            {"env1A", 1.2f}, {"env1S", 0.9f}, {"env1R", 2.5f}, {"lfo1Rate", 0.08f}, {"lfo1Retrig", 0}, {"lfo2Rate", 0.13f}, {"lfo2Retrig", 0}, {"lfo2Shape", 1}, {"chOn", 1}, {"rvOn", 1}, {"rvMix", 0.45f}, {"rvSize", 0.85f},
            MM(1, msLfo1, mdAPos, 0.3), MM(2, msLfo2, mdBPos, 0.3), MM(3, msMacro1, mdAPos, 0.4), MM(4, msMacro2, mdRvMix, 0.5)}},
        {"Choir Drift", "Pad", {{"ampLevel", 1.0f}, {"aTable", 3}, {"aPos", 0.1f}, {"aUni", 5}, {"aDetune", 0.3f}, {"aWidth", 1}, {"bOn", 1}, {"bTable", 3}, {"bPos", 0.6f}, {"bOct", 1}, {"bUni", 3}, {"bLevel", 0.35f}, {"fltOn", 0},
            {"env1A", 0.6f}, {"env1S", 0.9f}, {"env1R", 1.4f}, {"lfo1Rate", 0.1f}, {"lfo1Retrig", 0}, {"lfo1Shape", 6}, {"chOn", 1}, {"chMix", 0.5f}, {"rvOn", 1}, {"rvMix", 0.45f}, {"rvSize", 0.8f},
            MM(1, msLfo1, mdAPos, 0.4), MM(2, msMacro1, mdAPos, 0.6), MM(3, msMacro2, mdRvMix, 0.5), MM(4, msModWheel, mdBPos, 0.4)}},
        {"Gate Pad", "Pad", {{"aPos", 0.667f}, {"aUni", 6}, {"aDetune", 0.4f}, {"bOn", 1}, {"bTable", 2}, {"bPos", 0.4f}, {"bUni", 3}, {"bLevel", 0.5f}, {"fltCutoff", 4000}, {"env1A", 0.05f}, {"env1S", 1}, {"env1R", 0.6f},
            {"lfo1Shape", 4}, {"lfo1Sync", 1}, {"lfo1Div", 13}, {"lfo1Retrig", 0}, {"lfo2Rate", 0.1f}, {"lfo2Retrig", 0}, FX_SPACE(0.25, 0.35), {"dlDiv", 11},
            MM(1, msLfo1, mdAmpLevel, 0.5), MM(2, msLfo2, mdBPos, 0.3), MM(3, msMacro1, mdCutoff, 0.25), MM(4, msMacro2, mdRvMix, 0.5)}},
        {"PWM Strings", "Pad", {{"aTable", 1}, {"aPos", 0.3f}, {"aUni", 4}, {"aDetune", 0.25f}, {"bOn", 1}, {"bTable", 1}, {"bPos", 0.6f}, {"bOct", -1}, {"bUni", 2}, {"bLevel", 0.5f}, {"fltType", 0}, {"fltCutoff", 2800},
            {"env1A", 0.35f}, {"env1S", 0.9f}, {"env1R", 0.9f}, {"lfo1Rate", 0.6f}, {"lfo1Shape", 1}, {"lfo2Rate", 0.43f}, {"lfo2Shape", 1}, {"chOn", 1}, {"rvOn", 1}, {"rvMix", 0.3f},
            MM(1, msLfo1, mdAPos, 0.25), MM(2, msLfo2, mdBPos, 0.25), MM(3, msMacro1, mdCutoff, 0.3), MM(4, msMacro2, mdRvMix, 0.5)}},
        {"Dark Drone", "Pad", {{"aTable", 2}, {"aPos", 0.2f}, {"aOct", -1}, {"aUni", 3}, {"aDetune", 0.2f}, {"bOn", 1}, {"bTable", 5}, {"bPos", 0.2f}, {"bOct", -2}, {"bLevel", 0.6f}, {"fltCutoff", 900}, {"fltRes", 0.35f},
            {"env1A", 2.0f}, {"env1S", 1}, {"env1R", 3.0f}, {"lfo1Rate", 0.05f}, {"lfo1Retrig", 0}, {"lfo2Rate", 0.07f}, {"lfo2Retrig", 0}, {"lfo2Shape", 6}, {"rvOn", 1}, {"rvMix", 0.5f}, {"rvSize", 0.95f}, {"dlOn", 1}, {"dlMix", 0.2f},
            MM(1, msLfo1, mdAPos, 0.4), MM(2, msLfo2, mdCutoff, 0.15), MM(3, msLfo2, mdBPos, 0.3), MM(4, msMacro1, mdCutoff, 0.3), MM(5, msMacro2, mdBWarp, 0.5)}},
        // ---- keys ----
        {"FM Keys", "Keys", {{"aPos", 0.0f}, {"aWarpMode", 3}, {"aWarp", 0.3f}, {"bOn", 1}, {"bPos", 0.0f}, {"bOct", 1}, {"bLevel", 0.0f}, {"fltOn", 0}, {"env1A", 0.001f}, {"env1D", 1.2f}, {"env1S", 0.2f}, {"env1R", 0.4f},
            {"env2A", 0.001f}, {"env2D", 0.5f}, {"env2S", 0.1f}, {"chOn", 1}, {"rvOn", 1}, {"rvMix", 0.22f},
            MM(1, msEnv2, mdAWarp, 0.3), MM(2, msVelocity, mdAWarp, 0.2), MM(3, msMacro1, mdAWarp, 0.4), MM(4, msMacro2, mdRvMix, 0.5)}},
        {"Bell Tower", "Keys", {{"aTable", 4}, {"aPos", 0.5f}, {"bOn", 1}, {"bTable", 4}, {"bPos", 0.2f}, {"bOct", 1}, {"bFine", 6}, {"bLevel", 0.35f}, {"fltOn", 0}, {"env1A", 0.001f}, {"env1D", 2.2f}, {"env1S", 0}, {"env1R", 1.6f},
            {"env2A", 0.001f}, {"env2D", 1.0f}, {"env2S", 0}, {"dlOn", 1}, {"dlMix", 0.2f}, {"rvOn", 1}, {"rvMix", 0.4f}, {"rvSize", 0.8f},
            MM(1, msEnv2, mdAPos, 0.35), MM(2, msVelocity, mdAPos, 0.15), MM(3, msMacro1, mdAPos, 0.4), MM(4, msMacro2, mdRvMix, 0.5)}},
        {"Vapor Keys", "Keys", {{"ampLevel", 1.0f}, {"aPos", 0.3f}, {"aUni", 2}, {"aDetune", 0.15f}, {"bOn", 1}, {"bPos", 0.1f}, {"bOct", 1}, {"bLevel", 0.3f}, {"fltType", 0}, {"fltCutoff", 3500}, {"env1A", 0.004f}, {"env1D", 0.9f}, {"env1S", 0.4f}, {"env1R", 0.5f},
            {"lfo1Rate", 4.5f}, {"chOn", 1}, {"chMix", 0.6f}, {"dlOn", 1}, {"dlMix", 0.25f}, {"rvOn", 1}, {"rvMix", 0.3f},
            MM(1, msLfo1, mdAmpPan, 0.25), MM(2, msVelocity, mdCutoff, 0.15), MM(3, msMacro1, mdAPos, 0.5), MM(4, msMacro2, mdRvMix, 0.5)}},
        // ---- fx ----
        {"Noise Riser", "FX", {{"aOn", 0}, {"noiseOn", 1}, {"noiseLevel", 0.9f}, {"noiseColor", 0.6f}, {"fltType", 3}, {"fltCutoff", 200}, {"fltRes", 0.45f}, {"env1A", 0.3f}, {"env1S", 1}, {"env1R", 0.3f},
            {"env2A", 6.0f}, {"env2D", 0.5f}, {"env2S", 1}, {"rvOn", 1}, {"rvMix", 0.35f}, {"dlOn", 1}, {"dlMix", 0.2f}, MM(1, msEnv2, mdCutoff, 0.6), MM(2, msEnv2, mdAmpLevel, 0.2), MM(3, msMacro1, mdCutoff, 0.4), MM(4, msMacro2, mdRes, 0.4)}},
        {"Downlifter", "FX", {{"aTable", 5}, {"aPos", 0.9f}, {"aUni", 4}, {"aDetune", 0.6f}, {"noiseOn", 1}, {"noiseLevel", 0.6f}, {"fltCutoff", 12000}, {"fltRes", 0.3f}, {"env1A", 0.002f}, {"env1D", 4.0f}, {"env1S", 0}, {"env1R", 2.0f},
            {"env2A", 0.001f}, {"env2D", 3.5f}, {"env2S", 0}, {"rvOn", 1}, {"rvMix", 0.45f}, {"rvSize", 0.9f}, MM(1, msEnv2, mdAPitch, 0.5), MM(2, msEnv2, mdCutoff, 0.3), MM(3, msEnv2, mdAPos, -0.5), {"fltCutoff", 1500}}},
        {"Laser Zap", "FX", {{"ampLevel", 1.0f}, {"aLevel", 1.0f}, {"aUni", 3}, {"aDetune", 0.3f}, {"aPos", 0.667f}, {"aWarpMode", 2}, {"aWarp", 0.4f}, {"fltOn", 0}, {"env1A", 0.001f}, {"env1D", 0.6f}, {"env1S", 0}, {"env1R", 0.3f}, {"env2A", 0.001f}, {"env2D", 0.22f}, {"env2S", 0},
            {"dlOn", 1}, {"dlMix", 0.4f}, {"dlFeedback", 0.6f}, {"rvOn", 1}, {"rvMix", 0.2f}, MM(1, msEnv2, mdAPitch, 0.7), MM(2, msEnv2, mdAWarp, 0.4), MM(3, msMacro1, mdAWarp, 0.5)}},
        {"Formant Sweep", "FX", {{"ampLevel", 1.0f}, {"aTable", 3}, {"aPos", 0}, {"aUni", 6}, {"aDetune", 0.5f}, {"bOn", 1}, {"bTable", 5}, {"bPos", 0}, {"bUni", 3}, {"bLevel", 0.4f}, {"fltOn", 0}, {"env1A", 0.2f}, {"env1S", 1}, {"env1R", 1.0f},
            {"lfo1Sync", 1}, {"lfo1Div", 2}, {"lfo1Shape", 2}, {"lfo1Retrig", 1}, FX_SPACE(0.25, 0.4), MM(1, msLfo1, mdAPos, 0.5), MM(2, msLfo1, mdBPos, 0.5), MM(3, msMacro1, mdLfo1Rate, 0.3), MM(4, msMacro2, mdRvMix, 0.5),
            {"aPos", 0.5f}, {"bPos", 0.5f}}},
    };
    return p;
}

// Appends a 16-step grid to a patch. One token per step: "." rest, "1".."8" rung, "_" tie, "!" after a rung for an accent.
inline void addPattern(Patch& patch, const char* spec) {
    int step = 0;
    for (const char* c = spec; *c && step < kArpSteps; ++c) {
        if (*c == ' ') continue;
        int rung = 0; bool tie = false, accent = false;
        if (*c == '_') tie = true; else if (*c >= '1' && *c <= '8') rung = *c - '0';
        if (c[1] == '!') { accent = true; ++c; }
        patch.values.push_back({paramDef(stepParam(step, tNote)).id.c_str(), (float) rung});
        patch.values.push_back({paramDef(stepParam(step, tAccent)).id.c_str(), accent ? 1.0f : 0.0f});
        patch.values.push_back({paramDef(stepParam(step, tTie)).id.c_str(), tie ? 1.0f : 0.0f});
        ++step;
    }
}

inline std::vector<Patch> buildPatches() {
    std::vector<Patch> all = basePatches();
    auto add = [&](Patch p, const char* grid) { addPattern(p, grid); all.push_back(std::move(p)); };
    add({"Roller", "Pattern", {{"arpOn", 1}, {"arpMode", amPattern}, {"arpRate", 3}, {"arpGate", 0.55f}, {"aPos", 0.667f}, {"aUni", 5}, {"aDetune", 0.35f}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", 1}, {"bUni", 3}, {"bLevel", 0.4f},
        {"fltCutoff", 420}, {"fltRes", 0.2f}, {"env1A", 0.001f}, {"env1D", 0.35f}, {"env1S", 0.25f}, {"env1R", 0.25f}, {"env2A", 0.001f}, {"env2D", 0.2f}, {"env2S", 0}, FX_SPACE(0.28, 0.3), {"dlDiv", 11}, {"ampLevel", 1.0f},
        MM(1, msEnv2, mdCutoff, 0.5), MM(2, msVelocity, mdCutoff, 0.18), MM(3, msMacro1, mdCutoff, 0.3), MM(4, msMacro2, mdRvMix, 0.5)}},
        "1! 3 2 3  1! 4 2 4  1! 3 2 3  2! 5 3 4");
    add({"Sky Climber", "Pattern", {{"arpOn", 1}, {"arpMode", amPattern}, {"arpRate", 3}, {"arpGate", 0.5f}, {"arpRise", 4}, {"aPos", 0.667f}, {"aUni", 7}, {"aDetune", 0.4f}, {"bOn", 1}, {"bTable", 4}, {"bPos", 0.2f}, {"bOct", 1}, {"bLevel", 0.35f},
        {"fltCutoff", 900}, {"fltRes", 0.15f}, {"env1A", 0.001f}, {"env1D", 0.3f}, {"env1S", 0.3f}, {"env1R", 0.3f}, {"env2A", 0.001f}, {"env2D", 0.22f}, {"env2S", 0}, FX_SPACE(0.3, 0.35), {"dlDiv", 11}, {"ampLevel", 1.0f},
        MM(1, msEnv2, mdCutoff, 0.45), MM(2, msVelocity, mdCutoff, 0.2), MM(3, msMacro1, mdCutoff, 0.3), MM(4, msMacro2, mdRvMix, 0.5)}},
        "1! 2 3 2  1! 3 4 3  2! 3 4 3  2! 4 5 4");
    add({"Anthem Line", "Pattern", {{"arpOn", 1}, {"arpMode", amPattern}, {"arpRate", 3}, {"arpGate", 0.9f}, {"aPos", 0.667f}, {"aUni", 7}, {"aDetune", 0.45f}, {"aBlend", 0.6f}, {"bOn", 1}, {"bPos", 0.667f}, {"bOct", 1}, {"bUni", 5}, {"bLevel", 0.5f},
        {"fltCutoff", 7000}, {"env1A", 0.004f}, {"env1S", 0.85f}, {"env1R", 0.3f}, FX_SPACE(0.25, 0.3), {"dlDiv", 11},
        MM(1, msVelocity, mdCutoff, 0.15), MM(2, msMacro1, mdCutoff, -0.4), MM(3, msMacro2, mdRvMix, 0.5)}},
        "3! _ .  4 _ .  3 _  5! _ .  4 _ .  3 _");
    add({"Acid Runner", "Pattern", {{"arpOn", 1}, {"arpMode", amPattern}, {"arpRate", 3}, {"arpGate", 0.7f}, {"aPos", 0.667f}, {"aOct", -1}, {"voiceMode", 2}, {"glide", 0.05f}, {"fltCutoff", 200}, {"fltRes", 0.78f}, {"fltDrive", 0.35f},
        {"env1A", 0.001f}, {"env1D", 0.3f}, {"env1S", 0.6f}, {"env1R", 0.06f}, {"env2A", 0.001f}, {"env2D", 0.18f}, {"env2S", 0}, {"distOn", 1}, {"distDrive", 0.4f}, {"dlOn", 1}, {"dlMix", 0.15f}, {"dlDiv", 11},
        MM(1, msEnv2, mdCutoff, 0.4), MM(2, msVelocity, mdCutoff, 0.3), MM(3, msMacro1, mdCutoff, 0.4), MM(4, msMacro2, mdRes, -0.5)}},
        "1! 1 2 _  1 . 3! 1  1 2! _ 1  . 1 4! 2");
    add({"Trance Gate", "Pattern", {{"arpOn", 1}, {"arpMode", amChord}, {"arpRate", 3}, {"arpGate", 0.6f}, {"aPos", 0.667f}, {"aUni", 6}, {"aDetune", 0.4f}, {"bOn", 1}, {"bTable", 2}, {"bPos", 0.4f}, {"bUni", 3}, {"bLevel", 0.5f},
        {"fltCutoff", 5000}, {"env1A", 0.003f}, {"env1S", 1}, {"env1R", 0.12f}, {"lfo1Rate", 0.1f}, {"lfo1Retrig", 0}, FX_SPACE(0.25, 0.35), {"dlDiv", 11},
        MM(1, msLfo1, mdBPos, 0.3), MM(2, msMacro1, mdCutoff, -0.4), MM(3, msMacro2, mdRvMix, 0.5)}},
        "1! . 1 1  1! . 1 1  1! . 1 1  1! . 1 .");
    add({"Offbeat Pump", "Pattern", {{"arpOn", 1}, {"arpMode", amPattern}, {"arpRate", 3}, {"arpGate", 0.8f}, {"aPos", 0.667f}, {"aOct", -1}, {"subOn", 1}, {"subOct", -1}, {"subLevel", 0.75f}, {"voiceMode", 1}, {"fltCutoff", 170}, {"fltRes", 0.18f}, {"fltDrive", 0.2f},
        {"env1A", 0.001f}, {"env1D", 0.25f}, {"env1S", 0.3f}, {"env1R", 0.06f}, {"env2A", 0.001f}, {"env2D", 0.15f}, {"env2S", 0},
        MM(1, msEnv2, mdCutoff, 0.4), MM(2, msMacro1, mdCutoff, 0.3), MM(3, msMacro2, mdDrive, 0.6)}},
        ". . 1! .  . . 1! .  . . 1! .  . . 1! 1");
    for (const auto& sp : shortPatches()) all.push_back(expandShortPatch<Patch>(sp));
    return all;
}

inline const std::vector<Patch>& factoryPatches();
inline bool patchHasPattern(int index) {
    for (const auto& kv : factoryPatches()[(size_t) index].values) if (std::string(kv.first) == "arpOn" && kv.second > 0.5f) return true;
    return false;
}
inline const std::vector<Patch>& factoryPatches() { static const std::vector<Patch> p = buildPatches(); return p; }

#undef MM
#undef FX_SPACE

inline const std::vector<float>& patchMasterLevels() {
    static const std::vector<float> v = {
#include "PresetLevels.inc"
    };
    return v;
}

// Fill a raw parameter array with a factory patch.
inline void applyPatch(int index, float* params) {
    const auto& all = factoryPatches();
    index = std::clamp(index, 0, (int) all.size() - 1);
    for (int i = 0; i < kNumParams; ++i) params[i] = paramDef(i).def;
    for (const auto& kv : all[(size_t) index].values) {
        const int id = findParam(kv.first);
        if (id >= 0) params[id] = std::clamp(kv.second, paramDef(id).min, paramDef(id).max);
    }
    const auto& lv = patchMasterLevels();
    if ((size_t) index < lv.size()) params[pMaster] = lv[(size_t) index];
}

} // namespace tenet
