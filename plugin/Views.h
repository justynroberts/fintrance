// Live displays: wavetable ribbon, pattern grid, filter response over the output spectrum, envelope, LFO, scope.
#pragma once
#include "Ui.h"

namespace ui {

// The wavetable as a flat ribbon: position runs left to right, harmonics bottom to top, brightness is level.
// A marker shows the frame being played and the single cycle at that point is drawn at the right.
class RibbonView : public juce::Component {
public:
    RibbonView(FinTranceProcessor& p, int oscIndex) : proc(p), osc(oscIndex) { setTitle(oscIndex == 0 ? "Osc A wavetable" : "Osc B wavetable"); setMouseCursor(juce::MouseCursor::LeftRightResizeCursor); }

    void tick() {
        const bool swapped = syncTable();
        const float pos = proc.engine.dispVoices.load() > 0 ? proc.engine.dispPos[osc].load() : proc.raw(fintrance::oscParam(osc, fintrance::oPos))->load();
        const float warp = proc.raw(fintrance::oscParam(osc, fintrance::oWarp))->load();
        const int mode = (int) proc.raw(fintrance::oscParam(osc, fintrance::oWarpMode))->load();
        const bool on = proc.raw(fintrance::oscParam(osc, fintrance::oOn))->load() > 0.5f;
        if (swapped || std::abs(pos - shownPos) > 0.0005f || !fintrance::same(warp, shownWarp) || mode != shownMode || on != shownOn) {
            shownPos = pos; shownWarp = warp; shownMode = mode; shownOn = on; repaint();
        }
    }
    void themeChanged() { cache = {}; repaint(); }
    void resized() override { cache = {}; }

    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        syncTable(); // a patch change since the last tick may have freed the table we were showing
        if (table == nullptr) return;
        const juce::Colour dye = lk.role(osc == 0 ? Role::A : Role::B);
        const auto map = mapArea(), wave = waveArea();
        if (cache.isNull()) renderMap(pal, dye);
        g.setOpacity(shownOn ? 1.0f : 0.35f);
        g.drawImage(cache, map.toFloat());
        g.setOpacity(1.0f);
        // playing frame
        const float px = (float) map.getX() + shownPos * (float) (map.getWidth() - 1);
        g.setColour(pal.text.withAlpha(shownOn ? 1.0f : 0.4f));
        g.fillRect(px - 0.75f, (float) map.getY() - 3.0f, 1.5f, (float) map.getHeight() + 6.0f);
        g.fillRect(px - 3.0f, (float) map.getY() - 3.0f, 6.0f, 3.0f);
        g.setFont(lk.font(10.5f, 0)); g.setColour(pal.muted);
        const int F = table->numFrames;
        const float fp = shownPos * (float) (F - 1);
        const juce::String frameText = juce::String(juce::roundToInt(fp) + 1) + "/" + juce::String(F);
        const juce::Rectangle<int> tag(map.getX(), map.getBottom() - 13, 8 + 7 * frameText.length(), 13);
        g.setColour(pal.bg.withAlpha(0.8f)); g.fillRect(tag);
        g.setColour(pal.text.withAlpha(shownOn ? 0.9f : 0.5f)); g.drawText(frameText, tag, juce::Justification::centred, false);
        // single cycle at the marker, with bend or sync applied
        const int f0 = F > 1 ? juce::jmin((int) fp, F - 2) : 0;
        const float w = F > 1 ? fp - (float) f0 : 0.0f;
        const float* a = table->frame(3, f0); const float* b = F > 1 ? table->frame(3, f0 + 1) : a;
        const auto wr = wave.toFloat().reduced(0.0f, 6.0f);
        g.setColour(pal.line); g.fillRect(wr.getX(), wr.getCentreY() - 0.5f, wr.getWidth(), 1.0f);
        juce::Path line;
        for (int i = 0; i <= 96; ++i) {
            float ph = (float) i / 96.0f;
            if (shownMode == 1) { const float k = std::exp2(3.0f * shownWarp); ph = ph / (ph + k * (1.0f - ph)); }
            else if (shownMode == 2) { ph *= 1.0f + 7.0f * shownWarp; ph -= std::floor(ph); }
            const int idx = juce::jmin((int) (ph * 2048.0f), 2047);
            const float s = a[idx] + w * (b[idx] - a[idx]);
            const float x = wr.getX() + wr.getWidth() * (float) i / 96.0f, y = wr.getCentreY() - s * wr.getHeight() * 0.5f;
            if (i == 0) line.startNewSubPath(x, y); else line.lineTo(x, y);
        }
        g.setColour(dye.withAlpha(shownOn ? 1.0f : 0.4f)); g.strokePath(line, juce::PathStrokeType(1.5f));
    }

    void mouseDown(const juce::MouseEvent& e) override { proc.param(fintrance::oscParam(osc, fintrance::oPos))->beginChangeGesture(); mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override {
        const auto map = mapArea();
        proc.param(fintrance::oscParam(osc, fintrance::oPos))->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, (float) (e.x - map.getX()) / (float) juce::jmax(1, map.getWidth() - 1)));
    }
    void mouseUp(const juce::MouseEvent&) override { proc.param(fintrance::oscParam(osc, fintrance::oPos))->endChangeGesture(); }

private:
    static constexpr int kHarm = 96; // harmonics shown, log-spaced rows
    juce::Rectangle<int> mapArea() const { return getLocalBounds().withTrimmedRight(96).reduced(0, 3); }
    juce::Rectangle<int> waveArea() const { return getLocalBounds().removeFromRight(84); }
    // Pick up the current table. The pointer is only good until control returns to the message loop.
    bool syncTable() {
        const auto* t = proc.displayTable(osc);
        if (t == table) return false;
        table = t; analyse(); cache = {};
        return true;
    }
    void analyse() { // magnitude of each harmonic in each frame, in dB
        spectra.clear();
        if (table == nullptr) return;
        const int F = table->numFrames, N = fintrance::Wavetable::kFrameSize;
        spectra.assign((size_t) F * kHarm, -120.0f);
        std::vector<std::complex<double>> a((size_t) N);
        for (int f = 0; f < F; ++f) {
            const float* s = table->frame(0, f);
            for (int i = 0; i < N; ++i) a[(size_t) i] = s[i];
            fintrance::fft(a, false);
            for (int h = 1; h <= kHarm; ++h) spectra[(size_t) f * kHarm + (size_t) (h - 1)] = (float) (20.0 * std::log10(std::abs(a[(size_t) h]) / (N * 0.5) + 1e-9));
        }
    }
    void renderMap(const Palette& pal, juce::Colour dye) {
        const auto map = mapArea();
        const int W = juce::jmax(1, map.getWidth()), H = juce::jmax(1, map.getHeight()), F = table->numFrames;
        cache = juce::Image(juce::Image::RGB, W, H, true);
        juce::Image::BitmapData bits(cache, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < H; ++y) {
            // rows are log-spaced: the bottom row is the fundamental, the top row harmonic 96
            const float hf = std::pow((float) kHarm, 1.0f - ((float) y + 0.5f) / (float) H);
            const int h0 = juce::jlimit(0, kHarm - 1, (int) hf - 1), h1 = juce::jmin(kHarm - 1, h0 + 1);
            const float hw = juce::jlimit(0.0f, 1.0f, hf - (float) (h0 + 1));
            for (int x = 0; x < W; ++x) {
                const float fp = (float) x / (float) juce::jmax(1, W - 1) * (float) (F - 1);
                const int f0 = F > 1 ? juce::jmin((int) fp, F - 2) : 0, f1 = F > 1 ? f0 + 1 : 0;
                const float fw = fp - (float) f0;
                auto at = [&](int f, int h) { return spectra[(size_t) f * kHarm + (size_t) h]; };
                const float d0 = at(f0, h0) + hw * (at(f0, h1) - at(f0, h0)), d1 = at(f1, h0) + hw * (at(f1, h1) - at(f1, h0));
                const float db = d0 + fw * (d1 - d0);
                const float lv = std::pow(juce::jlimit(0.0f, 1.0f, (db + 66.0f) / 60.0f), 1.6f);
                bits.setPixelColour(x, y, pal.surface.interpolatedWith(dye, lv));
            }
        }
    }
    FinTranceProcessor& proc; int osc;
    const fintrance::Wavetable* table = nullptr;
    std::vector<float> spectra;
    juce::Image cache;
    float shownPos = -1, shownWarp = -1; int shownMode = -1; bool shownOn = true;
};

// The 16-step pattern: eight rungs of the held chord per step, with accent and tie lanes underneath.
// Click a cell to place a note, click it again for a rest. Arrow keys move and change the focused step.
class StepGrid : public juce::Component {
public:
    explicit StepGrid(FinTranceProcessor& p) : proc(p) { setTitle("Pattern grid"); setWantsKeyboardFocus(true); }
    void tick() {
        uint32_t h = 2166136261u;
        for (int t = 0; t < fintrance::kArpSteps; ++t) for (int k = 0; k < 3; ++k) h = (h ^ (uint32_t) (int) proc.raw(fintrance::stepParam(t, k))->load()) * 16777619u;
        h = (h ^ (uint32_t) (int) proc.raw(fintrance::pArpLen)->load()) * 16777619u;
        h = (h ^ (uint32_t) (proc.raw(fintrance::pArpOn)->load() > 0.5f)) * 16777619u;
        h = (h ^ (uint32_t) (int) proc.raw(fintrance::pArpMode)->load()) * 16777619u;
        const int step = proc.engine.dispArpStep.load();
        if (h != hash || step != shownStep) { hash = h; shownStep = step; repaint(); }
    }
    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const bool on = proc.raw(fintrance::pArpOn)->load() > 0.5f;
        const bool pitched = (int) proc.raw(fintrance::pArpMode)->load() == fintrance::amPattern;
        const int len = (int) proc.raw(fintrance::pArpLen)->load();
        const float dim = on ? 1.0f : 0.45f;
        g.setFont(lk.font(10.5f, 0));
        for (int r = 0; r < fintrance::kArpRungs; ++r) { g.setColour(pal.muted.withAlpha(dim)); g.drawText(juce::String(fintrance::kArpRungs - r), 0, rowY(r), kGutter - 8, kRow, juce::Justification::centredRight, false); }
        g.setColour(pal.muted.withAlpha(dim));
        g.drawText("acc", 0, laneY(0), kGutter - 8, kRow, juce::Justification::centredRight, false);
        g.drawText("tie", 0, laneY(1), kGutter - 8, kRow, juce::Justification::centredRight, false);
        int prevRung = 0;
        for (int t = 0; t < fintrance::kArpSteps; ++t) {
            const float x = colX(t), w = colW();
            const int rung = (int) proc.raw(fintrance::stepParam(t, fintrance::tNote))->load();
            const bool accent = proc.raw(fintrance::stepParam(t, fintrance::tAccent))->load() > 0.5f, tie = proc.raw(fintrance::stepParam(t, fintrance::tTie))->load() > 0.5f;
            const float a = dim * (t < len ? 1.0f : 0.3f);
            // the beat's first step sits on a lifted ground; the playing step is lifted further
            if (t % 4 == 0) { g.setColour(pal.surface); g.fillRect(x, (float) rowY(0), w - 1.0f, (float) (laneY(1) + kRow - rowY(0))); }
            if (t == shownStep && on) { g.setColour(pal.raised); g.fillRect(x, (float) rowY(0), w - 1.0f, (float) (laneY(1) + kRow - rowY(0))); g.setColour(pal.mod); g.fillRect(x, 2.0f, w - 1.0f, 3.0f); }
            g.setFont(lk.font(10.5f, t % 4 == 0 ? 2 : 0)); g.setColour((t % 4 == 0 ? pal.text : pal.muted).withAlpha(a));
            g.drawText(juce::String(t + 1), (int) x, 6, (int) w - 1, 12, juce::Justification::centred, false);
            for (int r = 0; r < fintrance::kArpRungs; ++r) { g.setColour(pal.line.withAlpha(0.55f * a)); g.fillRect(x + 3.0f, (float) rowY(r) + (float) kRow - 1.0f, w - 7.0f, 1.0f); }
            const int sounding = tie ? prevRung : rung;
            if (sounding > 0) {
                const float y = (float) rowY(fintrance::kArpRungs - sounding);
                const juce::Colour c = pitched ? pal.mod : pal.text;
                if (tie) { g.setColour(c.withAlpha(0.45f * a)); g.fillRect(x - 1.0f, y + 4.0f, w, (float) kRow - 9.0f); }
                else { g.setColour(c.withAlpha((accent ? 1.0f : 0.62f) * a)); g.fillRect(x + 2.0f, y + 2.0f, w - 5.0f, (float) kRow - 5.0f); }
            }
            prevRung = sounding;
            auto lane = [&](int which, bool set) {
                const juce::Rectangle<float> box(x + w * 0.5f - 4.5f, (float) laneY(which) + (float) kRow * 0.5f - 4.5f, 8.0f, 8.0f);
                g.setColour((set ? pal.text : pal.line).withAlpha(a));
                if (set) g.fillRect(box); else g.drawRect(box, 1.0f);
            };
            lane(0, accent); lane(1, tie);
            if (hasKeyboardFocus(false) && t == cursor) { g.setColour(pal.mod); g.drawRect(juce::Rectangle<float>(x, (float) rowY(0), w - 1.0f, (float) (laneY(1) + kRow - rowY(0))), 1.5f); }
        }
    }
    void mouseDown(const juce::MouseEvent& e) override { paintNote = -1; edit(e, true); }
    void mouseDrag(const juce::MouseEvent& e) override { edit(e, false); }
    bool keyPressed(const juce::KeyPress& k) override {
        const int rung = (int) proc.raw(fintrance::stepParam(cursor, fintrance::tNote))->load();
        if (k == juce::KeyPress::leftKey) cursor = (cursor + fintrance::kArpSteps - 1) % fintrance::kArpSteps;
        else if (k == juce::KeyPress::rightKey) cursor = (cursor + 1) % fintrance::kArpSteps;
        else if (k == juce::KeyPress::upKey) proc.setParam(fintrance::stepParam(cursor, fintrance::tNote), (float) juce::jmin(fintrance::kArpRungs, rung + 1));
        else if (k == juce::KeyPress::downKey) proc.setParam(fintrance::stepParam(cursor, fintrance::tNote), (float) juce::jmax(0, rung - 1));
        else if (k.getTextCharacter() == 'a') toggle(cursor, fintrance::tAccent);
        else if (k.getTextCharacter() == 't') toggle(cursor, fintrance::tTie);
        else return false;
        repaint(); return true;
    }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }

private:
    static constexpr int kGutter = 34, kTop = 20, kRow = 14;
    float colW() const { return (float) (getWidth() - kGutter) / (float) fintrance::kArpSteps; }
    float colX(int t) const { return (float) kGutter + colW() * (float) t; }
    int rowY(int r) const { return kTop + r * kRow; }
    int laneY(int which) const { return kTop + fintrance::kArpRungs * kRow + 5 + which * kRow; }
    void toggle(int step, int which) { proc.setParam(fintrance::stepParam(step, which), proc.raw(fintrance::stepParam(step, which))->load() > 0.5f ? 0.0f : 1.0f); }
    void edit(const juce::MouseEvent& e, bool first) {
        if (e.x < kGutter) return;
        const int t = juce::jlimit(0, fintrance::kArpSteps - 1, (int) ((float) (e.x - kGutter) / colW()));
        cursor = t;
        if (e.y >= laneY(0)) { if (first) toggle(t, e.y >= laneY(1) ? fintrance::tTie : fintrance::tAccent); return; }
        const int r = juce::jlimit(0, fintrance::kArpRungs - 1, (e.y - kTop) / kRow), rung = fintrance::kArpRungs - r;
        const int cur = (int) proc.raw(fintrance::stepParam(t, fintrance::tNote))->load();
        if (first) paintNote = cur == rung ? 0 : 1; // first click decides whether this drag writes notes or rests
        const int want = paintNote == 0 ? (cur == rung ? 0 : cur) : rung;
        if (want != cur) proc.setParam(fintrance::stepParam(t, fintrance::tNote), (float) want);
        if (paintNote == 1 && proc.raw(fintrance::stepParam(t, fintrance::tTie))->load() > 0.5f) proc.setParam(fintrance::stepParam(t, fintrance::tTie), 0.0f);
    }
    FinTranceProcessor& proc; uint32_t hash = 0; int shownStep = -2, cursor = 0, paintNote = -1;
};

// Filter response drawn over the live output spectrum. Drag: left-right cutoff, up-down resonance.
class FilterView : public juce::Component {
public:
    explicit FilterView(FinTranceProcessor& p) : proc(p) { for (auto& b : bands) b = -120.0f; setTitle("Filter response"); setMouseCursor(juce::MouseCursor::CrosshairCursor); }
    void tick() {
        // spectrum of the last 2048 output samples
        const int N = 2048, w = proc.scopeWrite.load();
        std::vector<std::complex<double>> a((size_t) N);
        for (int i = 0; i < N; ++i) {
            const double win = 0.5 - 0.5 * std::cos(2.0 * juce::MathConstants<double>::pi * i / (N - 1));
            a[(size_t) i] = proc.scope[(w - N + i) & (FinTranceProcessor::kScopeSize - 1)] * win;
        }
        fintrance::fft(a, false);
        const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
        for (int b = 0; b < kBands; ++b) {
            const double f0 = 20.0 * std::pow(1000.0, (double) b / kBands), f1 = 20.0 * std::pow(1000.0, (double) (b + 1) / kBands);
            const int i0 = juce::jlimit(1, N / 2 - 1, (int) (f0 / sr * N)), i1 = juce::jlimit(i0 + 1, N / 2, (int) std::ceil(f1 / sr * N));
            double m = 0; for (int i = i0; i < i1; ++i) m = std::max(m, std::abs(a[(size_t) i]));
            const float db = (float) (20.0 * std::log10(m / (N * 0.25) + 1e-9));
            bands[b] = juce::jmax(db, bands[b] - 2.5f);
        }
        repaint();
    }
    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const auto r = getLocalBounds().toFloat();
        g.setColour(pal.line);
        for (float f : {100.0f, 1000.0f, 10000.0f}) g.fillRect(xFor(f), r.getY(), 1.0f, r.getHeight());
        g.setFont(lk.font(11.5f, 0)); g.setColour(pal.muted);
        g.drawText("100", (int) xFor(100.0f) + 4, getHeight() - 15, 40, 12, juce::Justification::centredLeft, false);
        g.drawText("1k", (int) xFor(1000.0f) + 4, getHeight() - 15, 40, 12, juce::Justification::centredLeft, false);
        g.drawText("10k", (int) xFor(10000.0f) + 4, getHeight() - 15, 40, 12, juce::Justification::centredLeft, false);
        juce::Path sp; sp.startNewSubPath(r.getX(), r.getBottom());
        for (int b = 0; b < kBands; ++b) sp.lineTo(r.getX() + r.getWidth() * ((float) b + 0.5f) / kBands, r.getBottom() - r.getHeight() * juce::jlimit(0.0f, 1.0f, (bands[b] + 84.0f) / 84.0f));
        sp.lineTo(r.getRight(), r.getBottom()); sp.closeSubPath();
        g.setColour(pal.muted.withAlpha(0.22f)); g.fillPath(sp);

        const bool on = proc.raw(fintrance::pFltOn)->load() > 0.5f;
        const int type = (int) proc.raw(fintrance::pFltType)->load();
        const bool two = type == 1 || type == 3 || type == 5;
        const float cutN = proc.engine.dispVoices.load() > 0 ? proc.engine.dispCutoff.load() : fintrance::paramDef(fintrance::pFltCutoff).toNorm(proc.raw(fintrance::pFltCutoff)->load());
        const float fc = fintrance::paramDef(fintrance::pFltCutoff).fromNorm(cutN);
        float q = 0.707f * std::pow(42.0f, proc.raw(fintrance::pFltRes)->load()); if (two) q = std::pow(q, 0.62f);
        const float k = 1.0f / q;
        juce::Path curve;
        for (int i = 0; i <= 160; ++i) {
            const float f = 20.0f * std::pow(1000.0f, (float) i / 160.0f), w = f / fc;
            const std::complex<float> s(0.0f, w), den = s * s + k * s + 1.0f;
            std::complex<float> h;
            switch (type) { case 0: case 1: h = 1.0f / den; break; case 2: case 3: h = s / den; break; case 4: case 5: h = s * s / den; break; default: h = (s * s + 1.0f) / den; break; }
            float db = 20.0f * std::log10(std::abs(h) + 1e-6f); if (two) db *= 2.0f;
            const float y = r.getY() + r.getHeight() * juce::jlimit(0.0f, 1.0f, (30.0f - db) / 78.0f);
            if (i == 0) curve.startNewSubPath(r.getX(), y); else curve.lineTo(r.getX() + r.getWidth() * (float) i / 160.0f, y);
        }
        g.setColour(pal.text.withAlpha(on ? 1.0f : 0.3f)); g.strokePath(curve, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved));
        g.setColour(pal.mod.withAlpha(on ? 0.9f : 0.3f)); g.fillRect(xFor(fc) - 0.5f, r.getY(), 1.0f, r.getHeight());
    }
    void mouseDown(const juce::MouseEvent& e) override { proc.param(fintrance::pFltCutoff)->beginChangeGesture(); proc.param(fintrance::pFltRes)->beginChangeGesture(); mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override {
        proc.param(fintrance::pFltCutoff)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, (float) e.x / (float) getWidth()));
        proc.param(fintrance::pFltRes)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, 1.0f - (float) e.y / (float) getHeight()));
    }
    void mouseUp(const juce::MouseEvent&) override { proc.param(fintrance::pFltCutoff)->endChangeGesture(); proc.param(fintrance::pFltRes)->endChangeGesture(); }
private:
    static constexpr int kBands = 72;
    float xFor(float hz) const { return (float) getWidth() * std::log(hz / 20.0f) / std::log(1000.0f); }
    FinTranceProcessor& proc; float bands[kBands] = {};
};

class EnvView : public juce::Component {
public:
    explicit EnvView(FinTranceProcessor& p) : proc(p) { setTitle("Envelope shape"); }
    int env = 0;
    void tick() {
        float v[5] = {proc.raw(fintrance::envParam(env, 0))->load(), proc.raw(fintrance::envParam(env, 1))->load(), proc.raw(fintrance::envParam(env, 2))->load(), proc.raw(fintrance::envParam(env, 3))->load(), proc.engine.dispEnv[env].load()};
        bool ch = shownEnv != env; for (int i = 0; i < 5; ++i) if (std::abs(v[i] - shown[i]) > 1e-4f) { ch = true; shown[i] = v[i]; }
        shownEnv = env; if (ch) repaint();
    }
    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const auto r = getLocalBounds().toFloat().reduced(8.0f, 8.0f);
        const float a = shown[0], d = shown[1], s = shown[2], rel = shown[3];
        auto wid = [](float t) { return std::pow(t, 0.3f); };
        const float wa = wid(a), wd = wid(d), wr = wid(rel), hold = 0.9f, total = wa + wd + wr + hold;
        juce::Path p; p.startNewSubPath(r.getX(), r.getBottom());
        auto X = [&](float u) { return r.getX() + r.getWidth() * u / total; };
        auto Y = [&](float lv) { return r.getBottom() - r.getHeight() * lv; };
        for (int i = 1; i <= 24; ++i) { const float t = (float) i / 24.0f; p.lineTo(X(wa * t), Y(juce::jmin(1.0f, 1.2f * (1.0f - std::exp(-t * 1.7918f))))); }
        for (int i = 1; i <= 24; ++i) { const float t = (float) i / 24.0f; p.lineTo(X(wa + wd * t), Y(s + (1.0f - s) * std::exp(-4.605f * t))); }
        p.lineTo(X(wa + wd + hold), Y(s));
        for (int i = 1; i <= 24; ++i) { const float t = (float) i / 24.0f; p.lineTo(X(wa + wd + hold + wr * t), Y(s * std::exp(-4.605f * t))); }
        juce::Path fill = p; fill.lineTo(r.getRight(), r.getBottom()); fill.closeSubPath();
        g.setColour(pal.mod.withAlpha(0.10f)); g.fillPath(fill);
        g.setColour(pal.line); g.fillRect(X(wa), r.getY(), 1.0f, r.getHeight()); g.fillRect(X(wa + wd), r.getY(), 1.0f, r.getHeight()); g.fillRect(X(wa + wd + hold), r.getY(), 1.0f, r.getHeight());
        g.setColour(pal.text); g.strokePath(p, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved));
        // live level of the newest voice
        const float lv = shown[4];
        if (lv > 0.001f) { g.setColour(pal.mod); g.fillRect(r.getX(), Y(lv) - 0.5f, r.getWidth(), 1.0f); g.fillRect(r.getRight() - 3.0f, Y(lv) - 3.0f, 6.0f, 6.0f); }
    }
private:
    FinTranceProcessor& proc; float shown[5] = {-1, -1, -1, -1, -1}; int shownEnv = -1;
};

class LfoView : public juce::Component {
public:
    explicit LfoView(FinTranceProcessor& p) : proc(p) { setTitle("LFO shape"); }
    int lfo = 0;
    void tick() { repaint(); }
    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        const auto r = getLocalBounds().toFloat().reduced(8.0f, 10.0f);
        const int shape = (int) proc.raw(fintrance::lfoParam(lfo, fintrance::lShape))->load();
        const double phase = proc.engine.dispLfoPhase[lfo].load(), cyc = std::floor(phase);
        g.setColour(pal.line); g.fillRect(r.getX(), r.getCentreY() - 0.5f, r.getWidth(), 1.0f);
        juce::Path p;
        for (int i = 0; i <= 200; ++i) {
            const float v = fintrance::lfoShape(shape, cyc + (double) i / 200.0 * 0.9999, 77u + (uint32_t) lfo);
            const float x = r.getX() + r.getWidth() * (float) i / 200.0f, y = r.getCentreY() - v * r.getHeight() * 0.5f;
            if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
        }
        g.setColour(pal.text); g.strokePath(p, juce::PathStrokeType(2.0f));
        const float fr = (float) (phase - cyc), v = fintrance::lfoShape(shape, phase, 77u + (uint32_t) lfo);
        const float x = r.getX() + r.getWidth() * fr, y = r.getCentreY() - v * r.getHeight() * 0.5f;
        g.setColour(pal.mod); g.fillRect(x - 0.5f, r.getY(), 1.0f, r.getHeight()); g.fillRect(x - 3.5f, y - 3.5f, 7.0f, 7.0f);
    }
private:
    FinTranceProcessor& proc;
};

// Output waveform and peak meters for the header.
class ScopeView : public juce::Component {
public:
    explicit ScopeView(FinTranceProcessor& p) : proc(p) { setTitle("Output"); }
    void tick() { repaint(); }
    void paint(juce::Graphics& g) override {
        const auto& pal = Look::of(*this).pal;
        auto r = getLocalBounds().toFloat();
        auto meters = r.removeFromRight(14.0f); r.removeFromRight(8.0f);
        const int mask = FinTranceProcessor::kScopeSize - 1, n = 600, w = proc.scopeWrite.load();
        int start = w - n - 1;
        for (int back = 0; back < 1400; ++back) { // steady picture: start on a rising zero crossing
            const int i = w - n - 1 - back;
            if (proc.scope[(i - 1) & mask] <= 0.0f && proc.scope[i & mask] > 0.0f) { start = i; break; }
        }
        g.setColour(pal.line); g.fillRect(r.getX(), r.getCentreY() - 0.5f, r.getWidth(), 1.0f);
        juce::Path p;
        for (int i = 0; i < n; ++i) {
            const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1), y = r.getCentreY() - juce::jlimit(-1.0f, 1.0f, proc.scope[(start + i) & mask] * 1.6f) * r.getHeight() * 0.5f;
            if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
        }
        g.setColour(pal.text); g.strokePath(p, juce::PathStrokeType(1.25f));
        for (int c = 0; c < 2; ++c) {
            const float lv = (c == 0 ? proc.meterL : proc.meterR).load(), db = 20.0f * std::log10(lv + 1e-6f), h = juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
            const juce::Rectangle<float> bar(meters.getX() + (float) c * 8.0f, meters.getY(), 6.0f, meters.getHeight());
            g.setColour(pal.line); g.fillRect(bar);
            g.setColour(lv >= 1.0f ? pal.a : pal.text); g.fillRect(bar.withTop(bar.getBottom() - bar.getHeight() * h));
        }
    }
private:
    FinTranceProcessor& proc;
};

} // namespace ui
