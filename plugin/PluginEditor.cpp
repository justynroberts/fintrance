#include "PluginEditor.h"

using namespace fintrance;
using ui::Role;

FinTranceEditor::FinTranceEditor(FinTranceProcessor& p) : juce::AudioProcessorEditor(&p), proc(p) {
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

FinTranceEditor::~FinTranceEditor() {
    stopTimer();
    owned.clear();
    setLookAndFeel(nullptr);
}

void FinTranceEditor::build() {
    // ---- header ----
    patchPrev = add<ui::IconButton>(BinaryData::chevronleft_svg, BinaryData::chevronleft_svgSize, "Previous patch");
    patchNext = add<ui::IconButton>(BinaryData::chevronright_svg, BinaryData::chevronright_svgSize, "Next patch");
    patchSave = add<ui::IconButton>(BinaryData::devicefloppy_svg, BinaryData::devicefloppy_svgSize, "Save patch");
    patchPrev->onClick = [this] { proc.stepPatch(-1); };
    patchNext->onClick = [this] { proc.stepPatch(1); };
    patchSave->onClick = [this] { savePatchDialog(); };
    for (int m = 0; m < kNumMacros; ++m) macro[m] = knob(pMacroBase + m, "Macro " + juce::String(m + 1), Role::Mod);
    scope = add<ui::ScopeView>(proc);
    themeTabs = add<ui::Tabs>(juce::StringArray{"Night", "Day"}, "Theme");
    themeTabs->setCurrent(proc.uiTheme.load(), false);
    themeTabs->onChange = [this](int i) { proc.uiTheme.store(i); look.setNight(i == 0); applyTheme(); };

    // ---- oscillators ----
    for (int o = 0; o < kNumOscs; ++o) {
        const Role r = o == 0 ? Role::A : Role::B;
        const int d = o == 0 ? mdAPitch : mdBPitch;
        OscUi& u = osc[o];
        u.on = add<ui::Switch>(proc, oscParam(o, oOn), o == 0 ? "Osc A" : "Osc B", true);
        u.prev = add<ui::IconButton>(BinaryData::chevronleft_svg, BinaryData::chevronleft_svgSize, "Previous wavetable");
        u.next = add<ui::IconButton>(BinaryData::chevronright_svg, BinaryData::chevronright_svgSize, "Next wavetable");
        u.import = add<ui::IconButton>(BinaryData::folderopen_svg, BinaryData::folderopen_svgSize, "Import a Serum-format wavetable");
        u.prev->onClick = [this, o] { proc.stepTable(o, -1); };
        u.next->onClick = [this, o] { proc.stepTable(o, 1); };
        u.import->onClick = [this, o] { importTable(o); };
        u.warpMode = add<ui::Choice>(proc, oscParam(o, oWarpMode));
        u.view = add<ui::WavetableView>(proc, o);
        u.k[0] = knob(oscParam(o, oPos), "Position", r, d + 1); u.k[1] = knob(oscParam(o, oWarp), "Warp", r, d + 2);
        u.k[2] = knob(oscParam(o, oLevel), "Level", r, d + 3);  u.k[3] = knob(oscParam(o, oPan), "Pan", r, d + 4);
        u.k[4] = knob(oscParam(o, oUni), "Unison", r);          u.k[5] = knob(oscParam(o, oDetune), "Detune", r, d + 5);
        u.k[6] = knob(oscParam(o, oOct), "Octave", r);          u.k[7] = knob(oscParam(o, oSemi), "Semi", r);
        u.k[8] = knob(oscParam(o, oFine), "Fine", r);           u.k[9] = knob(oscParam(o, oBlend), "Blend", r, d + 6);
        u.k[10] = knob(oscParam(o, oWidth), "Width", r);        u.k[11] = knob(oscParam(o, oPhaseRand), "Phase", r);
    }
    // ---- sub, noise, voice ----
    subOn = add<ui::Switch>(proc, pSubOn, "Sub", true); subShape = add<ui::Choice>(proc, pSubShape);
    mixK[0] = knob(pSubOct, "Octave"); mixK[1] = knob(pSubLevel, "Level", Role::Text, mdSubLevel);
    noiseOn = add<ui::Switch>(proc, pNoiseOn, "Noise", true);
    mixK[2] = knob(pNoiseColor, "Colour"); mixK[3] = knob(pNoiseLevel, "Level", Role::Text, mdNoiseLevel);
    voiceMode = add<ui::Choice>(proc, pVoiceMode);
    mixK[4] = knob(pGlide, "Glide"); mixK[5] = knob(pBendRange, "Bend"); mixK[6] = knob(pAmpLevel, "Amp", Role::Text, mdAmpLevel);
    mixK[7] = knob(pAmpPan, "Pan", Role::Text, mdAmpPan); mixK[8] = knob(pMaster, "Master");
    // ---- filter ----
    fltOn = add<ui::Switch>(proc, pFltOn, "Filter", true); fltType = add<ui::Choice>(proc, pFltType); fltView = add<ui::FilterView>(proc);
    fltK[0] = knob(pFltCutoff, "Cutoff", Role::Text, mdCutoff); fltK[1] = knob(pFltRes, "Resonance", Role::Text, mdRes);
    fltK[2] = knob(pFltDrive, "Drive", Role::Text, mdDrive);    fltK[3] = knob(pFltKey, "Key track");
    // ---- envelopes ----
    envTabs = add<ui::Tabs>(juce::StringArray{"Env 1", "Env 2", "Env 3"}, "Envelope"); envView = add<ui::EnvView>(proc);
    const char* envNames[4] = {"Attack", "Decay", "Sustain", "Release"};
    for (int e = 0; e < kNumEnvs; ++e) for (int i = 0; i < 4; ++i) envK[e][i] = knob(envParam(e, i), envNames[i], Role::Mod);
    envTabs->onChange = [this](int i) { showEnv(i); };
    // ---- lfos ----
    lfoTabs = add<ui::Tabs>(juce::StringArray{"LFO 1", "LFO 2", "LFO 3", "LFO 4"}, "LFO"); lfoView = add<ui::LfoView>(proc);
    for (int l = 0; l < kNumLfos; ++l) {
        lfo[l].shape = add<ui::Choice>(proc, lfoParam(l, lShape)); lfo[l].rate = knob(lfoParam(l, lRate), "Rate", Role::Mod, mdLfo1Rate + l);
        lfo[l].sync = add<ui::Switch>(proc, lfoParam(l, lSync), "Sync"); lfo[l].div = add<ui::Choice>(proc, lfoParam(l, lDiv));
        lfo[l].retrig = add<ui::Switch>(proc, lfoParam(l, lRetrig), "Retrigger");
    }
    lfoTabs->onChange = [this](int i) { showLfo(i); };
    // ---- matrix ----
    for (int s = 0; s < kNumSlots; ++s) {
        slot[s].src = add<ui::Choice>(proc, slotParam(s, sSrc)); slot[s].dst = add<ui::Choice>(proc, slotParam(s, sDst)); slot[s].amt = add<ui::AmountBar>(proc, slotParam(s, sAmt));
    }
    // ---- effects ----
    distOn = add<ui::Switch>(proc, pDistOn, "Distortion", true); fxK[0] = knob(pDistDrive, "Drive", Role::Text, mdDistDrive); fxK[1] = knob(pDistMix, "Mix");
    chOn = add<ui::Switch>(proc, pChOn, "Chorus", true); fxK[2] = knob(pChRate, "Rate"); fxK[3] = knob(pChDepth, "Depth"); fxK[4] = knob(pChMix, "Mix", Role::Text, mdChMix);
    dlOn = add<ui::Switch>(proc, pDlOn, "Delay", true); dlSync = add<ui::Switch>(proc, pDlSync, "Sync"); dlPing = add<ui::Switch>(proc, pDlPing, "Ping-pong"); dlDiv = add<ui::Choice>(proc, pDlDiv);
    dlTime = knob(pDlTime, "Time"); fxK[5] = knob(pDlFeedback, "Feedback", Role::Text, mdDlFeedback); fxK[6] = knob(pDlTone, "Tone"); fxK[7] = knob(pDlMix, "Mix", Role::Text, mdDlMix);
    rvOn = add<ui::Switch>(proc, pRvOn, "Reverb", true); fxK[8] = knob(pRvSize, "Size"); fxK[9] = knob(pRvDamp, "Damping"); fxK[10] = knob(pRvMix, "Mix", Role::Text, mdRvMix);
    showEnv(0); showLfo(0);
}

void FinTranceEditor::showEnv(int index) {
    envView->env = index;
    for (int e = 0; e < kNumEnvs; ++e) for (auto* k : envK[e]) k->setVisible(e == index);
}
void FinTranceEditor::showLfo(int index) {
    lfoView->lfo = index;
    for (int l = 0; l < kNumLfos; ++l) { const bool v = l == index; lfo[l].shape->setVisible(v); lfo[l].rate->setVisible(v); lfo[l].sync->setVisible(v); lfo[l].div->setVisible(v); lfo[l].retrig->setVisible(v); }
}

void FinTranceEditor::layout() {
    rules.clear(); headings.clear();
    const int KW = 62, KH = 60, R1 = kR1, R2 = kR2, R3 = kR3;
    // header: wordmark | patch | macros | scope | theme
    patchPrev->setBounds(176, 16, 24, 24); patchNext->setBounds(200, 16, 24, 24);
    patchNameArea = {232, 8, 232, 40}; patchSave->setBounds(468, 16, 24, 24);
    for (int m = 0; m < kNumMacros; ++m) macro[m]->setBounds(528 + m * 60, 2, 58, 52);
    scope->setBounds(800, 10, 232, 36);
    themeTabs->setBounds(1056, 14, 108, 28);
    rules.push_back({0, R1, kW, 1}); rules.push_back({0, R2, kW, 1}); rules.push_back({0, R3, kW, 1});
    // oscillators
    for (int o = 0; o < kNumOscs; ++o) {
        OscUi& u = osc[o]; const int x = o * 420 + 16, w = 420 - 32;
        u.on->setBounds(x, R1 + 8, 84, 24);
        u.prev->setBounds(x + 92, R1 + 8, 24, 24); u.next->setBounds(x + 116, R1 + 8, 24, 24);
        u.nameArea = {x + 146, R1 + 8, 120, 24}; u.import->setBounds(x + 266, R1 + 8, 24, 24);
        u.warpMode->setBounds(x + w - 84, R1 + 8, 84, 24);
        u.view->setBounds(x, R1 + 38, w, 130);
        for (int i = 0; i < 12; ++i) u.k[i]->setBounds(x + 8 + (i % 6) * KW, R1 + 172 + (i / 6) * KH, KW, KH);
        rules.push_back({(o + 1) * 420, R1, 1, R2 - R1});
    }
    // sub, noise, voice
    const int mx = 856;
    subOn->setBounds(mx, R1 + 10, 70, 24); subShape->setBounds(mx + 74, R1 + 10, 84, 24);
    mixK[0]->setBounds(mx + 184, R1 + 10, KW, KH); mixK[1]->setBounds(mx + 184 + KW, R1 + 10, KW, KH);
    rules.push_back({840, R1 + 80, 340, 1});
    noiseOn->setBounds(mx, R1 + 90, 80, 24);
    mixK[2]->setBounds(mx + 184, R1 + 90, KW, KH); mixK[3]->setBounds(mx + 184 + KW, R1 + 90, KW, KH);
    rules.push_back({840, R1 + 160, 340, 1});
    headings.push_back({"Voice", {mx, R1 + 170, 60, 24}}); voiceMode->setBounds(mx + 74, R1 + 170, 84, 24);
    for (int i = 0; i < 5; ++i) mixK[4 + i]->setBounds(mx - 6 + i * KW, R1 + 212, KW, KH);
    // filter
    fltOn->setBounds(16, R2 + 8, 90, 24); fltType->setBounds(420 - 16 - 84, R2 + 8, 84, 24);
    fltView->setBounds(16, R2 + 38, 240, 134);
    for (int i = 0; i < 4; ++i) fltK[i]->setBounds(266 + (i % 2) * 70, R2 + 42 + (i / 2) * 66, 70, 62);
    rules.push_back({420, R2, 1, R3 - R2});
    // envelopes
    envTabs->setBounds(436, R2 + 6, 186, 26); envView->setBounds(436, R2 + 38, 348, 78);
    for (int e = 0; e < kNumEnvs; ++e) for (int i = 0; i < 4; ++i) envK[e][i]->setBounds(452 + i * 80, R2 + 120, 72, KH);
    rules.push_back({800, R2, 1, R3 - R2});
    // lfos
    lfoTabs->setBounds(816, R2 + 6, 248, 26); lfoView->setBounds(816, R2 + 38, 348, 78);
    for (int l = 0; l < kNumLfos; ++l) {
        lfo[l].shape->setBounds(816, R2 + 126, 86, 24); lfo[l].retrig->setBounds(816, R2 + 154, 96, 22);
        lfo[l].rate->setBounds(916, R2 + 120, 72, KH);
        lfo[l].sync->setBounds(1004, R2 + 126, 64, 22); lfo[l].div->setBounds(1080, R2 + 126, 84, 24);
    }
    // matrix: two columns of eight
    headings.push_back({"Matrix", {16, R3 + 2, 80, 22}});
    for (int s = 0; s < kNumSlots; ++s) {
        const int cx = 16 + (s / 8) * 304, y = R3 + 25 + (s % 8) * 19;
        slot[s].src->setBounds(cx + 20, y, 92, 18); slot[s].dst->setBounds(cx + 116, y, 100, 18); slot[s].amt->setBounds(cx + 220, y, 76, 18);
    }
    rules.push_back({628, R3, 1, kH - R3});
    // effects: four columns
    const int fx = 628, cw = 138;
    ui::Switch* heads[4] = {distOn, chOn, dlOn, rvOn};
    for (int i = 0; i < 4; ++i) { heads[i]->setBounds(fx + 12 + i * cw, R3 + 6, cw - 16, 24); if (i > 0) rules.push_back({fx + i * cw, R3, 1, kH - R3}); }
    auto col = [&](int c, std::initializer_list<ui::Knob*> ks) { int i = 0; for (auto* k : ks) { k->setBounds(fx + 6 + c * cw + (i % 2) * 64, R3 + 34 + (i / 2) * 60, 62, KH); ++i; } };
    col(0, {fxK[0], fxK[1]}); col(1, {fxK[2], fxK[3], fxK[4]}); col(2, {dlTime, fxK[5], fxK[6], fxK[7]}); col(3, {fxK[8], fxK[9], fxK[10]});
    dlDiv->setBounds(fx + 2 * cw + 8, R3 + 50, 58, 24);
    dlSync->setBounds(fx + 2 * cw + 8, R3 + 156, 54, 20); dlPing->setBounds(fx + 2 * cw + 62, R3 + 156, 76, 20);
}

void FinTranceEditor::applyTheme() {
    for (int o = 0; o < kNumOscs; ++o) osc[o].view->themeChanged();
    sendLookAndFeelChange();
    repaint(); content.repaint();
}

void FinTranceEditor::resized() {
    content.setBounds(0, 0, kW, kH);
    content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) kW));
}

void FinTranceEditor::paint(juce::Graphics& g) { g.fillAll(look.pal.bg); }

void FinTranceEditor::paintContent(juce::Graphics& g) {
    const auto& pal = look.pal;
    g.fillAll(pal.bg);
    g.setColour(pal.surface); g.fillRect(0, 0, kW, 56);                 // header sits one lightness step up
    g.setColour(pal.line); for (const auto& r : rules) g.fillRect(r);
    g.setColour(pal.text); g.setFont(look.font(24.0f, 2));
    g.drawText("FinTrance", 20, 0, 150, 56, juce::Justification::centredLeft, false);
    // patch name and category
    const auto& patches = factoryPatches();
    juce::String category = "User";
    for (const auto& p : patches) if (shownPatch == p.name) category = p.category;
    g.setFont(look.font(16.0f, 2)); g.setColour(pal.text);
    g.drawText(shownPatch, patchNameArea.withHeight(22).translated(0, 2), juce::Justification::centredLeft, true);
    g.setFont(look.font(12.5f, 0)); g.setColour(pal.muted);
    g.drawText(category + "  /  " + juce::String(proc.engine.dispVoices.load()) + " voices", patchNameArea.withTop(patchNameArea.getY() + 22), juce::Justification::centredLeft, false);
    for (int o = 0; o < kNumOscs; ++o) {
        g.setFont(look.font(13.5f, 1)); g.setColour(pal.text);
        g.drawText(osc[o].shownName, osc[o].nameArea, juce::Justification::centredLeft, true);
    }
    g.setFont(look.font(15.0f, 2)); g.setColour(pal.text);
    for (const auto& h : headings) g.drawText(h.text, h.area, juce::Justification::centredLeft, false);
    g.setFont(look.font(12.0f, 0)); g.setColour(pal.muted);
    for (int s = 0; s < kNumSlots; ++s) g.drawText(juce::String(s + 1), 16 + (s / 8) * 304, kR3 + 25 + (s % 8) * 19, 16, 18, juce::Justification::centredLeft, false);
}

void FinTranceEditor::timerCallback() {
    for (int o = 0; o < kNumOscs; ++o) {
        osc[o].view->tick();
        const juce::String n = proc.tableName(o);
        if (n != osc[o].shownName) { osc[o].shownName = n; content.repaint(osc[o].nameArea); }
    }
    fltView->tick(); envView->tick(); lfoView->tick(); scope->tick();
    shownPatch = proc.patchName();
    content.repaint(patchNameArea);
    // knobs show the matrix ranges, so redraw them when a routing changes
    uint32_t h = 2166136261u;
    for (int s = 0; s < kNumSlots; ++s) for (int k = 0; k < 3; ++k) { float v = proc.raw(slotParam(s, k))->load(); uint32_t u; std::memcpy(&u, &v, 4); h = (h ^ u) * 16777619u; }
    if (h != matrixHash) { matrixHash = h; for (auto* k : knobs) k->repaint(); }
    for (int l = 0; l < kNumLfos; ++l) { const bool sync = proc.raw(lfoParam(l, lSync))->load() > 0.5f; lfo[l].rate->setEnabled(!sync); lfo[l].div->setEnabled(sync); lfo[l].div->setAlpha(sync ? 1.0f : 0.4f); }
    const bool dsync = proc.raw(pDlSync)->load() > 0.5f;
    if (dlTime->isVisible() == dsync) { dlTime->setVisible(!dsync); dlDiv->setVisible(dsync); }
    if (themeTabs->current() != proc.uiTheme.load()) { themeTabs->setCurrent(proc.uiTheme.load(), false); look.setNight(proc.uiTheme.load() == 0); applyTheme(); }
}

void FinTranceEditor::showPatchMenu() {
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
        else if (r == 5001) { auto d = FinTranceProcessor::userPatchFolder(); d.createDirectory(); d.revealToUser(); }
    });
}

void FinTranceEditor::savePatchDialog() {
    auto* w = new juce::AlertWindow("Save patch", "Name this patch. It is saved to your FinTrance patch folder.", juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel(&look);
    w->addTextEditor("name", proc.patchName(), "Patch name");
    w->addButton("Save patch", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<FinTranceEditor> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w](int result) {
        if (result == 1 && safe != nullptr) {
            const juce::String err = safe->proc.saveUserPatch(w->getTextEditorContents("name"));
            if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "The patch was not saved", err);
        }
    }), true);
}

void FinTranceEditor::importTable(int o) {
    chooser = std::make_unique<juce::FileChooser>("Import a Serum-format wavetable (WAV, 2048 samples per frame)", juce::File(), "*.wav");
    juce::Component::SafePointer<FinTranceEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, o](const juce::FileChooser& fc) {
        const juce::File f = fc.getResult();
        if (safe == nullptr || !f.existsAsFile()) return;
        const juce::String err = safe->proc.importWavetable(o, f);
        if (err.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "The wavetable was not imported", err + ". FinTrance reads mono WAV files at 16, 24 or 32 bit.");
    });
}
