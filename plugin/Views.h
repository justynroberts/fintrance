// Live displays: wavetable loom, filter response over the output spectrum, envelope, LFO, scope.
#pragma once
#include "Ui.h"

namespace ui {

// Every frame of the table drawn as a thread, back to front, with the playing frame picked out.
class WavetableView : public juce::Component {
public:
    WavetableView(FinTranceProcessor& p, int oscIndex) : proc(p), osc(oscIndex) { setTitle(oscIndex == 0 ? "Osc A wavetable" : "Osc B wavetable"); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }

    void tick() {
        const auto* t = proc.displayTable(osc);
        const float pos = proc.engine.dispVoices.load() > 0 ? proc.engine.dispPos[osc].load() : proc.raw(fintrance::oscParam(osc, fintrance::oPos))->load();
        const float warp = proc.raw(fintrance::oscParam(osc, fintrance::oWarp))->load();
        const int mode = (int) proc.raw(fintrance::oscParam(osc, fintrance::oWarpMode))->load();
        const bool on = proc.raw(fintrance::oscParam(osc, fintrance::oOn))->load() > 0.5f;
        if (t != table || std::abs(pos - shownPos) > 0.0005f || !fintrance::same(warp, shownWarp) || mode != shownMode || on != shownOn) {
            if (t != table) cache = {};
            table = t; shownPos = pos; shownWarp = warp; shownMode = mode; shownOn = on; repaint();
        }
    }
    void themeChanged() { cache = {}; repaint(); }
    void resized() override { cache = {}; }

    void paint(juce::Graphics& g) override {
        const auto& lk = Look::of(*this); const auto& pal = lk.pal;
        if (table == nullptr) return;
        if (cache.isNull()) renderThreads(lk);
        g.setOpacity(shownOn ? 1.0f : 0.35f);
        g.drawImage(cache, getLocalBounds().toFloat());
        // the playing frame
        const int F = table->numFrames;
        const float fp = shownPos * (float) (F - 1);
        const int f0 = F > 1 ? juce::jmin((int) fp, F - 2) : 0;
        const float w = F > 1 ? fp - (float) f0 : 0.0f;
        const float* a = table->frame(kLevel, f0); const float* b = F > 1 ? table->frame(kLevel, f0 + 1) : a;
        juce::Path line;
        const Geo geo = geometry(1.0f - shownPos);
        for (int i = 0; i <= kPoints; ++i) {
            float ph = (float) i / (float) kPoints;
            if (shownMode == 1) { const float k = std::exp2(3.0f * shownWarp); ph = ph / (ph + k * (1.0f - ph)); }
            else if (shownMode == 2) { ph *= 1.0f + 7.0f * shownWarp; ph -= std::floor(ph); }
            const int idx = juce::jmin((int) (ph * 2048.0f), 2047);
            const float s = a[idx] + w * (b[idx] - a[idx]);
            const float x = geo.x0 + geo.w * (float) i / (float) kPoints, y = geo.y - s * geo.amp;
            if (i == 0) line.startNewSubPath(x, y); else line.lineTo(x, y);
        }
        const juce::Colour c = lk.role(osc == 0 ? Role::A : Role::B);
        juce::Path fill = line; fill.lineTo(geo.x0 + geo.w, geo.y); fill.lineTo(geo.x0, geo.y); fill.closeSubPath(); // filled about its own zero line
        g.setColour(c.withAlpha(shownOn ? 0.22f : 0.06f)); g.fillPath(fill);
        g.setColour(c.withAlpha(shownOn ? 1.0f : 0.4f)); g.strokePath(line, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        // frame read-out, bottom left
        g.setFont(lk.font(12.0f, 0)); g.setColour(pal.muted);
        g.drawText("frame " + juce::String(juce::roundToInt(fp) + 1) + " of " + juce::String(F), getWidth() - 148, 4, 140, 14, juce::Justification::centredRight, false);
    }

    void mouseDown(const juce::MouseEvent&) override { dragStart = proc.raw(fintrance::oscParam(osc, fintrance::oPos))->load(); proc.param(fintrance::oscParam(osc, fintrance::oPos))->beginChangeGesture(); }
    void mouseDrag(const juce::MouseEvent& e) override {
        proc.param(fintrance::oscParam(osc, fintrance::oPos))->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / (float) juce::jmax(40, getHeight() - 40)));
    }
    void mouseUp(const juce::MouseEvent&) override { proc.param(fintrance::oscParam(osc, fintrance::oPos))->endChangeGesture(); }

private:
    static constexpr int kPoints = 180, kLevel = 3; // level 3 keeps 128 harmonics: enough for a drawing, no jaggies
    struct Geo { float x0, w, y, amp; };
    Geo geometry(float depth /*0 back, 1 front*/) const {
        const float W = (float) getWidth(), H = (float) getHeight(), pad = 8.0f, skew = W * 0.17f, amp = H * 0.2f;
        return {pad + (1.0f - depth) * skew, W - 2.0f * pad - skew, pad + amp + depth * (H - 2.0f * pad - 2.0f * amp), amp};
    }
    void renderThreads(const Look& lk) {
        const Palette& pal = lk.pal;
        const float scale = 2.0f;
        cache = juce::Image(juce::Image::ARGB, juce::jmax(1, (int) ((float) getWidth() * scale)), juce::jmax(1, (int) ((float) getHeight() * scale)), true);
        juce::Graphics g(cache); g.addTransform(juce::AffineTransform::scale(scale));
        const int F = table->numFrames, K = juce::jmin(F, 32);
        const juce::Colour dye = lk.role(osc == 0 ? Role::A : Role::B);
        for (int i = 0; i < K; ++i) {
            const float depth = K > 1 ? (float) i / (float) (K - 1) : 1.0f;
            const int f = K > 1 ? juce::roundToInt((1.0f - depth) * (float) (F - 1)) : 0;
            const float* s = table->frame(kLevel, f);
            const Geo geo = geometry(depth);
            juce::Path line;
            for (int p = 0; p <= kPoints; ++p) {
                const float x = geo.x0 + geo.w * (float) p / (float) kPoints, y = geo.y - s[juce::jmin(p * 2048 / kPoints, 2047)] * geo.amp;
                if (p == 0) line.startNewSubPath(x, y); else line.lineTo(x, y);
            }
            juce::Path fill = line; fill.lineTo(geo.x0 + geo.w, geo.y + geo.amp + 2.0f); fill.lineTo(geo.x0, geo.y + geo.amp + 2.0f); fill.closeSubPath();
            g.setColour(pal.bg); g.fillPath(fill); // nearer threads hide the ones behind
            // far threads sit back in the ground colour, near ones take on the oscillator's dye
            g.setColour(pal.line.interpolatedWith(pal.muted, 0.2f + depth * 0.5f).interpolatedWith(dye, depth * 0.35f)); g.strokePath(line, juce::PathStrokeType(1.0f));
        }
    }
    FinTranceProcessor& proc; int osc;
    const fintrance::Wavetable* table = nullptr;
    juce::Image cache;
    float shownPos = -1, shownWarp = -1, dragStart = 0; int shownMode = -1; bool shownOn = true;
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
        g.setColour(pal.woad.withAlpha(on ? 0.9f : 0.3f)); g.fillRect(xFor(fc) - 0.5f, r.getY(), 1.0f, r.getHeight());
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
        g.setColour(pal.woad.withAlpha(0.10f)); g.fillPath(fill);
        g.setColour(pal.line); g.fillRect(X(wa), r.getY(), 1.0f, r.getHeight()); g.fillRect(X(wa + wd), r.getY(), 1.0f, r.getHeight()); g.fillRect(X(wa + wd + hold), r.getY(), 1.0f, r.getHeight());
        g.setColour(pal.text); g.strokePath(p, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved));
        // live level of the newest voice
        const float lv = shown[4];
        if (lv > 0.001f) { g.setColour(pal.woad); g.fillRect(r.getX(), Y(lv) - 0.5f, r.getWidth(), 1.0f); g.fillRect(r.getRight() - 3.0f, Y(lv) - 3.0f, 6.0f, 6.0f); }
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
        g.setColour(pal.woad); g.fillRect(x - 0.5f, r.getY(), 1.0f, r.getHeight()); g.fillRect(x - 3.5f, y - 3.5f, 7.0f, 7.0f);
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
            g.setColour(lv >= 1.0f ? pal.madder : pal.text); g.fillRect(bar.withTop(bar.getBottom() - bar.getHeight() * h));
        }
    }
private:
    FinTranceProcessor& proc;
};

} // namespace ui
