// Tenet editor building blocks: palette, typeface, icons, controls.
// The panel reads as a ledger: every parameter is a typeset row with its value always printed.
#pragma once
#include "PluginProcessor.h"
#include "BinaryData.h"

namespace ui {

// Two designed themes. Colours were chosen in OKLCH and converted; neither is an inversion of the other.
struct Palette {
    juce::Colour bg, surface, raised, line, text, muted, a, b, mod;
    static Palette night() { // peat ground, bone text; ember for oscillator A, lagoon for B, sap for modulation and the pattern
        return {juce::Colour(0xff241C15), juce::Colour(0xff2E251D), juce::Colour(0xff3A3028), juce::Colour(0xff51473E), juce::Colour(0xffEDE8D9),
                juce::Colour(0xffAFA69A), juce::Colour(0xffFC984C), juce::Colour(0xff67D2CC), juce::Colour(0xffBBE26E)};
    }
    static Palette day() { // frost ground, spruce ink; the same three roles taken darker
        return {juce::Colour(0xffEDF2ED), juce::Colour(0xffE2E8E3), juce::Colour(0xffD5DDD7), juce::Colour(0xffB5BDB6), juce::Colour(0xff192820),
                juce::Colour(0xff525E57), juce::Colour(0xffC4530F), juce::Colour(0xff007277), juce::Colour(0xff4C701A)};
    }
};

enum class Role { Text, A, B, Mod };

class Look : public juce::LookAndFeel_V4 {
public:
    Palette pal = Palette::night();
    juce::Typeface::Ptr regular, medium, bold;

    Look() {
        regular = juce::Typeface::createSystemTypefaceFor(BinaryData::SometypeMonoRegular_ttf, BinaryData::SometypeMonoRegular_ttfSize);
        medium = juce::Typeface::createSystemTypefaceFor(BinaryData::SometypeMonoMedium_ttf, BinaryData::SometypeMonoMedium_ttfSize);
        bold = juce::Typeface::createSystemTypefaceFor(BinaryData::SometypeMonoBold_ttf, BinaryData::SometypeMonoBold_ttfSize);
        apply();
    }
    juce::Font font(float height, int weight = 0) const {
        return juce::Font(juce::FontOptions(weight == 2 ? bold : weight == 1 ? medium : regular).withHeight(height));
    }
    juce::Colour role(Role r) const { return r == Role::A ? pal.a : r == Role::B ? pal.b : r == Role::Mod ? pal.mod : pal.text; }
    void setNight(bool night) { pal = night ? Palette::night() : Palette::day(); apply(); }

    static Look& of(const juce::Component& c) { return dynamic_cast<Look&>(c.getLookAndFeel()); }

    std::unique_ptr<juce::Drawable> icon(const char* svg, int size, juce::Colour colour) const {
        const juce::String s = juce::String::fromUTF8(svg, size).replace("currentColor", "#" + colour.toDisplayString(false));
        if (auto xml = juce::XmlDocument::parse(s)) return juce::Drawable::createFromSVG(*xml);
        return {};
    }

    // ---- combo boxes and menus ----
    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override {
        g.setColour(box.hasKeyboardFocus(true) ? pal.mod : pal.line);
        g.fillRect(0.0f, (float) h - 1.0f, (float) w, 1.0f);
        if (auto d = icon(BinaryData::arrowdown_svg, BinaryData::arrowdown_svgSize, pal.muted))
            d->drawWithin(g, juce::Rectangle<float>((float) w - 12.0f, ((float) h - 12.0f) * 0.5f, 12.0f, 12.0f), juce::RectanglePlacement::centred, box.isEnabled() ? 1.0f : 0.4f);
    }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(11.5f, 1); }
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override { label.setBounds(0, 0, box.getWidth() - 14, box.getHeight()); label.setFont(getComboBoxFont(box)); }
    juce::Font getPopupMenuFont() override { return font(12.5f, 0); }
    void drawPopupMenuBackground(juce::Graphics& g, int w, int h) override { g.fillAll(pal.raised); g.setColour(pal.line); g.drawRect(0, 0, w, h, 1); }
    juce::Font getLabelFont(juce::Label&) override { return font(11.5f, 1); }
    juce::Font getAlertWindowTitleFont() override { return font(15.0f, 2); }
    juce::Font getAlertWindowMessageFont() override { return font(12.5f, 0); }
    juce::Font getAlertWindowFont() override { return font(12.5f, 0); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return font(12.0f, 1); }

private:
    void apply() {
        setColour(juce::ComboBox::textColourId, pal.text);
        setColour(juce::ComboBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Label::textColourId, pal.text);
        setColour(juce::PopupMenu::backgroundColourId, pal.raised);
        setColour(juce::PopupMenu::textColourId, pal.text);
        setColour(juce::PopupMenu::headerTextColourId, pal.muted);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, pal.mod.withAlpha(0.25f));
        setColour(juce::PopupMenu::highlightedTextColourId, pal.text);
        setColour(juce::AlertWindow::backgroundColourId, pal.surface);
        setColour(juce::AlertWindow::textColourId, pal.text);
        setColour(juce::AlertWindow::outlineColourId, pal.line);
        setColour(juce::TextEditor::backgroundColourId, pal.bg);
        setColour(juce::TextEditor::textColourId, pal.text);
        setColour(juce::TextEditor::outlineColourId, pal.line);
        setColour(juce::TextEditor::focusedOutlineColourId, pal.mod);
        setColour(juce::TextEditor::highlightColourId, pal.mod.withAlpha(0.3f));
        setColour(juce::CaretComponent::caretColourId, pal.text);
        setColour(juce::TextButton::buttonColourId, pal.raised);
        setColour(juce::TextButton::textColourOffId, pal.text);
        setColour(juce::ResizableWindow::backgroundColourId, pal.bg);
        setColour(juce::TooltipWindow::backgroundColourId, pal.raised);
        setColour(juce::TooltipWindow::textColourId, pal.text);
    }
};

inline void focusRing(juce::Graphics& g, const juce::Component& c, juce::Rectangle<float> r) {
    if (c.hasKeyboardFocus(false)) { g.setColour(Look::of(c).pal.mod); g.drawRect(r, 1.5f); }
}

// One parameter as a ledger row: label, a bar, and the value in figures. Drag anywhere on the row.
class Bar : public juce::Slider {
public:
    Bar(TenetProcessor& p, int paramId, juce::String labelText, Role r = Role::Text, int dest = 0, int labelWidth = 66, int valueWidth = 52)
        : proc(p), id(paramId), label(std::move(labelText)), role(r), modDest(dest), labelW(labelWidth), valueW(valueWidth) {
        setSliderStyle(juce::Slider::LinearHorizontal);
        setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        setSliderSnapsToMousePosition(false);
        setMouseDragSensitivity(220);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, tenet::paramDef(paramId).id, *this);
        setDoubleClickReturnValue(true, tenet::paramDef(paramId).def);
        setWantsKeyboardFocus(true);
        setTitle(tenet::paramDef(paramId).name);
        const auto& d = tenet::paramDef(paramId);
        bipolar = d.min < 0 && d.max > 0;
    }
    void mouseEnter(const juce::MouseEvent& e) override { juce::Slider::mouseEnter(e); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { juce::Slider::mouseExit(e); repaint(); }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }

    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const float w = (float) getWidth(), h = (float) getHeight();
        const bool on = isEnabled(), hot = isMouseOverOrDragging() || hasKeyboardFocus(false);
        g.setFont(lk.font(11.5f, 0)); g.setColour((hot ? pal.text : pal.muted).withAlpha(on ? 1.0f : 0.45f));
        g.drawText(label, 0, 0, labelW, getHeight(), juce::Justification::centredLeft, false);
        g.setFont(lk.font(11.5f, 1)); g.setColour(pal.text.withAlpha(on ? 1.0f : 0.45f));
        g.drawText(proc.param(id)->getCurrentValueAsText(), getWidth() - valueW, 0, valueW, getHeight(), juce::Justification::centredRight, false);
        const float x0 = (float) labelW, x1 = w - (float) valueW - 6.0f, bw = juce::jmax(4.0f, x1 - x0), cy = h * 0.5f;
        const float v = (float) valueToProportionOfLength(getValue());
        g.setColour(pal.line); g.fillRect(x0, cy + 3.0f, bw, 1.0f);
        const float from = bipolar ? 0.5f : 0.0f, lo = juce::jmin(from, v), hi = juce::jmax(from, v);
        g.setColour(lk.role(role).withAlpha(on ? 1.0f : 0.35f));
        g.fillRect(x0 + lo * bw, cy - 3.0f, juce::jmax(1.5f, (hi - lo) * bw), 6.0f);
        if (bipolar) { g.setColour(pal.muted); g.fillRect(x0 + 0.5f * bw - 0.5f, cy - 4.0f, 1.0f, 8.0f); }
        if (modDest > 0) { // modulation range from the matrix, a second line under the bar
            float up = 0, down = 0;
            for (int s = 0; s < tenet::kNumSlots; ++s) {
                if ((int) proc.raw(tenet::slotParam(s, tenet::sDst))->load() != modDest) continue;
                const int src = (int) proc.raw(tenet::slotParam(s, tenet::sSrc))->load();
                const float amt = proc.raw(tenet::slotParam(s, tenet::sAmt))->load();
                if (src == tenet::msNone || tenet::same(amt, 0.0f)) continue;
                const bool bi = (src >= tenet::msLfo1 && src <= tenet::msLfo4) || src == tenet::msKeyTrack || src == tenet::msRandom || src == tenet::msPitchBend;
                if (bi) { up += std::abs(amt); down += std::abs(amt); } else if (amt > 0) up += amt; else down -= amt;
            }
            if (up > 0 || down > 0) {
                const float a = juce::jlimit(0.0f, 1.0f, v - down), b = juce::jlimit(0.0f, 1.0f, v + up);
                g.setColour(pal.mod); g.fillRect(x0 + a * bw, cy + 5.0f, juce::jmax(2.0f, (b - a) * bw), 2.0f);
            }
        }
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }

private:
    TenetProcessor& proc; int id; juce::String label; Role role; int modDest, labelW, valueW; bool bipolar = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};

// Bipolar amount for a matrix slot.
class AmountBar : public juce::Slider {
public:
    AmountBar(TenetProcessor& p, int paramId) {
        setSliderStyle(juce::Slider::LinearHorizontal); setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        setSliderSnapsToMousePosition(false); setMouseDragSensitivity(220);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, tenet::paramDef(paramId).id, *this);
        setDoubleClickReturnValue(true, 0.0); setWantsKeyboardFocus(true); setTitle(tenet::paramDef(paramId).name);
    }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const float v = (float) getValue(), bw = (float) getWidth() - 34.0f, mid = bw * 0.5f, cy = (float) getHeight() * 0.5f;
        g.setColour(pal.line); g.fillRect(0.0f, cy + 3.0f, bw, 1.0f);
        g.setColour(pal.muted); g.fillRect(mid - 0.5f, cy - 4.0f, 1.0f, 8.0f);
        if (!tenet::same(v, 0.0f)) { g.setColour(pal.mod); g.fillRect(juce::Rectangle<float>(v > 0 ? mid : mid + v * mid, cy - 3.0f, std::abs(v) * mid, 6.0f)); }
        g.setFont(lk.font(11.5f, 1)); g.setColour(!tenet::same(v, 0.0f) ? pal.text : pal.muted);
        g.drawText(juce::String(juce::roundToInt(v * 100.0f)), getWidth() - 32, 0, 32, getHeight(), juce::Justification::centredRight, false);
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};

// On/off as a word with a marker: a filled square when on, an outline when off.
class Switch : public juce::ToggleButton {
public:
    Switch(TenetProcessor& p, int paramId, const juce::String& labelText, bool heading = false) : isHeading(heading) {
        setButtonText(labelText); setTitle(tenet::paramDef(paramId).name); setWantsKeyboardFocus(true);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, tenet::paramDef(paramId).id, *this);
    }
    // A switch for something that is not a host parameter.
    Switch(const juce::String& labelText, const juce::String& tip) : isHeading(false) { setButtonText(labelText); setTitle(labelText); setTooltip(tip); setWantsKeyboardFocus(true); }
    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const float cy = (float) getHeight() * 0.5f;
        const bool on = getToggleState();
        const juce::Rectangle<float> box(1.0f, cy - 4.5f, 9.0f, 9.0f);
        g.setColour(on ? pal.text : (over ? pal.text : pal.muted));
        if (on) g.fillRect(box); else g.drawRect(box, 1.0f);
        g.setFont(lk.font(isHeading ? 12.5f : 11.5f, isHeading ? 2 : (on ? 1 : 0)));
        g.setColour(on || isHeading ? pal.text.withAlpha(on ? 1.0f : 0.6f) : pal.muted);
        g.drawText(getButtonText(), 17, 0, getWidth() - 17, getHeight(), juce::Justification::centredLeft, false);
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
private:
    bool isHeading;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
};

class Choice : public juce::ComboBox {
public:
    Choice(TenetProcessor& p, int paramId) {
        const auto& d = tenet::paramDef(paramId);
        int i = 1; for (const auto& c : *d.choices) addItem(c, i++);
        setTitle(d.name); setWantsKeyboardFocus(true);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, d.id, *this);
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;
};

// Icon alone, or icon and a verb-plus-object label.
class IconButton : public juce::Button {
public:
    IconButton(const char* svgData, int svgSize, const juce::String& title, juce::String labelText = {})
        : juce::Button(title), svg(svgData), size(svgSize), label(std::move(labelText)) { setTitle(title); if (label.isEmpty()) setTooltip(title); setWantsKeyboardFocus(true); }
    void paintButton(juce::Graphics& g, bool over, bool down) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        auto r = getLocalBounds().toFloat();
        if (label.isNotEmpty()) { g.setColour(down ? pal.line : over ? pal.raised : pal.surface); g.fillRect(r); g.setColour(pal.muted); g.drawRect(r, 1.0f); }
        else if (over || down) { g.setColour(pal.raised); g.fillRect(r); }
        const auto iconArea = label.isEmpty() ? r.withSizeKeepingCentre(14.0f, 14.0f) : r.removeFromLeft(26.0f).withSizeKeepingCentre(14.0f, 14.0f);
        if (auto d = lk.icon(svg, size, over || label.isNotEmpty() ? pal.text : pal.muted)) d->drawWithin(g, iconArea, juce::RectanglePlacement::centred, 1.0f);
        if (label.isNotEmpty()) { g.setFont(lk.font(11.5f, 1)); g.setColour(pal.text); g.drawText(label, r, juce::Justification::centredLeft, false); }
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
private:
    const char* svg; int size; juce::String label;
};

// The mark, the name and who makes it. Click for version and credits.
class Brand : public juce::Button {
public:
    Brand() : juce::Button("About Tenet") { setTitle("About Tenet"); setTooltip("About Tenet"); setWantsKeyboardFocus(true); mark = juce::Drawable::createFromImageData(BinaryData::logo_svg, (size_t) BinaryData::logo_svgSize); }
    void paintButton(juce::Graphics& g, bool, bool) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        if (mark) mark->drawWithin(g, juce::Rectangle<float>(0.0f, 5.0f, 26.0f, 26.0f), juce::RectanglePlacement::centred, 1.0f);
        g.setColour(pal.text); g.setFont(lk.font(17.0f, 2)); g.drawText("Tenet", 34, 0, getWidth() - 34, 21, juce::Justification::centredLeft, false);
        g.setColour(pal.muted); g.setFont(lk.font(10.5f, 0)); g.drawText("by Fintonlabs", 34, 19, getWidth() - 34, 14, juce::Justification::centredLeft, false);
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
private:
    std::unique_ptr<juce::Drawable> mark;
};

// A row of words, the current one underlined. Used for tabs and for the theme choice.
class Tabs : public juce::Component {
public:
    std::function<void(int)> onChange;
    Tabs(juce::StringArray names, const juce::String& title) : items(std::move(names)) { setTitle(title); setWantsKeyboardFocus(true); }
    int current() const { return index; }
    void setCurrent(int i, bool notify) { i = juce::jlimit(0, items.size() - 1, i); if (i == index) return; index = i; repaint(); if (notify && onChange) onChange(index); }
    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const float w = (float) getWidth() / (float) items.size();
        for (int i = 0; i < items.size(); ++i) {
            const juce::Rectangle<float> r(w * (float) i, 0.0f, w, (float) getHeight());
            g.setFont(lk.font(12.5f, i == index ? 2 : 0)); g.setColour(i == index ? pal.text : pal.muted);
            g.drawText(items[i], r, juce::Justification::centredLeft, false);
            if (i == index) { g.setColour(pal.text); g.fillRect(r.getX(), r.getBottom() - 2.0f, w - 12.0f, 2.0f); }
        }
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
    void mouseDown(const juce::MouseEvent& e) override { setCurrent((int) ((float) e.x / ((float) getWidth() / (float) items.size())), true); }
    bool keyPressed(const juce::KeyPress& k) override {
        if (k == juce::KeyPress::leftKey) { setCurrent(index - 1, true); return true; }
        if (k == juce::KeyPress::rightKey) { setCurrent(index + 1, true); return true; }
        return false;
    }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
private:
    juce::StringArray items; int index = 0;
};

} // namespace ui
