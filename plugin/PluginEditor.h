#pragma once
#include "Views.h"

class FinTranceEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit FinTranceEditor(FinTranceProcessor&);
    ~FinTranceEditor() override;
    void resized() override;
    void paint(juce::Graphics&) override;

    static constexpr int kW = 1180, kH = 716, kR1 = 56, kR2 = 352, kR3 = 536;

private:
    struct Content : juce::Component {
        FinTranceEditor& ed;
        explicit Content(FinTranceEditor& e) : ed(e) {}
        void paint(juce::Graphics& g) override { ed.paintContent(g); }
        void mouseDown(const juce::MouseEvent& e) override { if (ed.patchNameArea.contains(e.getPosition())) ed.showPatchMenu(); }
    };
    void paintContent(juce::Graphics&);
    void timerCallback() override;
    void build();
    void layout();
    void applyTheme();
    void showPatchMenu();
    void savePatchDialog();
    void importTable(int osc);
    void showEnv(int index);
    void showLfo(int index);

    template <typename T, typename... Args> T* add(Args&&... args) { auto* c = new T(std::forward<Args>(args)...); owned.add(c); content.addAndMakeVisible(c); return c; }
    ui::Knob* knob(int param, const juce::String& label, ui::Role role = ui::Role::Text, int dest = 0) { auto* k = add<ui::Knob>(proc, param, label, role, dest); knobs.add(k); return k; }

    FinTranceProcessor& proc;
    ui::Look look;
    Content content{*this};
    juce::OwnedArray<juce::Component> owned;
    juce::Array<ui::Knob*> knobs;
    juce::TooltipWindow tooltips{this, 700};
    std::unique_ptr<juce::FileChooser> chooser;

    // header
    ui::IconButton *patchPrev = nullptr, *patchNext = nullptr, *patchSave = nullptr;
    juce::Rectangle<int> patchNameArea;
    ui::Knob* macro[fintrance::kNumMacros] = {};
    ui::ScopeView* scope = nullptr;
    ui::Tabs* themeTabs = nullptr;
    // oscillators
    struct OscUi { ui::Switch* on; ui::IconButton *prev, *next, *import; ui::Choice* warpMode; ui::WavetableView* view; ui::Knob* k[12]; juce::Rectangle<int> nameArea; juce::String shownName; } osc[fintrance::kNumOscs] = {};
    // mix column
    ui::Switch *subOn = nullptr, *noiseOn = nullptr; ui::Choice *subShape = nullptr, *voiceMode = nullptr; ui::Knob *mixK[9] = {};
    // filter, envelopes, lfos
    ui::Switch* fltOn = nullptr; ui::Choice* fltType = nullptr; ui::FilterView* fltView = nullptr; ui::Knob* fltK[4] = {};
    ui::Tabs* envTabs = nullptr; ui::EnvView* envView = nullptr; ui::Knob* envK[fintrance::kNumEnvs][4] = {};
    ui::Tabs* lfoTabs = nullptr; ui::LfoView* lfoView = nullptr;
    struct LfoUi { ui::Choice *shape, *div; ui::Knob* rate; ui::Switch *sync, *retrig; } lfo[fintrance::kNumLfos] = {};
    // matrix and effects
    struct SlotUi { ui::Choice *src, *dst; ui::AmountBar* amt; } slot[fintrance::kNumSlots] = {};
    ui::Switch *distOn = nullptr, *chOn = nullptr, *dlOn = nullptr, *rvOn = nullptr, *dlSync = nullptr, *dlPing = nullptr;
    ui::Choice* dlDiv = nullptr; ui::Knob* fxK[13] = {}; ui::Knob* dlTime = nullptr;

    juce::String shownPatch; uint32_t matrixHash = 0;
    std::vector<juce::Rectangle<int>> rules; // hairlines between sections
    struct Heading { juce::String text; juce::Rectangle<int> area; }; std::vector<Heading> headings;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FinTranceEditor)
};
