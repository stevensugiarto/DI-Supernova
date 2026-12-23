#pragma once
#include "Plugin.h"
using juce::Colour; namespace Colours = juce::Colours; using G = juce::Graphics;

inline void text(G& g, const juce::String& s, int x, int y, int w, int h, float size, Colour c = Colours::white) {
    g.setColour(c); g.setFont(juce::FontOptions(size, juce::Font::bold));
    g.drawText(s, x, y, w, h, juce::Justification::centred);
}
inline void metal(G& g, juce::Rectangle<float> r) {
    g.setGradientFill({ Colour(0xffeeeef2), r.getTopLeft(), Colour(0xff55565e), r.getBottomRight(), false });
    g.fillEllipse(r);
}

struct Look : juce::LookAndFeel_V4 {
    void drawRotarySlider(G& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override {
        auto r = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(5);
        const auto c = r.getCentre(); const float rad = r.getWidth() / 2, angle = a0 + pos * (a1 - a0);
        const bool ring = s.getName() == "output";
        if (ring) {
            for (auto end : { a1, angle }) {
                juce::Path p; p.addCentredArc(c.x, c.y, rad, rad, 0, a0, end, true);
                g.setColour(end == a1 ? Colour(0xff55555f) : Colours::white);
                g.strokePath(p, juce::PathStrokeType(6));
            }
            r = r.reduced(10);
            g.setColour(Colours::white); g.drawEllipse(r, 3);
        } else {
            g.setColour(Colours::black.withAlpha(0.5f)); g.fillEllipse(r.translated(2, 5));
            g.setGradientFill({ Colour(0xff45454d), r.getTopLeft(), Colour(0xff050507), r.getBottomRight(), false });
            g.fillEllipse(r);
        }
        g.setColour(Colours::white);
        const float len = r.getWidth() / 2;
        g.drawLine({ c.getPointOnCircumference(len * 0.55f, angle), c.getPointOnCircumference(len * 0.9f, angle) }, 4);
    }
};

struct Painted : juce::Button {
    std::function<void(G&, bool)> draw;
    Painted() : juce::Button({}) {}
    void paintButton(G& g, bool, bool) override { draw(g, getToggleState()); }
};

struct Panel : juce::Component, juce::Timer {
    Supernova& p; Look look; juce::Image art;
    juce::Slider fuzz, blend, gate, output;
    Painted destroy, foot, prev, next;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> a1, a2, a3, a4; std::unique_ptr<BA> a5, a6;

    Panel(Supernova& s) : p(s) {
        setSize(530, 770);
        auto knob = [this](juce::Slider& k, juce::Rectangle<int> r) {
            k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
            k.setPopupDisplayEnabled(true, false, this);
            k.setLookAndFeel(&look); k.setBounds(r); addAndMakeVisible(k);
        };
        knob(fuzz, { 155, 215, 82, 82 }); knob(blend, { 293, 215, 82, 82 });
        knob(gate, { 224, 300, 82, 82 }); knob(output, { 418, 590, 92, 92 });
        output.setName("output");
        a1 = std::make_unique<SA>(p.state, "fuzz", fuzz);   a2 = std::make_unique<SA>(p.state, "blend", blend);
        a3 = std::make_unique<SA>(p.state, "gate", gate);   a4 = std::make_unique<SA>(p.state, "output", output);
        for (auto* k : { &fuzz, &blend, &gate, &output })
            k->setNumDecimalPlacesToDisplay(0);

        destroy.draw = [](G& g, bool on) {
            metal(g, { 7, 17, 26, 26 });
            g.setColour(Colour(0xffd8d8de));
            g.drawLine(20, 30, 20, on ? 48.0f : 12.0f, 7);
            metal(g, { 14, on ? 42.0f : 5.0f, 12, 12 });
        };
        foot.draw = [](G& g, bool) { metal(g, { 2, 2, 62, 62 }); metal(g, { 58, 58, -50, -50 }); };
        prev.draw = [](G& g, bool) { text(g, "<", 0, 0, 40, 36, 20); };
        next.draw = [](G& g, bool) { text(g, ">", 0, 0, 40, 36, 20); };
        destroy.setClickingTogglesState(true); foot.setClickingTogglesState(true);
        destroy.setBounds(245, 205, 40, 60); foot.setBounds(232, 555, 66, 66);
        prev.setBounds(105, 712, 40, 36); next.setBounds(385, 712, 40, 36);
        for (auto* b : { &destroy, &foot, &prev, &next }) addAndMakeVisible(b);
        a5 = std::make_unique<BA>(p.state, "destroy", destroy);
        a6 = std::make_unique<BA>(p.state, "bypass", foot);
        prev.onClick = [this] { p.loadPreset(p.preset - 1); repaint(); };
        next.onClick = [this] { p.loadPreset(p.preset + 1); repaint(); };
        makeArt(); startTimerHz(15);
    }
    ~Panel() override { for (auto* k : { &fuzz, &blend, &gate, &output }) k->setLookAndFeel(nullptr); }
    void timerCallback() override { repaint(); }

    void makeArt() {
        art = juce::Image(juce::Image::ARGB, 1060, 1540, true);
        G g(art); g.addTransform(juce::AffineTransform::scale(2));
        juce::Random r(42);
        g.setGradientFill({ Colour(0xff252a33), 0, 0, Colour(0xff090a0e), 530, 770, false }); g.fillAll();
        g.setColour(Colour(0xff454c59));
        for (int y : { 90, 165, 690 }) g.fillRect(0, y, 530, 3);
        for (auto pt : { juce::Point<float>(16, 16), { 490, 16 }, { 16, 730 }, { 490, 730 } }) {
            metal(g, { pt.x, pt.y, 24, 24 });
            g.setColour(Colour(0xff22232a));
            g.fillRect(pt.x + 10, pt.y + 5, 4.0f, 14.0f); g.fillRect(pt.x + 5, pt.y + 10, 14.0f, 4.0f);
        }
        juce::Path body; body.addRoundedRectangle(140, 190, 250, 500, 14);
        g.saveState(); g.reduceClipRegion(body);
        g.fillAll(Colour(0xff07051a));
        auto glow = [&](float x, float y, float rad, Colour c) {
            g.setGradientFill({ c, x, y, c.withAlpha(0.0f), x + rad, y, true });
            g.fillEllipse(x - rad, y - rad, rad * 2, rad * 2);
        };
        for (int i = 0; i < 70; ++i) {
            const Colour c = i % 3 == 0 ? Colour(0xffff7a1a) : i % 3 == 1 ? Colour(0xffe0249a) : Colour(0xff6a2bd9);
            glow(140 + r.nextFloat() * 250, 690 - r.nextFloat() * r.nextFloat() * 320, 20 + r.nextFloat() * 50, c.withAlpha(0.4f));
        }
        for (int i = 0; i < 26; ++i) {   // semburan seperti api
            const float x = 140 + r.nextFloat() * 250, top = 340 + r.nextFloat() * 220;
            juce::Path f; f.startNewSubPath(x - 14, 700);
            f.quadraticTo(x - 20, (top + 700) / 2, x + r.nextFloat() * 30 - 15, top);
            f.quadraticTo(x + 20, (top + 700) / 2, x + 14, 700);
            g.setColour((i % 2 ? Colour(0xffff8a2a) : Colour(0xffd936b0)).withAlpha(0.28f)); g.fillPath(f);
        }
        for (int i = 0; i < 220; ++i) {
            const float d = 0.6f + r.nextFloat() * 1.6f;
            g.setColour(Colours::white.withAlpha(0.3f + r.nextFloat() * 0.6f));
            g.fillEllipse(140 + r.nextFloat() * 250, 190 + r.nextFloat() * 500, d, d);
        }
        glow(265, 560, 110, Colour(0x99fff0d0));
        g.restoreState();
        g.setColour(Colour(0xffb9bdd0)); g.strokePath(body, juce::PathStrokeType(2));
    }

    void paint(G& g) override {
        g.drawImage(art, getLocalBounds().toFloat());
        juce::Path crown;
        crown.addTriangle(150, 55, 157, 30, 167, 55); crown.addTriangle(155, 55, 169, 24, 183, 55);
        crown.addTriangle(171, 55, 181, 30, 188, 55); crown.addRectangle(150, 54, 38, 7);
        g.setColour(Colours::white); g.fillPath(crown);
        text(g, "CrownDSP", 195, 30, 190, 34, 32);
        for (int d : { 4, 2 }) text(g, "DI SUPERNOVA", 0, 108 + d, 530, 46, 44, Colour(0x55a86bff));
        text(g, "DI SUPERNOVA", 0, 108, 530, 46, 44);
        text(g, "FUZZ", 155, 296, 82, 18, 14); text(g, "BLEND", 293, 296, 82, 18, 14);
        text(g, "DESTROY", 225, 268, 80, 18, 13); text(g, "GATE", 224, 381, 82, 18, 14);
        text(g, "OUTPUT", 418, 570, 92, 18, 14);
        {
            G::ScopedSaveState save(g);
            g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, 365, 440));
            text(g, "N O V A", 285, 425, 160, 30, 26);
        }
        const bool on = ! foot.getToggleState();
        const Colour led(on ? 0xffbfe4ff : 0xff33415c);
        if (on) {
            g.setGradientFill({ led, 265, 525, led.withAlpha(0.0f), 295, 525, true });
            g.fillEllipse(235, 495, 60, 60);
        }
        g.setColour(led); g.fillEllipse(254, 514, 22, 22);
        g.drawLine(255, 495, 265, 478, 2); g.drawLine(265, 478, 275, 495, 2); g.drawLine(275, 495, 255, 495, 2);
        text(g, "CrownDSP", 140, 645, 250, 24, 17);
        g.setColour(Colour(0xcc14161c)); g.fillRoundedRectangle(155, 712, 220, 36, 12);
        text(g, p.presetName(), 155, 712, 220, 36, 17);
    }
};

class Editor : public juce::AudioProcessorEditor {
    Panel panel;
public:
    Editor(Supernova& p) : AudioProcessorEditor(p), panel(p) {
        addAndMakeVisible(panel);
        setResizable(true, true);
        setResizeLimits(371, 539, 1060, 1540);
        getConstrainer()->setFixedAspectRatio(530.0 / 770.0);
        setSize(530, 770);
    }
    void resized() override { panel.setTransform(juce::AffineTransform::scale((float) getWidth() / 530.0f)); }
};
