// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../Branding/VocalisColours.h"
#include <juce_gui_basics/juce_gui_basics.h>

// The canonical silver fader artwork from Vocalis Clean, extracted as a
// drawing-only helper. The caller continues to own slider values and ranges.
namespace vocalis::components
{
inline void drawCanonicalSilverFader(juce::Graphics &g, juce::Slider &slider,
                                    float sliderPosition, float hardwareScale = 1.f)
{
    using namespace juce;
    const float s = hardwareScale;
    const auto bounds = slider.getLocalBounds().toFloat();
    const float centreX = bounds.getCentreX();
    const float top = 3.f;
    const float bottom = bounds.getBottom() - 3.f;
    Rectangle<float> rail{centreX - 33.f * s, top, 66.f * s, bottom - top};
    g.setColour(Colour(0xff020911));
    g.fillRoundedRectangle(rail, 10.f * s);
    g.setColour(Colour(0xff536d80));
    g.drawRoundedRectangle(rail, 10.f * s, 2.2f * s);
    g.setColour(Colour(0xff0a1520));
    g.fillRoundedRectangle(rail.reduced(5.f * s, 5.f), 7.f * s);
    Rectangle<float> slot{centreX - 21.f * s, top + 8.f, 42.f * s, bottom - top - 16.f};
    g.setColour(Colour(0xff01070d));
    g.fillRoundedRectangle(slot, 10.f * s);
    g.setColour(Colour(0xff354d60));
    g.drawRoundedRectangle(slot, 10.f * s, 1.5f * s);

    const float capWidth = 80.f * s, capHeight = 137.f * s;
    Rectangle<float> cap{centreX - capWidth * .5f, sliderPosition - capHeight * .5f,
                         capWidth, capHeight};
    ColourGradient metal(Colour(0xfff2f3f1), cap.getTopLeft(), Colour(0xff98a2a9),
                         cap.getBottomLeft(), false);
    metal.addColour(.12, Colour(0xffe7e9e8));
    metal.addColour(.44, Colour(0xffc5cbce));
    metal.addColour(.78, Colour(0xffa4adb2));
    metal.addColour(.94, Colour(0xffe1e4e3));
    const float activeTop = jlimit(top, bottom, sliderPosition + capHeight * .5f);
    Rectangle<float> active{slot.getX() + 11.f * s, activeTop, slot.getWidth() - 22.f * s,
                            jmax(0.f, bottom - activeTop)};
    g.setGradientFill(ColourGradient(Colour(0xff57b8ff), active.getTopLeft(),
                                     Colour(0xff087bff), active.getBottomLeft(), false));
    g.fillRoundedRectangle(active, 2.f * s);
    g.setColour(Colours::black.withAlpha(.55f));
    g.fillRoundedRectangle(cap.expanded(3.f * s).translated(2.f * s, 5.f * s), 10.f * s);
    g.setGradientFill(metal);
    g.fillRoundedRectangle(cap, 9.f * s);
    g.setColour(Colour(0xff65737c));
    g.drawRoundedRectangle(cap, 9.f * s, 1.7f * s);
    g.setColour(Colours::white.withAlpha(.64f));
    g.drawLine(cap.getX() + 7.f * s, cap.getY() + 5.f * s, cap.getRight() - 7.f * s, cap.getY() + 5.f * s, 1.2f * s);
    g.setColour(Colour(0xff15212a));
    g.fillRoundedRectangle(cap.getX() + 9.f * s, sliderPosition - 2.2f * s,
                           cap.getWidth() - 18.f * s, 4.4f * s, 2.f * s);
    g.setColour(Colours::white.withAlpha(.72f));
    g.drawLine(cap.getX() + 10.f * s, sliderPosition + 2.f * s,
               cap.getRight() - 10.f * s, sliderPosition + 2.f * s, 1.f * s);
    if (slider.hasKeyboardFocus(true))
    {
        Path marker;
        marker.addTriangle(centreX - 42.f, sliderPosition - 8.f, centreX - 33.f, sliderPosition,
                           centreX - 42.f, sliderPosition + 8.f);
        g.setColour(vocalis::branding::accent);
        g.fillPath(marker);
    }
}
} // namespace vocalis::components
