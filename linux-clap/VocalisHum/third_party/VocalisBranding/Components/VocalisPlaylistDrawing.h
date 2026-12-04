// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../Branding/VocalisColours.h"
#include "../Branding/VocalisTypography.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Behaviour-neutral drawing primitives extracted from Vocalis Playlist's
// editor and SuiteLook. Keep these as drawing helpers so plugin behaviour,
// parameter IDs, and control ownership remain with each plugin.
namespace vocalis::components
{
inline void drawPlaylistPanel(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    g.setColour(Colours::black);
    g.fillRoundedRectangle(r.expanded(3), 10);
    {
        Graphics::ScopedSaveState save(g);
        Path clip;
        clip.addRoundedRectangle(r, 8);
        g.reduceClipRegion(clip);
        g.setGradientFill(vocalis::branding::smoothBlueGradient(r));
        g.fillRect(r);
    }
    g.setColour(vocalis::branding::panelBorder);
    g.drawRoundedRectangle(r, 8, 1.5f);
    g.setColour(vocalis::branding::deepNavy);
    g.drawRoundedRectangle(r.reduced(1.7f), 7, 1.3f);
    g.setColour(vocalis::branding::blueHighlight.withAlpha(.5f));
    g.drawRoundedRectangle(r.reduced(3), 6, .9f);
}

inline void drawPlaylistReadout(juce::Graphics &g, juce::Rectangle<float> r,
                                const juce::String &value, float size = 18.f)
{
    g.setColour(juce::Colour(0xff090f1b));
    g.fillRoundedRectangle(r, 5);
    g.setColour(vocalis::branding::border);
    g.drawRoundedRectangle(r, 5, .9f);
    g.setColour(vocalis::branding::primaryText);
    g.setFont(vocalis::branding::options(size));
    g.drawText(value, r, juce::Justification::centred, false);
}

inline void drawPlaylistButtonBackground(juce::Graphics &g, juce::Button &b,
                                         bool over, bool down, bool useToggleHighlight = true)
{
    using namespace juce;
    auto r = b.getLocalBounds().toFloat().reduced(3, 4);
    const bool selected = useToggleHighlight && b.getToggleState();
    g.setColour(Colours::black.withAlpha(.8f));
    g.fillRoundedRectangle(r.translated(0, 3), 6);
    g.setGradientFill(ColourGradient(Colour(over ? 0xff254d69 : 0xff193b55), r.getTopLeft(),
                                     Colour(down ? 0xff173c59 : 0xff020e1b), r.getBottomLeft(), false));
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

inline void drawPlaylistButtonText(juce::Graphics &g, juce::TextButton &b)
{
    g.setColour(vocalis::branding::primaryText);
    g.setFont(vocalis::branding::font(vocalis::branding::TextRole::Button, 23.f));
    g.drawText(b.getButtonText(), b.getLocalBounds().reduced(4), juce::Justification::centred, false);
}

inline void drawPlaylistComboBox(juce::Graphics &g, int width, int height)
{
    using namespace juce;
    auto r = Rectangle<float>(.5f, .5f, float(width) - 1.f, float(height) - 1.f);
    g.setColour(Colour(0xff050d1a));
    g.fillRoundedRectangle(r, 5.f);
    g.setColour(Colour(0xffb4c5d3));
    g.drawRoundedRectangle(r, 5.f, 1.6f);
    g.setColour(Colours::white.withAlpha(.27f));
    g.drawRoundedRectangle(r.reduced(2.f), 4.f, .7f);
    Path arrow;
    arrow.startNewSubPath(float(width - 26), float(height / 2 - 3));
    arrow.lineTo(float(width - 20), float(height / 2 + 3));
    arrow.lineTo(float(width - 14), float(height / 2 - 3));
    g.setColour(vocalis::branding::secondaryText);
    g.strokePath(arrow, PathStrokeType(1.5f));
}

inline void drawPlaylistCheckToggle(juce::Graphics &g, juce::ToggleButton &button,
                                    bool over, bool down)
{
    using namespace juce;
    drawPlaylistButtonBackground(g, button, over, down);
    auto bounds = button.getLocalBounds().toFloat();
    Rectangle<float> check{bounds.getX() + 12.f, bounds.getCentreY() - 7.f, 14.f, 14.f};
    g.setColour(Colour(0xff07111a));
    g.fillRoundedRectangle(check, 2.f);
    g.setColour(button.getToggleState() ? Colour(0xff00dfff) : Colour(0xff7795a9));
    g.drawRoundedRectangle(check, 2.f, 1.2f);
    if (button.getToggleState())
    {
        Path mark;
        mark.startNewSubPath(check.getX() + 3.f, check.getCentreY());
        mark.lineTo(check.getX() + 6.f, check.getBottom() - 3.f);
        mark.lineTo(check.getRight() - 2.f, check.getY() + 3.f);
        g.setColour(Colour(0xffc7faff));
        g.strokePath(mark, PathStrokeType(1.8f, PathStrokeType::curved,
                                          PathStrokeType::rounded));
    }
    bounds.removeFromLeft(34.f);
    g.setColour(vocalis::branding::primaryText);
    g.setFont(vocalis::branding::font(vocalis::branding::TextRole::Button, 15.f));
    g.drawText(button.getButtonText(), bounds, Justification::centredLeft, false);
}

// Compact Playlist-style status lamp for independent processing enables.
// The engine toggle stays in the button's existing APVTS attachment.
inline void drawPlaylistEngineButtonText(juce::Graphics &g, juce::TextButton &b)
{
    using namespace juce;
    auto bounds = b.getLocalBounds().toFloat();
    const auto lamp = bounds.getX() + 24.f;
    const auto cy = bounds.getCentreY();
    const auto colour = b.getToggleState() ? Colour(0xff53ff13) : Colour(0xff71808d);
    g.setColour(colour.withAlpha(.18f));
    g.fillEllipse(lamp - 9.f, cy - 9.f, 18.f, 18.f);
    g.setColour(Colour(0xff071019));
    g.fillEllipse(lamp - 6.f, cy - 6.f, 12.f, 12.f);
    g.setGradientFill(ColourGradient(b.getToggleState() ? Colour(0xffd6ffab) : Colour(0xff89949b),
                                     lamp - 4.f, cy - 4.f,
                                     b.getToggleState() ? Colour(0xff29e800) : Colour(0xff313e47),
                                     lamp + 4.f, cy + 4.f, false));
    g.fillEllipse(lamp - 4.f, cy - 4.f, 8.f, 8.f);
    bounds.removeFromLeft(43.f);
    g.setColour(vocalis::branding::primaryText);
    g.setFont(vocalis::branding::font(vocalis::branding::TextRole::Button, 21.f));
    g.drawText(b.getButtonText(), bounds, Justification::centred, false);
}

// Playlist's two-colour segmented peak meter, scaled to the supplied well.
// Input is the same linear peak value already used by the host editor.
inline void drawPlaylistMeter(juce::Graphics &g, juce::Rectangle<float> well, float peak)
{
    using namespace juce;
    drawPlaylistReadout(g, well, {}, 12.f);
    const float factor = jmin(well.getHeight() / 402.f, well.getWidth() / 48.f);
    const float segmentW = 20.f * factor;
    const float segmentH = 12.f * factor;
    const float gap = 3.5f * factor;
    const float x = well.getCentreX() - segmentW * .5f;
    const float level = 20.f * std::log10(std::max(peak, 1.0e-6f));
    for (int i = 0; i < 23; ++i)
    {
        const float y = well.getBottom() - (i + 1) * (segmentH + gap) + gap;
        const bool on = level >= -60.f + i * 60.f / 22.f;
        const auto colour = i > 20 ? Colours::red : i > 17 ? Colours::yellow : Colour(0xff00ffc3);
        g.setColour(on ? colour : colour.darker(3));
        g.fillRoundedRectangle(x, y, segmentW, segmentH, jmax(1.f, factor));
        if (on)
        {
            g.setColour(colour.withAlpha(.14f));
            g.fillRoundedRectangle(x - factor * 3, y - factor * 2,
                                   segmentW + factor * 6, segmentH + factor * 4, factor * 2);
        }
    }
}
} // namespace vocalis::components
