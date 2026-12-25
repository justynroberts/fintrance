#pragma once
#include "Views.h"

class TenetEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit TenetEditor(TenetProcessor&);
    ~TenetEditor() override;
    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override { if (isFullScreen()) setFullScreen(false); }
    void setFullScreen(bool on);
    bool isFullScreen() const { return full != nullptr && content.getParentComponent() == full.get(); }

    // One fixed panel, scaled as a whole. Four bands: sources, pattern, shaping, routing.
    static constexpr int kW = 1180, kH = 760, kB1 = 44, kB2 = 252, kB3 = 432, kB4 = 580;

private:
    struct Content : juce::Component {
        TenetEditor& ed;
        explicit Content(TenetEditor& e) : ed(e) {}
        void paint(juce::Graphics& g) override { ed.paintContent(g); }
        void mouseDown(const juce::MouseEvent& e) override { 
            if (ed.patchNameArea.contains(e.getPosition())) ed.showPatchMenu();
            else if (ed.patternNameArea.contains(e.getPosition())) ed.showPatternMenu();
            else for (int o = 0; o < tenet::kNumOscs; ++o) if (ed.osc[o].nameArea.contains(e.getPosition())) ed.showTableMenu(o);
        }
    };
    // Covers the display with the panel. The panel itself moves across, so nothing is built twice.
    struct FullScreen : juce::Component {
        TenetEditor& ed;
        juce::TooltipWindow tips{this, 700};
        explicit FullScreen(TenetEditor& e) : ed(e) { setOpaque(true); setWantsKeyboardFocus(true); setTitle("Tenet"); }
        void paint(juce::Graphics& g) override { g.fillAll(ed.look.pal.bg); }
        void resized() override { ed.fitContent(getLocalBounds()); }
        bool keyPressed(const juce::KeyPress& k) override { if (k != juce::KeyPress::escapeKey) return false; ed.setFullScreen(false); return true; }
    };
    void fitContent(juce::Rectangle<int> area);
    void paintContent(juce::Graphics&);
    void timerCallback() override;
    void build();
    void layout();
    void applyTheme();
    void showPatchMenu();
    void showPatternMenu();
    void showTableMenu(int osc);
    void showAbout();
    void savePatchDialog();
    void importTable(int osc);
    void showEnv(int index);
    void showLfo(int index);
    void newPattern();

    template <typename T, typename... Args> T* add(Args&&... args) { auto* c = new T(std::forward<Args>(args)...); owned.add(c); content.addAndMakeVisible(c); return c; }
    ui::Bar* bar(int param, const juce::String& label, ui::Role role = ui::Role::Text, int dest = 0, int labelW = 66, int valueW = 52) {
        auto* b = add<ui::Bar>(proc, param, label, role, dest, labelW, valueW); bars.add(b); return b;
    }
    void caption(const juce::String& text, juce::Rectangle<int> area, bool heading = false) { captions.push_back({text, area, heading}); }

    TenetProcessor& proc;
    ui::Look look;
    Content content{*this};
    std::unique_ptr<FullScreen> full;
    juce::OwnedArray<juce::Component> owned;
    juce::Array<ui::Bar*> bars;
    juce::TooltipWindow tooltips{this, 700};
    std::unique_ptr<juce::FileChooser> chooser;

    ui::IconButton *patchPrev = nullptr, *patchNext = nullptr, *patchSave = nullptr, *generate = nullptr, *patternPrev = nullptr, *patternNext = nullptr, *fullButton = nullptr;
    ui::Brand* brand = nullptr; ui::Switch* keepPattern = nullptr;
    juce::Rectangle<int> patchNameArea, patternNameArea;
    ui::Tabs* themeTabs = nullptr;
    ui::ScopeView* scope = nullptr;
    struct OscUi { ui::Switch* on; ui::IconButton *prev, *next, *import; ui::Choice* warpMode; ui::RibbonView* view; ui::Bar* k[12]; juce::Rectangle<int> nameArea; juce::String shownName; } osc[tenet::kNumOscs] = {};
    ui::Switch *subOn = nullptr, *noiseOn = nullptr; ui::Choice *subShape = nullptr, *voiceMode = nullptr;
    ui::Bar *mixK[8] = {}, *macro[tenet::kNumMacros] = {}, *master = nullptr;
    ui::Switch *arpOn = nullptr, *arpLatch = nullptr; ui::Choice *arpMode = nullptr, *arpRate = nullptr, *arpStyle = nullptr; ui::Bar* arpK[5] = {}; ui::StepGrid* grid = nullptr;
    ui::Switch* fltOn = nullptr; ui::Choice* fltType = nullptr; ui::FilterView* fltView = nullptr; ui::Bar* fltK[4] = {};
    ui::Tabs* envTabs = nullptr; ui::EnvView* envView = nullptr; ui::Bar* envK[tenet::kNumEnvs][4] = {};
    ui::Tabs* lfoTabs = nullptr; ui::LfoView* lfoView = nullptr;
    struct LfoUi { ui::Choice *shape, *div; ui::Bar* rate; ui::Switch *sync, *retrig; } lfo[tenet::kNumLfos] = {};
    struct SlotUi { ui::Choice *src, *dst; ui::AmountBar* amt; } slot[tenet::kNumSlots] = {};
    ui::Switch *distOn = nullptr, *chOn = nullptr, *dlOn = nullptr, *rvOn = nullptr, *dlSync = nullptr, *dlPing = nullptr;
    ui::Choice* dlDiv = nullptr; ui::Bar* fxK[11] = {}; ui::Bar* dlTime = nullptr;

    juce::String shownPatch, shownPattern; uint32_t matrixHash = 0, patternSeed = 1; int shownVoices = -1;
    std::vector<juce::Rectangle<int>> rules; // hairlines between sections
    struct Caption { juce::String text; juce::Rectangle<int> area; bool heading; }; std::vector<Caption> captions;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TenetEditor)
};
