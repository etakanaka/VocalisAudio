// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
// Adapted 2026-10-27 from VocalisVoice/src/ui/rider/RiderDesign.h's
// non-intensity rotary control. Visual rendering only; see Rider attribution
// in VocalisVoice/src/ui/rider/NOTICE.md. No Rider DSP or state is included.
#pragma once

#include "../Branding/VocalisColours.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace vocalis::components
{
inline void drawCanonicalMetalKnob(juce::Graphics &g, juce::Rectangle<float> bounds,
                                   float position, float startAngle, float endAngle,
                                   bool hasKeyboardFocus = false, float inset = 10.f)
{
    using namespace juce;
    auto area = bounds.reduced(inset);
    const auto centre = area.getCentre();
    const float radius = jmin(area.getWidth(), area.getHeight()) * .5f - 2.f;
    Path full, value;
    full.addCentredArc(centre.x, centre.y, radius, radius, 0.f, startAngle, endAngle, true);
    value.addCentredArc(centre.x, centre.y, radius, radius, 0.f, startAngle,
                        startAngle + position * (endAngle - startAngle), true);
    g.setColour(Colour(0xff111b24));
    g.strokePath(full, PathStrokeType(8.f));

    const float faceRadius = radius - 8.f;
    auto face = Rectangle<float>(centre.x - faceRadius, centre.y - faceRadius,
                                 2.f * faceRadius, 2.f * faceRadius);
    g.setColour(Colours::black.withAlpha(.68f));
    g.fillEllipse(face.translated(1.f, 7.f));
    g.setGradientFill(ColourGradient(Colour(0xfff8fafb), centre, Colour(0xff747f87),
                                     Point<float>{centre.x + radius * .88f,
                                                  centre.y + radius * .88f}, true));
    g.fillEllipse(face);
    g.setColour(Colour(0xff101a24));
    g.drawEllipse(face, 2.2f);
    const auto metal = face.reduced(5.f);
    g.setGradientFill(ColourGradient(Colour(0xfff2f4f5), centre, Colour(0xff9aa5ad),
                                     Point<float>{centre.x + radius * .78f,
                                                  centre.y + radius * .78f}, true));
    g.fillEllipse(metal);
    g.setColour(Colour(0xfff7fbff).withAlpha(.45f));
    g.drawEllipse(metal.reduced(2.f), 1.f);
    for (int i = 0; i < 80; ++i)
    {
        const float angle = MathConstants<float>::twoPi * float(i) / 80.f;
        const auto vector = Point<float>(std::sin(angle), -std::cos(angle));
        g.setColour(Colour(0xfff4f7f8).withAlpha(i % 4 == 0 ? .17f : .065f));
        g.drawLine(Line<float>(centre + vector * (radius * .13f),
                               centre + vector * (radius * .78f)), .7f);
    }
    const float angle = startAngle + position * (endAngle - startAngle);
    const auto vector = Point<float>(std::sin(angle), -std::cos(angle));
    g.setColour(Colour(0xff101923));
    g.drawLine(Line<float>(centre + vector * (radius * .17f),
                           centre + vector * (radius * .72f)), 4.f);
    g.setColour(Colour(0xfff0f3f4).withAlpha(.35f));
    g.drawLine(Line<float>(centre + vector * (radius * .18f) + Point<float>{1.f, -1.f},
                           centre + vector * (radius * .71f) + Point<float>{1.f, -1.f}), 1.f);
    g.setColour(Colour(0xff111c28));
    g.fillEllipse(centre.x - 3.f, centre.y - 3.f, 6.f, 6.f);
    if (hasKeyboardFocus)
    {
        g.setColour(Colour(0xffa378ff));
        g.drawEllipse(face.expanded(2.f), 1.f);
    }
}
} // namespace vocalis::components
