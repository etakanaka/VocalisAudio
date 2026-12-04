#include "Components/VocalisHeaderBranding.h"
#include "Components/VocalisAnalogueDial.h"
#include "Components/VocalisVoiceValueBox.h"
/* Copyright (C) 2026 Enos Takanaka; AI-assisted using OpenAI Codex.
   SPDX-License-Identifier: AGPL-3.0-or-later. Derived from attributed SuiteLook. */
#pragma once
#include "SuiteLook.h"
class PlaylistLook final : public vocalis::design::SuiteLook
{
  public:
    PlaylistLook() : SuiteLook(true) {}
    juce::Font getLabelFont(juce::Label &label) override
    {
        if (dynamic_cast<juce::ComboBox *>(label.getParentComponent()))
            return juce::Font(vocalis::branding::options(24));
        if (dynamic_cast<juce::Slider *>(label.getParentComponent()))
            return juce::Font(vocalis::branding::options(25)); // Match numeric painting while editing too.
        return label.getFont();                       // Honour the Settings label's explicit size.
    }
    juce::Font getComboBoxFont(juce::ComboBox &) override
    {
        return juce::Font(vocalis::branding::options(24));
    }
    juce::Font getPopupMenuFont() override
    {
        return juce::Font(vocalis::branding::options(24));
    }
    void positionComboBoxText(juce::ComboBox &box, juce::Label &label) override
    {
        label.setBounds(8, 0, box.getWidth() - 42, box.getHeight());
        label.setFont(getComboBoxFont(box));
        label.setBorderSize(juce::BorderSize<int>(0));
        label.setMinimumHorizontalScale(1.f);
    }
    juce::Slider::SliderLayout getSliderLayout(juce::Slider &s) override
    {
        if (s.getName() == "vp_tone")
            return {{0, 0, s.getWidth(), s.getHeight() - 30},
                    {9, s.getHeight() - 28, s.getWidth() - 18, 28}};
        if (s.isRotary())
            return {{0, 0, s.getWidth(), s.getHeight()}, {}};
        if (s.getName() == "vp_output")
            return {{0, 0, 0, 0}, {0, 0, s.getWidth(), 44}};
        if (s.getName() == "vp_threshold")
            return {{48, 12, s.getWidth() - 224, s.getHeight() - 24},
                    {s.getWidth() - 128, (s.getHeight() - 56) / 2, 125, 56}};
        return {{12, 9, s.getWidth() - 162, s.getHeight() - 18},
                {s.getWidth() - 128, 4, 125, s.getHeight() - 8}};
    }
    void drawRotarySlider(juce::Graphics &g, int x, int y, int w, int h, float pos, float start,
                          float end, juce::Slider &s) override
    {
        juce::Graphics::ScopedSaveState save(g);
        if (!s.isEnabled())
            g.setOpacity(.45f);
        if (s.getName() == "vp_tone")
            vocalis::components::drawVoiceGraduatedDial(g, {float(x), float(y), float(w), float(h)}, pos, start, end, s, {});
        else
            SuiteLook::drawRotarySlider(g, x, y, w, h, pos, start, end, s);
    }
    void drawLabel(juce::Graphics &g, juce::Label &l) override
    {
        if (dynamic_cast<juce::Slider *>(l.getParentComponent()) && !l.isBeingEdited())
        {
            if (l.getParentComponent()->getName() == "vp_tone")
            {
                vocalis::components::drawVoiceRotaryValueBox(g, l.getLocalBounds().toFloat(), l.getText());
                return;
            }
            vocalis::design::Suite::readout(g, l.getLocalBounds().toFloat(), l.getText(), 25);
            return;
        }
        SuiteLook::drawLabel(g, l);
    }
    void drawButtonBackground(juce::Graphics &g, juce::Button &b, const juce::Colour &, bool over,
                              bool down) override
    {
        using namespace juce;
        auto r = b.getLocalBounds().toFloat().reduced(3, 4);
        bool selected = b.getToggleState();
        g.setColour(Colours::black.withAlpha(.8f));
        g.fillRoundedRectangle(r.translated(0, 3), 6);
        g.setGradientFill(ColourGradient(Colour(over ? 0xff254d69 : 0xff193b55), r.getTopLeft(),
                                         Colour(down ? 0xff173c59 : 0xff020e1b), r.getBottomLeft(),
                                         false));
        g.fillRoundedRectangle(r, 5);
        g.setColour(selected ? Colour(0xff00dfff) : Colour(0xff7795a9));
        g.drawRoundedRectangle(r, 5, selected ? 2.8f : 1.2f);
        g.setColour(Colours::white.withAlpha(.25f));
        g.drawRoundedRectangle(r.reduced(3), 3, 1);
        if (selected)
        {
            g.setColour(Colour(0xff00baff).withAlpha(.16f));
            g.fillRoundedRectangle(r.reduced(3), 3);
        }
    }
    void drawButtonText(juce::Graphics &g, juce::TextButton &b, bool over, bool down) override
    {
        if (b.getName() == "vv_bypass")
        {
            auto r = b.getLocalBounds().toFloat();
            auto c = juce::Point<float>(r.getRight() - 15, r.getCentreY());
            auto colour =
                b.getToggleState() ? juce::Colour(0xff44f24f) : juce::Colour(0xfff32f43);
            g.setColour(colour.withAlpha(.2f));
            g.fillEllipse(c.x - 8, c.y - 8, 16, 16);
            g.setColour(juce::Colour(0xff020913));
            g.fillEllipse(c.x - 5, c.y - 5, 10, 10);
            g.setGradientFill(juce::ColourGradient(colour.brighter(.35f), c.x - 3, c.y - 3,
                                                   colour.darker(.2f), c.x + 3, c.y + 3,
                                                   false));
            g.fillEllipse(c.x - 3, c.y - 3, 6, 6);
            r.removeFromRight(25);
            r.removeFromLeft(3);
            vocalis::design::Suite::label(g, b.getButtonText(), r, 22);
            return;
        }
        auto r = b.getLocalBounds().toFloat();
        if (b.getButtonText() == "ON" || b.getButtonText() == "OFF")
        {
            vocalis::design::Suite::led(g, {29, r.getCentreY()}, b.getToggleState(),
                                        juce::Colour(0xff00dfff));
            r.removeFromLeft(43);
        }
        auto text = b.getButtonText();
        float size = (text.startsWith("-") && text.length() == 3) ? 30.f
                     : (text == "+" || text == "-")               ? 42.f
                                                                  : 23.f;
        vocalis::design::Suite::label(g, text, r, size);
    }
    void drawLinearSlider(juce::Graphics &g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider &s) override
    {
        using namespace juce;
        if (w <= 0 || h <= 0)
            return;
        auto r = Rectangle<float>(float(x), float(y + h / 2 - 7), float(w), 14);
        g.setColour(Colour(0xff020b13));
        g.fillRoundedRectangle(r.expanded(6, 10), 5);
        g.setColour(Colour(0xff43738e));
        g.drawRoundedRectangle(r.expanded(6, 10), 5, 1.4f);
        g.setColour(Colour(0xff1d3342));
        g.fillRoundedRectangle(r, 2);
        g.setColour(Colour(0xff008dff));
        g.fillRoundedRectangle(r.withWidth(jlimit(0.f, float(w), pos - x)), 2);
        if (s.getName() == "vp_threshold")
            drawRotarySlider(g, int(pos) - 50, int(r.getCentreY()) - 50, 100, 100, .5f, -2.4f, 2.4f,
                             s);
        else
        {
            g.setColour(Colour(0xffd6e3eb));
            g.fillRoundedRectangle(pos - 8, r.getY() - 4, 16, 22, 3);
        }
    }
};
