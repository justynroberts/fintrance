// FinTrance editor building blocks: palette, typeface, icons, controls.
#pragma once
#include "PluginProcessor.h"
#include "BinaryData.h"

namespace ui {

// Two designed themes. Colours were chosen in OKLCH and converted; neither is an inversion of the other.
struct Palette {
    juce::Colour bg, surface, raised, line, text, muted, weld, madder, woad;
    static Palette night() { // indigo ground, weld yellow for oscillator A, madder red for B, woad blue for modulation
        return {juce::Colour(0xff121A33), juce::Colour(0xff1A233E), juce::Colour(0xff232E4A), juce::Colour(0xff38435F), juce::Colour(0xffECE8D9),
                juce::Colour(0xff9EA7BE), juce::Colour(0xffEBD14D), juce::Colour(0xffF9786A), juce::Colour(0xff6AC5E8)};
    }
    static Palette day() { // cool linen ground, the same three dyes taken darker so they hold 3:1 and better
        return {juce::Colour(0xffECF1F7), juce::Colour(0xffE1E7EF), juce::Colour(0xffD4DBE5), juce::Colour(0xffB5BFCB), juce::Colour(0xff182241),
                juce::Colour(0xff545D75), juce::Colour(0xff996B00), juce::Colour(0xffBE241F), juce::Colour(0xff005F99)};
    }
};

enum class Role { Text, A, B, Mod };

class Look : public juce::LookAndFeel_V4 {
public:
    Palette pal = Palette::night();
    juce::Typeface::Ptr regular, medium, semibold;

    Look() {
        regular = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowSemiCondensedRegular_ttf, BinaryData::BarlowSemiCondensedRegular_ttfSize);
        medium = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowSemiCondensedMedium_ttf, BinaryData::BarlowSemiCondensedMedium_ttfSize);
        semibold = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowSemiCondensedSemiBold_ttf, BinaryData::BarlowSemiCondensedSemiBold_ttfSize);
        apply();
    }
    juce::Font font(float height, int weight = 0) const {
        return juce::Font(juce::FontOptions(weight == 2 ? semibold : weight == 1 ? medium : regular).withHeight(height));
    }
    juce::Colour role(Role r) const { return r == Role::A ? pal.weld : r == Role::B ? pal.madder : r == Role::Mod ? pal.woad : pal.text; }
    void setNight(bool night) { pal = night ? Palette::night() : Palette::day(); apply(); }

    static Look& of(const juce::Component& c) { return dynamic_cast<Look&>(c.getLookAndFeel()); }

    std::unique_ptr<juce::Drawable> icon(const char* svg, int size, juce::Colour colour) const {
        juce::String s = juce::String::fromUTF8(svg, size).replace("currentColor", "#" + colour.toDisplayString(false)).replace("stroke-width=\"2\"", "stroke-width=\"1.5\"");
        if (auto xml = juce::XmlDocument::parse(s)) return juce::Drawable::createFromSVG(*xml);
        return {};
    }

    // ---- combo boxes and menus ----
    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override {
        g.setColour(box.hasKeyboardFocus(true) ? pal.woad : pal.line);
        g.fillRect(0.0f, (float) h - 1.0f, (float) w, 1.0f);
        if (auto d = icon(BinaryData::chevrondown_svg, BinaryData::chevrondown_svgSize, pal.muted))
            d->drawWithin(g, juce::Rectangle<float>((float) w - 14.0f, ((float) h - 12.0f) * 0.5f, 12.0f, 12.0f), juce::RectanglePlacement::centred, 1.0f);
    }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(13.5f, 1); }
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override { label.setBounds(0, 0, box.getWidth() - 16, box.getHeight()); label.setFont(getComboBoxFont(box)); }
    juce::Font getPopupMenuFont() override { return font(14.0f, 0); }
    void drawPopupMenuBackground(juce::Graphics& g, int w, int h) override { g.fillAll(pal.raised); g.setColour(pal.line); g.drawRect(0, 0, w, h, 1); }
    juce::Font getLabelFont(juce::Label&) override { return font(13.5f, 1); }
    juce::Font getAlertWindowTitleFont() override { return font(17.0f, 2); }
    juce::Font getAlertWindowMessageFont() override { return font(14.0f, 0); }
    juce::Font getAlertWindowFont() override { return font(14.0f, 0); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return font(14.0f, 1); }

private:
    void apply() {
        setColour(juce::ComboBox::textColourId, pal.text);
        setColour(juce::ComboBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Label::textColourId, pal.text);
        setColour(juce::PopupMenu::backgroundColourId, pal.raised);
        setColour(juce::PopupMenu::textColourId, pal.text);
        setColour(juce::PopupMenu::headerTextColourId, pal.muted);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, pal.woad.withAlpha(0.28f));
        setColour(juce::PopupMenu::highlightedTextColourId, pal.text);
        setColour(juce::AlertWindow::backgroundColourId, pal.surface);
        setColour(juce::AlertWindow::textColourId, pal.text);
        setColour(juce::AlertWindow::outlineColourId, pal.line);
        setColour(juce::TextEditor::backgroundColourId, pal.bg);
        setColour(juce::TextEditor::textColourId, pal.text);
        setColour(juce::TextEditor::outlineColourId, pal.line);
        setColour(juce::TextEditor::focusedOutlineColourId, pal.woad);
        setColour(juce::TextEditor::highlightColourId, pal.woad.withAlpha(0.35f));
        setColour(juce::CaretComponent::caretColourId, pal.text);
        setColour(juce::TextButton::buttonColourId, pal.raised);
        setColour(juce::TextButton::textColourOffId, pal.text);
        setColour(juce::ResizableWindow::backgroundColourId, pal.bg);
        setColour(juce::TooltipWindow::backgroundColourId, pal.raised);
        setColour(juce::TooltipWindow::textColourId, pal.text);
    }
};

inline void focusRing(juce::Graphics& g, const juce::Component& c, juce::Rectangle<float> r) {
    if (c.hasKeyboardFocus(false)) { g.setColour(Look::of(c).pal.woad); g.drawRect(r, 1.5f); }
}

// Rotary control. Draws its own arc, pointer, label and, while touched, its value.
class Knob : public juce::Slider {
public:
    Knob(FinTranceProcessor& p, int paramId, juce::String labelText, Role r = Role::Text, int dest = 0)
        : proc(p), id(paramId), label(std::move(labelText)), role(r), modDest(dest) {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, fintrance::paramDef(paramId).id, *this);
        setDoubleClickReturnValue(true, fintrance::paramDef(paramId).def);
        setWantsKeyboardFocus(true);
        setTitle(fintrance::paramDef(paramId).name);
        setTooltip(fintrance::paramDef(paramId).name);
        const auto& d = fintrance::paramDef(paramId);
        bipolar = d.min < 0 && d.max > 0;
    }
    void mouseEnter(const juce::MouseEvent& e) override { juce::Slider::mouseEnter(e); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { juce::Slider::mouseExit(e); repaint(); }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }

    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        auto b = getLocalBounds().toFloat();
        const auto labelArea = b.removeFromBottom(15.0f);
        const float size = juce::jmin(b.getWidth(), b.getHeight()) - 8.0f, r = size * 0.5f;
        const float cx = b.getCentreX(), cy = b.getCentreY() + 1.0f;
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
        const float v = (float) valueToProportionOfLength(getValue()), av = a0 + v * (a1 - a0);
        const bool on = isEnabled();
        juce::Path track; track.addCentredArc(cx, cy, r, r, 0, a0, a1, true);
        g.setColour(pal.line); g.strokePath(track, juce::PathStrokeType(2.0f));
        const float from = bipolar ? a0 + 0.5f * (a1 - a0) : a0;
        juce::Path val; val.addCentredArc(cx, cy, r, r, 0, juce::jmin(from, av), juce::jmax(from, av), true);
        g.setColour(lk.role(role).withAlpha(on ? 1.0f : 0.35f)); g.strokePath(val, juce::PathStrokeType(2.5f));
        // pointer: a short tick from the rim inward
        const float sx = std::sin(av), sy = -std::cos(av);
        g.setColour(pal.text.withAlpha(on ? 1.0f : 0.4f));
        g.drawLine(cx + sx * (r - 9.0f), cy + sy * (r - 9.0f), cx + sx * (r - 1.0f), cy + sy * (r - 1.0f), 2.0f);
        // modulation range from the matrix, drawn outside the value arc
        if (modDest > 0) {
            float up = 0, down = 0;
            for (int s = 0; s < fintrance::kNumSlots; ++s) {
                if ((int) proc.raw(fintrance::slotParam(s, fintrance::sDst))->load() != modDest) continue;
                const int src = (int) proc.raw(fintrance::slotParam(s, fintrance::sSrc))->load();
                const float amt = proc.raw(fintrance::slotParam(s, fintrance::sAmt))->load();
                if (src == fintrance::msNone || fintrance::same(amt, 0.0f)) continue;
                const bool bi = (src >= fintrance::msLfo1 && src <= fintrance::msLfo4) || src == fintrance::msKeyTrack || src == fintrance::msRandom || src == fintrance::msPitchBend;
                if (bi) { up += std::abs(amt); down += std::abs(amt); } else if (amt > 0) up += amt; else down -= amt;
            }
            if (up > 0 || down > 0) {
                const float lo = juce::jlimit(0.0f, 1.0f, v - down), hi = juce::jlimit(0.0f, 1.0f, v + up);
                juce::Path m; m.addCentredArc(cx, cy, r + 4.0f, r + 4.0f, 0, a0 + lo * (a1 - a0), a0 + hi * (a1 - a0), true);
                g.setColour(pal.woad); g.strokePath(m, juce::PathStrokeType(1.5f));
            }
        }
        const bool showValue = isMouseOverOrDragging() || hasKeyboardFocus(false);
        g.setFont(lk.font(12.5f, showValue ? 1 : 0));
        g.setColour(showValue ? pal.text : pal.muted);
        g.drawText(showValue ? proc.param(id)->getCurrentValueAsText() : label, labelArea.expanded(6.0f, 0.0f), juce::Justification::centred, false);
        if (hasKeyboardFocus(false)) { g.setColour(pal.woad); g.drawRect(getLocalBounds().toFloat().reduced(0.5f), 1.5f); }
    }

private:
    FinTranceProcessor& proc; int id; juce::String label; Role role; int modDest; bool bipolar = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};

// Horizontal bipolar amount bar for the matrix.
class AmountBar : public juce::Slider {
public:
    AmountBar(FinTranceProcessor& p, int paramId) {
        setSliderStyle(juce::Slider::LinearBar); setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, fintrance::paramDef(paramId).id, *this);
        setDoubleClickReturnValue(true, 0.0); setWantsKeyboardFocus(true); setTitle(fintrance::paramDef(paramId).name);
    }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        auto b = getLocalBounds().toFloat().reduced(0.0f, 4.0f);
        const float v = (float) getValue(), mid = b.getCentreX(), half = b.getWidth() * 0.5f - 22.0f;
        g.setColour(pal.line); g.fillRect(mid - half, b.getCentreY() - 0.5f, half * 2.0f, 1.0f);
        g.fillRect(mid - 0.5f, b.getY() + 1.0f, 1.0f, b.getHeight() - 2.0f);
        if (!fintrance::same(v, 0.0f)) { g.setColour(pal.woad.withAlpha(isEnabled() ? 1.0f : 0.35f)); g.fillRect(juce::Rectangle<float>(v > 0 ? mid : mid + v * half, b.getCentreY() - 2.0f, std::abs(v) * half, 4.0f)); }
        g.setFont(lk.font(12.0f, 0)); g.setColour(!fintrance::same(v, 0.0f) ? pal.text : pal.muted);
        g.drawText(juce::String(juce::roundToInt(v * 100.0f)), getLocalBounds().toFloat().removeFromRight(24.0f), juce::Justification::centredRight, false);
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};

// Labelled on/off switch.
class Switch : public juce::ToggleButton {
public:
    Switch(FinTranceProcessor& p, int paramId, const juce::String& labelText, bool heading = false) : isHeading(heading) {
        setButtonText(labelText); setTitle(fintrance::paramDef(paramId).name); setWantsKeyboardFocus(true);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, fintrance::paramDef(paramId).id, *this);
    }
    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const float h = (float) getHeight(), ty = (h - 10.0f) * 0.5f;
        const bool on = getToggleState();
        g.setColour(on ? pal.text : pal.muted); g.drawRect(juce::Rectangle<float>(0.5f, ty, 20.0f, 10.0f), 1.0f);
        g.setColour(on ? pal.text : pal.muted.withAlpha(over ? 0.9f : 0.6f)); g.fillRect(juce::Rectangle<float>(on ? 11.5f : 2.5f, ty + 2.0f, 7.0f, 6.0f));
        g.setFont(lk.font(isHeading ? 15.0f : 13.0f, isHeading ? 2 : 1));
        g.setColour(on || isHeading ? pal.text : pal.muted);
        g.drawText(getButtonText(), 28, 0, getWidth() - 28, getHeight(), juce::Justification::centredLeft, false);
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
private:
    bool isHeading;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
};

class Choice : public juce::ComboBox {
public:
    Choice(FinTranceProcessor& p, int paramId) {
        const auto& d = fintrance::paramDef(paramId);
        int i = 1; for (const auto& c : *d.choices) addItem(c, i++);
        setTitle(d.name); setWantsKeyboardFocus(true);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, d.id, *this);
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;
};

class IconButton : public juce::Button {
public:
    IconButton(const char* svgData, int svgSize, const juce::String& title) : juce::Button(title), svg(svgData), size(svgSize) { setTitle(title); setTooltip(title); setWantsKeyboardFocus(true); }
    void paintButton(juce::Graphics& g, bool over, bool down) override {
        const auto& lk = Look::of(*this);
        if (over || down) { g.setColour(lk.pal.raised); g.fillRect(getLocalBounds()); }
        if (auto d = lk.icon(svg, size, over ? lk.pal.text : lk.pal.muted))
            d->drawWithin(g, getLocalBounds().toFloat().withSizeKeepingCentre(16.0f, 16.0f).translated(0.0f, down ? 0.5f : 0.0f), juce::RectanglePlacement::centred, 1.0f);
        focusRing(g, *this, getLocalBounds().toFloat().reduced(0.5f));
    }
private:
    const char* svg; int size;
};

// Text tabs or a segmented choice: one row of words, the current one underlined.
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
            g.setFont(lk.font(14.0f, i == index ? 2 : 0)); g.setColour(i == index ? pal.text : pal.muted);
            g.drawText(items[i], r, juce::Justification::centred, false);
            if (i == index) { g.setColour(pal.text); g.fillRect(r.getX() + 6.0f, r.getBottom() - 2.0f, w - 12.0f, 2.0f); }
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
