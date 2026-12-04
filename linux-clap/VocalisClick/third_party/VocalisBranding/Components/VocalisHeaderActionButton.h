// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Branding/VocalisTypography.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace vocalis::components
{
/**
    Shared, Playlist-derived header action button.

    Configure the logical editor scale with setReferenceScale() after layout.
    At Vocalis Playlist's 960x640 default size the reference scale is 0.625.
    Other canvases compensate their local drawing units so the displayed
    hardware, typography and LED match that reference at the same UI scale.
*/
class VocalisHeaderActionButton final : public juce::TextButton
{
  public:
    explicit VocalisHeaderActionButton(const juce::String &label = "BYPASS")
        : juce::TextButton(label)
    {
        setTitle(label);
        setWantsKeyboardFocus(true);
    }

    void setReferenceScale(float horizontalScale, float verticalScale) noexcept
    {
        scaleX = 0.625f / juce::jmax(horizontalScale, 0.001f);
        scaleY = 0.625f / juce::jmax(verticalScale, 0.001f);
        repaint();
    }

    void setStatusLedVisible(bool shouldShow) noexcept
    {
        showStatusLed = shouldShow;
        repaint();
    }

    void paintButton(juce::Graphics &g, bool highlighted, bool down) override
    {
        const float opacity = isEnabled() ? 1.0f : 0.48f;
        g.setOpacity(opacity);
        drawSurface(g, highlighted, down);
        drawLabelAndLed(g);
        g.setOpacity(1.0f);

        if (hasKeyboardFocus(true))
        {
            auto b = getLocalBounds().toFloat();
            g.setColour(juce::Colour(0xffbca7fa).withAlpha(0.72f));
            g.drawRoundedRectangle(b.reduced(1.5f * scaleX, 1.5f * scaleY),
                                   5.0f * (scaleX + scaleY) * 0.5f, 0.8f);
        }
    }

  private:
    float scaleX = 1.0f, scaleY = 1.0f;
    bool showStatusLed = true;

    void drawSurface(juce::Graphics &g, bool over, bool pressed)
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat().reduced(3.0f * scaleX, 4.0f * scaleY);
        const auto radius = 5.0f * (scaleX + scaleY) * 0.5f;
        g.setColour(Colours::black.withAlpha(0.8f));
        g.fillRoundedRectangle(r.translated(0.0f, 3.0f * scaleY), radius + scaleY);
        g.setGradientFill(ColourGradient(Colour(over ? 0xff254d69 : 0xff193b55), r.getTopLeft(),
                                         Colour(pressed ? 0xff173c59 : 0xff020e1b),
                                         r.getBottomLeft(), false));
        g.fillRoundedRectangle(r, radius);
        g.setColour(getToggleState() ? Colour(0xff00dfff) : Colour(0xff7795a9));
        g.drawRoundedRectangle(r, radius, (getToggleState() ? 2.8f : 1.2f) * scaleY);
        g.setColour(Colours::white.withAlpha(0.25f));
        g.drawRoundedRectangle(r.reduced(3.0f * scaleX, 3.0f * scaleY),
                               3.0f * scaleY, 1.0f * scaleY);
        if (getToggleState())
        {
            g.setColour(Colour(0xff00baff).withAlpha(0.16f));
            g.fillRoundedRectangle(r.reduced(3.0f * scaleX, 3.0f * scaleY),
                                   3.0f * scaleY);
        }
    }

    void drawLabelAndLed(juce::Graphics &g)
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat();
        if (showStatusLed)
        {
            const Point<float> c{r.getRight() - 15.0f * scaleX, r.getCentreY()};
            // Playlist's existing state mapping is retained: its inactive
            // state is red and its enabled bypass state is green.
            const auto led = getToggleState() ? Colour(0xff44f24f) : Colour(0xfff32f43);
            g.setColour(led.withAlpha(0.2f));
            g.fillEllipse(c.x - 8.0f * scaleX, c.y - 8.0f * scaleY,
                          16.0f * scaleX, 16.0f * scaleY);
            g.setColour(Colour(0xff020913));
            g.fillEllipse(c.x - 5.0f * scaleX, c.y - 5.0f * scaleY,
                          10.0f * scaleX, 10.0f * scaleY);
            g.setGradientFill(ColourGradient(led.brighter(0.35f), c.x - 3.0f * scaleX,
                                             c.y - 3.0f * scaleY, led.darker(0.2f),
                                             c.x + 3.0f * scaleX, c.y + 3.0f * scaleY, false));
            g.fillEllipse(c.x - 3.0f * scaleX, c.y - 3.0f * scaleY,
                          6.0f * scaleX, 6.0f * scaleY);

            r.removeFromRight(25.0f * scaleX);
            r.removeFromLeft(3.0f * scaleX);
        }
        g.setColour(Colour(0xffd5deed));
        g.setFont(vocalis::branding::font(vocalis::branding::TextRole::Button,
                                          22.0f * scaleY));
        g.drawText(getButtonText(), r, Justification::centred, false);
    }
};
} // namespace vocalis::components
