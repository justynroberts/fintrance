#include "PluginEditor.h"

using namespace tenet;
using ui::Role;

TenetEditor::TenetEditor(TenetProcessor& p) : juce::AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&look);
    look.setNight(proc.uiTheme.load() == 0);
    addAndMakeVisible(content);
    build();
    layout();
    applyTheme();
    setResizable(true, true);
    setResizeLimits(kW * 7 / 10, kH * 7 / 10, kW * 2, kH * 2);
    getConstrainer()->setFixedAspectRatio((double) kW / (double) kH);
    setSize(kW, kH);
    timerCallback(); // first paint shows real state
    startTimerHz(30);
}

TenetEditor::~TenetEditor() {
    stopTimer();
    if (full != nullptr) {
        if (juce::Desktop::getInstance().getKioskModeComponent() == full.get()) juce::Desktop::getInstance().setKioskModeComponent(nullptr);
        full->removeChildComponent(&content);
        full->setLookAndFeel(nullptr);
        full.reset();
    }
    owned.clear();
    setLookAndFeel(nullptr);
}

void TenetEditor::build() {
    // ---- header ----
    brand = add<ui::Brand>(); brand->onClick = [this] { showAbout(); };
    fullButton = add<ui::IconButton>(BinaryData::fullscreen_svg, BinaryData::fullscreen_svgSize, "Full screen (Esc to leave)");
    fullButton->onClick = [this] { setFullScreen(!isFullScreen()); };
    patchPrev = add<ui::IconButton>(BinaryData::arrowleft_svg, BinaryData::arrowleft_svgSize, "Previous patch");
    patchNext = add<ui::IconButton>(BinaryData::arrowright_svg, BinaryData::arrowright_svgSize, "Next patch");
    patchSave = add<ui::IconButton>(BinaryData::save_svg, BinaryData::save_svgSize, "Save patch");
    patchPrev->onClick = [this] { proc.stepPatch(-1); };
    patchNext->onClick = [this] { proc.stepPatch(1); };
    patchSave->onClick = [this] { savePatchDialog(); };
    themeTabs = add<ui::Tabs>(juce::StringArray{"Night", "Day"}, "Theme");
    themeTabs->setCurrent(proc.uiTheme.load(), false);
    themeTabs->onChange = [this](int i) { proc.uiTheme.store(i); look.setNight(i == 0); applyTheme(); };

    // ---- sources ----
    for (int o = 0; o < kNumOscs; ++o) {
        const Role r = o == 0 ? Role::A : Role::B;
        const int d = o == 0 ? mdAPitch : mdBPitch;
        OscUi& u = osc[o];
        u.on = add<ui::Switch>(proc, oscParam(o, oOn), o == 0 ? "Osc A" : "Osc B", true);
        u.prev = add<ui::IconButton>(BinaryData::arrowleft_svg, BinaryData::arrowleft_svgSize, "Previous wavetable");
        u.next = add<ui::IconButton>(BinaryData::arrowright_svg, BinaryData::arrowright_svgSize, "Next wavetable");
        u.import = add<ui::IconButton>(BinaryData::folder_svg, BinaryData::folder_svgSize, "Import a wavetable");
        u.prev->onClick = [this, o] { proc.stepTable(o, -1); };
        u.next->onClick = [this, o] { proc.stepTable(o, 1); };
        u.import->onClick = [this, o] { importTable(o); };
        u.warpMode = add<ui::Choice>(proc, oscParam(o, oWarpMode));
        u.view = add<ui::RibbonView>(proc, o);
        u.k[0] = bar(oscParam(o, oPos), "Position", r, d + 1); u.k[1] = bar(oscParam(o, oWarp), "Warp", r, d + 2);
        u.k[2] = bar(oscParam(o, oLevel), "Level", r, d + 3);  u.k[3] = bar(oscParam(o, oPan), "Pan", r, d + 4);
        u.k[4] = bar(oscParam(o, oOct), "Octave", r);          u.k[5] = bar(oscParam(o, oSemi), "Semi", r);
        u.k[6] = bar(oscParam(o, oFine), "Fine", r);           u.k[7] = bar(oscParam(o, oUni), "Unison", r);
        u.k[8] = bar(oscParam(o, oDetune), "Detune", r, d + 5); u.k[9] = bar(oscParam(o, oBlend), "Blend", r, d + 6);
        u.k[10] = bar(oscParam(o, oWidth), "Width", r);        u.k[11] = bar(oscParam(o, oPhaseRand), "Phase", r);
    }
    subOn = add<ui::Switch>(proc, pSubOn, "Sub", true); subShape = add<ui::Choice>(proc, pSubShape);
    mixK[0] = bar(pSubOct, "Octave", Role::Text, 0, 54, 44); mixK[1] = bar(pSubLevel, "Level", Role::Text, mdSubLevel, 54, 44);
    noiseOn = add<ui::Switch>(proc, pNoiseOn, "Noise", true);
    mixK[2] = bar(pNoiseColor, "Colour", Role::Text, 0, 54, 44); mixK[3] = bar(pNoiseLevel, "Level", Role::Text, mdNoiseLevel, 54, 44);
    voiceMode = add<ui::Choice>(proc, pVoiceMode);
    mixK[4] = bar(pGlide, "Glide", Role::Text, 0, 54, 50); mixK[5] = bar(pBendRange, "Bend", Role::Text, 0, 54, 50);
    mixK[6] = bar(pAmpLevel, "Amp", Role::Text, mdAmpLevel, 54, 50); mixK[7] = bar(pAmpPan, "Pan", Role::Text, mdAmpPan, 54, 50);
    for (int m = 0; m < kNumMacros; ++m) macro[m] = bar(pMacroBase + m, "Macro " + juce::String(m + 1), Role::Mod, 0, 60, 44);

    // ---- pattern ----
    arpOn = add<ui::Switch>(proc, pArpOn, "Pattern", true); arpLatch = add<ui::Switch>(proc, pArpLatch, "Latch");
    arpMode = add<ui::Choice>(proc, pArpMode); arpRate = add<ui::Choice>(proc, pArpRate); arpStyle = add<ui::Choice>(proc, pArpStyle);
    keepPattern = add<ui::Switch>("Keep pattern", "On: a new sound plays the pattern you have running. Off: patches bring their own pattern.");
    keepPattern->setToggleState(proc.keepPattern.load(), juce::dontSendNotification);
    keepPattern->onClick = [this] { proc.keepPattern.store(keepPattern->getToggleState()); };
    patternPrev = add<ui::IconButton>(BinaryData::arrowleft_svg, BinaryData::arrowleft_svgSize, "Previous pattern");
    patternNext = add<ui::IconButton>(BinaryData::arrowright_svg, BinaryData::arrowright_svgSize, "Next pattern");
    patternPrev->onClick = [this] { proc.stepPattern(-1); };
    patternNext->onClick = [this] { proc.stepPattern(1); };
    generate = add<ui::IconButton>(BinaryData::shuffle_svg, BinaryData::shuffle_svgSize, "Write a new pattern in this style", "New pattern");
    generate->onClick = [this] { newPattern(); };
    arpK[0] = bar(pArpGate, "Gate", Role::Mod, 0, 50, 40);  arpK[1] = bar(pArpSwing, "Swing", Role::Mod, 0, 50, 40);
    arpK[2] = bar(pArpOct, "Octaves", Role::Mod, 0, 56, 34); arpK[3] = bar(pArpLen, "Length", Role::Mod, 0, 50, 40);
    arpK[4] = bar(pArpRise, "Rise", Role::Mod, 0, 50, 40);
    grid = add<ui::StepGrid>(proc);
    patternSeed = (uint32_t) juce::Time::getMillisecondCounter() | 1u;

    // ---- shaping ----
    fltOn = add<ui::Switch>(proc, pFltOn, "Filter", true); fltType = add<ui::Choice>(proc, pFltType); fltView = add<ui::FilterView>(proc);
    fltK[0] = bar(pFltCutoff, "Cutoff", Role::Text, mdCutoff, 76, 60); fltK[1] = bar(pFltRes, "Resonance", Role::Text, mdRes, 76, 60);
    fltK[2] = bar(pFltDrive, "Drive", Role::Text, mdDrive, 76, 60);    fltK[3] = bar(pFltKey, "Key track", Role::Text, 0, 76, 60);
    envTabs = add<ui::Tabs>(juce::StringArray{"Env 1", "Env 2", "Env 3"}, "Envelope"); envView = add<ui::EnvView>(proc);
    const char* envNames[4] = {"Attack", "Decay", "Sustain", "Release"};
    for (int e = 0; e < kNumEnvs; ++e) for (int i = 0; i < 4; ++i) envK[e][i] = bar(envParam(e, i), envNames[i], Role::Mod, 0, 60, 56);
    envTabs->onChange = [this](int i) { showEnv(i); };
    lfoTabs = add<ui::Tabs>(juce::StringArray{"LFO 1", "LFO 2", "LFO 3", "LFO 4"}, "LFO"); lfoView = add<ui::LfoView>(proc);
    for (int l = 0; l < kNumLfos; ++l) {
        lfo[l].shape = add<ui::Choice>(proc, lfoParam(l, lShape)); lfo[l].rate = bar(lfoParam(l, lRate), "Rate", Role::Mod, mdLfo1Rate + l, 60, 56);
        lfo[l].sync = add<ui::Switch>(proc, lfoParam(l, lSync), "Sync"); lfo[l].div = add<ui::Choice>(proc, lfoParam(l, lDiv));
        lfo[l].retrig = add<ui::Switch>(proc, lfoParam(l, lRetrig), "Retrigger");
    }
    lfoTabs->onChange = [this](int i) { showLfo(i); };
    distOn = add<ui::Switch>(proc, pDistOn, "Distortion", true); fxK[0] = bar(pDistDrive, "Drive", Role::Text, mdDistDrive); fxK[1] = bar(pDistMix, "Mix");
    chOn = add<ui::Switch>(proc, pChOn, "Chorus", true); fxK[2] = bar(pChRate, "Rate"); fxK[3] = bar(pChDepth, "Depth"); fxK[4] = bar(pChMix, "Mix", Role::Text, mdChMix);

    // ---- routing ----
    for (int s = 0; s < kNumSlots; ++s) {
        slot[s].src = add<ui::Choice>(proc, slotParam(s, sSrc)); slot[s].dst = add<ui::Choice>(proc, slotParam(s, sDst)); slot[s].amt = add<ui::AmountBar>(proc, slotParam(s, sAmt));
    }
    dlOn = add<ui::Switch>(proc, pDlOn, "Delay", true); dlSync = add<ui::Switch>(proc, pDlSync, "Sync"); dlPing = add<ui::Switch>(proc, pDlPing, "Ping-pong"); dlDiv = add<ui::Choice>(proc, pDlDiv);
    dlTime = bar(pDlTime, "Time"); fxK[5] = bar(pDlFeedback, "Feedback", Role::Text, mdDlFeedback); fxK[6] = bar(pDlTone, "Tone"); fxK[7] = bar(pDlMix, "Mix", Role::Text, mdDlMix);
    rvOn = add<ui::Switch>(proc, pRvOn, "Reverb", true); fxK[8] = bar(pRvSize, "Size"); fxK[9] = bar(pRvDamp, "Damping"); fxK[10] = bar(pRvMix, "Mix", Role::Text, mdRvMix);
    scope = add<ui::ScopeView>(proc); master = bar(pMaster, "Master", Role::Text, 0, 60, 60);
    showEnv(0); showLfo(0);
}

void TenetEditor::showEnv(int index) {
    envView->env = index;
    for (int e = 0; e < kNumEnvs; ++e) for (auto* k : envK[e]) k->setVisible(e == index);
}
void TenetEditor::showLfo(int index) {
    lfoView->lfo = index;
    for (int l = 0; l < kNumLfos; ++l) { const bool v = l == index; lfo[l].shape->setVisible(v); lfo[l].rate->setVisible(v); lfo[l].sync->setVisible(v); lfo[l].div->setVisible(v); lfo[l].retrig->setVisible(v); }
}

void TenetEditor::newPattern() {
    // each press writes the next grid in the chosen style; Gated wants whole chords, the rest want pitched steps
    const int style = (int) proc.raw(pArpStyle)->load();
    ArpStep steps[kArpSteps];
    generatePattern(style, ++patternSeed, steps);
    for (int t = 0; t < kArpSteps; ++t) {
        proc.setParam(stepParam(t, tNote), (float) steps[t].rung);
        proc.setParam(stepParam(t, tAccent), steps[t].accent ? 1.0f : 0.0f);
        proc.setParam(stepParam(t, tTie), steps[t].tie ? 1.0f : 0.0f);
    }
    proc.setParam(pArpMode, (float) (arpStyleIsChord(style) ? amChord : amPattern));
    if (proc.raw(pArpOn)->load() < 0.5f) proc.setParam(pArpOn, 1.0f);
}

void TenetEditor::layout() {
    rules.clear(); captions.clear();
    const int RH = 15, B1 = kB1, B2 = kB2, B3 = kB3, B4 = kB4;
    auto rows = [&](std::initializer_list<ui::Bar*> list, int x, int y, int w, int pitch = 15) { int i = 0; for (auto* b : list) b->setBounds(x, y + (i++) * pitch, w, RH); };
    // header: name | patch | full screen, theme
    brand->setBounds(16, 4, 126, 36); fullButton->setBounds(1030, 11, 22, 22);
    patchPrev->setBounds(150, 11, 22, 22); patchNext->setBounds(172, 11, 22, 22);
    patchNameArea = {204, 4, 330, 36}; patchSave->setBounds(538, 11, 22, 22);
    themeTabs->setBounds(1064, 10, 100, 24);
    for (int y : {B1, B2, B3, B4}) rules.push_back({0, y, kW, 1});

    // ---- sources ----
    for (int o = 0; o < kNumOscs; ++o) {
        OscUi& u = osc[o]; const int x = o * 410 + 16, w = 378;
        u.on->setBounds(x, B1 + 8, 76, 20);
        u.prev->setBounds(x + 78, B1 + 8, 22, 20); u.next->setBounds(x + 100, B1 + 8, 22, 20);
        u.nameArea = {x + 128, B1 + 8, 128, 20}; u.import->setBounds(x + 256, B1 + 8, 22, 20);
        u.warpMode->setBounds(x + w - 78, B1 + 8, 78, 20);
        u.view->setBounds(x, B1 + 34, w, 76);
        rows({u.k[0], u.k[1], u.k[2], u.k[3], u.k[4], u.k[5]}, x, B1 + 114, 181);
        rows({u.k[6], u.k[7], u.k[8], u.k[9], u.k[10], u.k[11]}, x + 197, B1 + 114, 181);
        rules.push_back({(o + 1) * 410, B1, 1, B2 - B1});
    }
    const int ex = 836, ew = 156, vx = 1008;
    subOn->setBounds(ex, B1 + 8, 60, 20); subShape->setBounds(ex + 66, B1 + 8, 90, 20);
    rows({mixK[0], mixK[1]}, ex, B1 + 34, ew);
    noiseOn->setBounds(ex, B1 + 74, 80, 20);
    rows({mixK[2], mixK[3]}, ex, B1 + 100, ew);
    caption("Voice", {vx, B1 + 8, 60, 20}, true); voiceMode->setBounds(vx + 66, B1 + 8, 90, 20);
    rows({mixK[4], mixK[5], mixK[6], mixK[7]}, vx, B1 + 34, ew);
    caption("Macros", {vx, B1 + 104, 80, 20}, true);
    rows({macro[0], macro[1], macro[2], macro[3]}, vx, B1 + 128, ew);

    // ---- pattern ----
    arpOn->setBounds(16, B2 + 8, 90, 20); arpLatch->setBounds(112, B2 + 8, 66, 20); keepPattern->setBounds(192, B2 + 8, 112, 20);
    patternPrev->setBounds(12, B2 + 34, 22, 20); patternNext->setBounds(34, B2 + 34, 22, 20); patternNameArea = {64, B2 + 34, 240, 20};
    caption("Mode", {16, B2 + 62, 56, 20}); arpMode->setBounds(76, B2 + 62, 96, 20);
    caption("Rate", {186, B2 + 62, 40, 20}); arpRate->setBounds(226, B2 + 62, 74, 20);
    caption("Style", {16, B2 + 88, 56, 20}); arpStyle->setBounds(76, B2 + 88, 96, 20);
    generate->setBounds(186, B2 + 87, 114, 22);
    rows({arpK[0], arpK[2], arpK[4]}, 16, B2 + 118, 134, 18);
    rows({arpK[1], arpK[3]}, 166, B2 + 118, 134, 18);
    grid->setBounds(324, B2 + 6, kW - 324 - 16, 170);

    // ---- shaping ----
    fltOn->setBounds(16, B3 + 8, 80, 20); fltType->setBounds(16 + 298 - 78, B3 + 8, 78, 20);
    fltView->setBounds(16, B3 + 32, 298, 50);
    rows({fltK[0], fltK[1], fltK[2], fltK[3]}, 16, B3 + 86, 298);
    rules.push_back({330, B3, 1, B4 - B3});
    envTabs->setBounds(346, B3 + 6, 186, 22); envView->setBounds(346, B3 + 32, 248, 50);
    for (int e = 0; e < kNumEnvs; ++e) rows({envK[e][0], envK[e][1], envK[e][2], envK[e][3]}, 346, B3 + 86, 248);
    rules.push_back({610, B3, 1, B4 - B3});
    lfoTabs->setBounds(626, B3 + 6, 248, 22); lfoView->setBounds(626, B3 + 32, 248, 50);
    caption("Shape", {626, B3 + 86, 56, 20});
    for (int l = 0; l < kNumLfos; ++l) {
        lfo[l].shape->setBounds(686, B3 + 86, 84, 20); lfo[l].retrig->setBounds(784, B3 + 86, 90, 20);
        lfo[l].rate->setBounds(626, B3 + 109, 248, RH);
        lfo[l].sync->setBounds(626, B3 + 126, 56, 20); lfo[l].div->setBounds(686, B3 + 126, 84, 20);
    }
    rules.push_back({890, B3, 1, B4 - B3});
    distOn->setBounds(906, B3 + 8, 120, 20); rows({fxK[0], fxK[1]}, 906, B3 + 32, 258);
    chOn->setBounds(906, B3 + 72, 120, 20); rows({fxK[2], fxK[3], fxK[4]}, 906, B3 + 96, 258);

    // ---- routing ----
    caption("Matrix", {16, B4 + 6, 80, 20}, true);
    for (int s = 0; s < kNumSlots; ++s) {
        const int cx = 16 + (s / 8) * 310, y = B4 + 30 + (s % 8) * 18;
        slot[s].src->setBounds(cx + 22, y, 86, 17); slot[s].dst->setBounds(cx + 114, y, 92, 17); slot[s].amt->setBounds(cx + 214, y, 84, 17);
    }
    rules.push_back({640, B4, 1, kH - B4});
    dlOn->setBounds(656, B4 + 8, 70, 20); dlSync->setBounds(742, B4 + 8, 54, 20); dlPing->setBounds(806, B4 + 8, 88, 20);
    caption("Time", {656, B4 + 32, 60, 18}); dlDiv->setBounds(722, B4 + 31, 84, 18); dlTime->setBounds(656, B4 + 33, 238, RH);
    rows({fxK[5], fxK[6], fxK[7]}, 656, B4 + 52, 238);
    rules.push_back({910, B4, 1, 104});
    rvOn->setBounds(926, B4 + 8, 90, 20); rows({fxK[8], fxK[9], fxK[10]}, 926, B4 + 34, 238);
    rules.push_back({640, B4 + 104, kW - 640, 1});
    caption("Output", {656, B4 + 112, 80, 20}, true); master->setBounds(926, B4 + 115, 238, RH);
    scope->setBounds(656, B4 + 136, 508, 36);
}

void TenetEditor::applyTheme() {
    for (int o = 0; o < kNumOscs; ++o) osc[o].view->themeChanged();
    sendLookAndFeelChange();
    repaint(); content.repaint();
}

void TenetEditor::fitContent(juce::Rectangle<int> area) {
    const float s = juce::jmin((float) area.getWidth() / (float) kW, (float) area.getHeight() / (float) kH);
    content.setBounds(0, 0, kW, kH);
    content.setTransform(juce::AffineTransform::scale(s).translated(((float) area.getWidth() - s * (float) kW) * 0.5f, ((float) area.getHeight() - s * (float) kH) * 0.5f));
}

void TenetEditor::resized() { if (!isFullScreen()) fitContent(getLocalBounds()); }

void TenetEditor::paint(juce::Graphics& g) {
    g.fillAll(look.pal.bg);
    if (!isFullScreen()) return;
    g.setColour(look.pal.muted); g.setFont(look.font(13.5f, 0));
    g.drawText("Tenet is full screen. Click here to bring it back.", getLocalBounds(), juce::Justification::centred, true);
}

void TenetEditor::setFullScreen(bool on) {
    if (on == isFullScreen()) return;
    auto& desktop = juce::Desktop::getInstance();
    if (on) {
        const auto* display = desktop.getDisplays().getDisplayForRect(getScreenBounds());
        if (display == nullptr) return;
        if (full == nullptr) full = std::make_unique<FullScreen>(*this);
        full->setLookAndFeel(&look);
        full->setBounds(display->totalArea);
        full->addAndMakeVisible(content);
        full->addToDesktop(0);
        full->setVisible(true);
        desktop.setKioskModeComponent(full.get(), false); // hides the menu bar and Dock while it is up
        full->resized();
        full->toFront(true);
        full->grabKeyboardFocus();
    } else {
        if (desktop.getKioskModeComponent() == full.get()) desktop.setKioskModeComponent(nullptr);
        addAndMakeVisible(content);
        full->setVisible(false);
        full->removeFromDesktop(); // kept, not deleted: this can be called from one of its own key or button handlers
        fitContent(getLocalBounds());
    }
    repaint();
}

void TenetEditor::showAbout() {
    juce::PopupMenu menu; menu.setLookAndFeel(&look);
    menu.addSectionHeader("Tenet " + juce::String(JucePlugin_VersionString));
    menu.addItem(1, "Made by FintonLabs");
    menu.addItem(2, "Source code");
    menu.addItem(3, "Sampled wavetables: Adventure Kid Waveforms, CC0");
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(brand), [](int r) {
        if (r == 1) juce::URL("https://fintonlabs.com").launchInDefaultBrowser();
        if (r == 2) juce::URL("https://github.com/justynroberts/tenet").launchInDefaultBrowser();
        if (r == 3) juce::URL("https://github.com/KristofferKarlAxelEkstrand/AKWF-FREE").launchInDefaultBrowser();
    });
}

void TenetEditor::showPatternMenu() {
    juce::PopupMenu menu; menu.setLookAndFeel(&look);
    const auto& all = namedPatterns(); const int now = proc.patternIndex();
    juce::StringArray groups; for (const auto& p : all) groups.addIfNotAlreadyThere(p.group);
    for (const auto& grp : groups) {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) all.size(); ++i) if (grp == all[(size_t) i].group) sub.addItem(1 + i, all[(size_t) i].name, true, i == now);
        menu.addSubMenu(grp, sub);
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(content.localAreaToGlobal(patternNameArea)), [this](int r) { if (r > 0) proc.loadPattern(r - 1); });
}

void TenetEditor::showTableMenu(int o) {
    juce::PopupMenu menu; menu.setLookAndFeel(&look);
    const int now = proc.tableIsUser(o) ? -1 : (int) proc.raw(oscParam(o, oTable))->load();
    for (const char* grp : {"Drawn", "Instruments", "Digital", "Analogue"}) {
        juce::PopupMenu sub; bool here = false;
        for (int i = 0; i < (int) tableNames().size(); ++i)
            if (juce::String(tableGroup(i)) == grp) { sub.addItem(1 + i, tableNames()[(size_t) i], true, i == now); here = here || i == now; }
        menu.addSubMenu(grp, sub, true, nullptr, here);
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(content.localAreaToGlobal(osc[o].nameArea)), [this, o](int r) { if (r > 0) proc.selectTable(o, r - 1); });
}

void TenetEditor::paintContent(juce::Graphics& g) {
    const auto& pal = look.pal;
    g.fillAll(pal.bg);
    g.setColour(pal.line); for (const auto& r : rules) g.fillRect(r);
    // patch name, then category and voice count on one line
    juce::String category = "User";
    for (const auto& p : factoryPatches()) if (shownPatch == p.name) category = p.category;
    g.setFont(look.font(13.5f, 2)); g.setColour(pal.text);
    const int nameW = juce::jmin(200, (int) std::ceil(juce::GlyphArrangement::getStringWidth(look.font(13.5f, 2), shownPatch)) + 4);
    g.drawText(shownPatch, patchNameArea.withWidth(nameW), juce::Justification::centredLeft, true);
    g.setFont(look.font(11.5f, 0)); g.setColour(pal.muted);
    g.drawText(category + ", " + juce::String(juce::jmax(0, shownVoices)) + (shownVoices == 1 ? " voice" : " voices"), patchNameArea.withTrimmedLeft(nameW + 12), juce::Justification::centredLeft, false);
    for (int o = 0; o < kNumOscs; ++o) {
        g.setFont(look.font(11.5f, 1)); g.setColour(pal.text);
        g.drawText(osc[o].shownName, osc[o].nameArea, juce::Justification::centredLeft, true);
    }
    g.setFont(look.font(12.5f, 1)); g.setColour(proc.raw(pArpOn)->load() > 0.5f ? pal.text : pal.muted);
    g.drawText(shownPattern, patternNameArea, juce::Justification::centredLeft, true);
    for (const auto& c : captions) {
        g.setFont(look.font(c.heading ? 12.5f : 11.5f, c.heading ? 2 : 0)); g.setColour(c.heading ? pal.text : pal.muted);
        g.drawText(c.text, c.area, juce::Justification::centredLeft, false);
    }
    g.setFont(look.font(11.0f, 0)); g.setColour(pal.muted);
    for (int s = 0; s < kNumSlots; ++s) g.drawText(juce::String(s + 1), 16 + (s / 8) * 310, kB4 + 30 + (s % 8) * 18, 18, 17, juce::Justification::centredLeft, false);
}

void TenetEditor::timerCallback() {
    for (int o = 0; o < kNumOscs; ++o) {
        osc[o].view->tick();
        const juce::String n = proc.tableName(o);
        if (n != osc[o].shownName) { osc[o].shownName = n; content.repaint(osc[o].nameArea); }
    }
    grid->tick(); fltView->tick(); envView->tick(); lfoView->tick(); scope->tick();
    const juce::String name = proc.patchName(); const int voices = proc.engine.dispVoices.load();
    if (name != shownPatch || voices != shownVoices) { shownPatch = name; shownVoices = voices; content.repaint(patchNameArea); }
    const juce::String pat = proc.patternName() + (proc.raw(pArpOn)->load() > 0.5f ? "" : ", off");
    if (pat != shownPattern) { shownPattern = pat; content.repaint(patternNameArea); }
    if (keepPattern->getToggleState() != proc.keepPattern.load()) keepPattern->setToggleState(proc.keepPattern.load(), juce::dontSendNotification);
    // rows show the matrix ranges, so redraw them when a routing changes
    uint32_t h = 2166136261u;
    for (int s = 0; s < kNumSlots; ++s) for (int k = 0; k < 3; ++k) { float v = proc.raw(slotParam(s, k))->load(); uint32_t u; std::memcpy(&u, &v, 4); h = (h ^ u) * 16777619u; }
    if (h != matrixHash) { matrixHash = h; for (auto* b : bars) b->repaint(); }
    for (int l = 0; l < kNumLfos; ++l) { const bool sync = proc.raw(lfoParam(l, lSync))->load() > 0.5f; lfo[l].rate->setEnabled(!sync); lfo[l].div->setEnabled(sync); lfo[l].div->setAlpha(sync ? 1.0f : 0.4f); }
    const bool dsync = proc.raw(pDlSync)->load() > 0.5f;
    if (dlTime->isVisible() == dsync) { dlTime->setVisible(!dsync); dlDiv->setVisible(dsync); content.repaint(656, kB4 + 30, 240, 20); }
    captions.erase(std::remove_if(captions.begin(), captions.end(), [](const Caption& c) { return c.text == "Time"; }), captions.end());
    if (dsync) caption("Time", {656, kB4 + 31, 60, 18});
    // the pitched lanes only matter in Pattern mode; octaves only in the classic modes
    const int mode = (int) proc.raw(pArpMode)->load();
    arpK[2]->setEnabled(mode != amPattern && mode != amChord);
    if (themeTabs->current() != proc.uiTheme.load()) { themeTabs->setCurrent(proc.uiTheme.load(), false); look.setNight(proc.uiTheme.load() == 0); applyTheme(); }
}

void TenetEditor::showPatchMenu() {
    juce::PopupMenu menu;
    const auto& patches = factoryPatches();
    juce::StringArray cats;
    for (const auto& p : patches) cats.addIfNotAlreadyThere(p.category);
    for (const auto& c : cats) {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) patches.size(); ++i) if (c == patches[(size_t) i].category) sub.addItem(1 + i, patches[(size_t) i].name, true, proc.patchName() == patches[(size_t) i].name);
        menu.addSubMenu(c, sub);
    }
    const juce::StringArray user = proc.userPatchNames();
    if (!user.isEmpty()) { juce::PopupMenu sub; for (int i = 0; i < user.size(); ++i) sub.addItem(1000 + i, user[i], true, proc.patchName() == user[i]); menu.addSubMenu("User", sub); }
    menu.addSeparator();
    menu.addItem(5000, "Save patch as");
    menu.addItem(5001, "Show the patch folder");
    menu.setLookAndFeel(&look);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(content.localAreaToGlobal(patchNameArea)), [this, user](int r) {
        if (r >= 1 && r < 1000) proc.setCurrentProgram(r - 1);
        else if (r >= 1000 && r < 5000) proc.loadUserPatch(user[r - 1000]);
        else if (r == 5000) savePatchDialog();
        else if (r == 5001) { auto d = TenetProcessor::userPatchFolder(); d.createDirectory(); d.revealToUser(); }
    });
}

void TenetEditor::savePatchDialog() {
    auto* w = new juce::AlertWindow("Save patch", "Name this patch. It is saved to your Tenet patch folder.", juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel(&look);
    w->addTextEditor("name", proc.patchName(), "Patch name");
    w->addButton("Save patch", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<TenetEditor> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w](int result) {
        if (result == 1 && safe != nullptr) {
            const juce::String err = safe->proc.saveUserPatch(w->getTextEditorContents("name"));
            if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "The patch was not saved", err);
        }
    }), true);
}

void TenetEditor::importTable(int o) {
    chooser = std::make_unique<juce::FileChooser>("Import a wavetable (WAV, 2048 samples per frame)", juce::File(), "*.wav");
    juce::Component::SafePointer<TenetEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, o](const juce::FileChooser& fc) {
        const juce::File f = fc.getResult();
        if (safe == nullptr || !f.existsAsFile()) return;
        const juce::String err = safe->proc.importWavetable(o, f);
        if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "The wavetable was not imported", err + ". Tenet reads mono WAV files at 16, 24 or 32 bit.");
    });
}
