// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "../Branding/VocalisColours.h"

namespace vocalis::components
{
enum class ScrewSize { Small, Medium, Large };

inline constexpr float screwNominalDiameter(ScrewSize size) noexcept
{
    switch (size)
    {
        case ScrewSize::Small: return 7.0f;
        case ScrewSize::Medium: return 10.0f;
        case ScrewSize::Large: return 12.0f;
    }
    return 7.0f;
}

// nominalScale compensates for a plugin's artwork-canvas transform. The
// displayed diameters remain 7/10/12 logical UI units at 1x host scale.
inline void drawHardwareScrew(juce::Graphics &g, juce::Point<float> centre,
                              ScrewSize size, float nominalScale = 1.0f)
{
    using namespace juce;
    const float radius = screwNominalDiameter(size) * .5f * nominalScale;
    const float x = centre.x, y = centre.y;
    const auto head = Rectangle<float>(x - radius, y - radius, radius * 2, radius * 2);
    g.setColour(Colours::black.withAlpha(.5f));
    g.fillEllipse(head.expanded(nominalScale * .85f).translated(nominalScale * .35f, nominalScale * .65f));
    g.setColour(Colour(0xff14232c));
    g.fillEllipse(head.expanded(nominalScale * .5f));
    g.setGradientFill(ColourGradient(Colour(0xffe6e8e5), head.getTopLeft(),
                                     Colour(0xff6e7983), head.getBottomRight(), false));
    g.fillEllipse(head);
    const float bevel = radius * .13f;
    const auto face = head.reduced(bevel);
    g.setGradientFill(ColourGradient(Colour(0xffe6e8e5), x - radius * .35f, y - radius * .45f,
                                     Colour(0xff90999f), x + radius, y + radius, true));
    g.fillEllipse(face);
    g.setColour(Colour(0xffaab1b4));
    g.drawEllipse(head, juce::jmax(.45f, nominalScale * .55f));

    const float arm = radius * .65f, half = radius * .17f;
    Path cross;
    cross.startNewSubPath(x - half, y - arm); cross.lineTo(x + half, y - arm);
    cross.lineTo(x + half, y - half); cross.lineTo(x + arm, y - half);
    cross.lineTo(x + arm, y + half); cross.lineTo(x + half, y + half);
    cross.lineTo(x + half, y + arm); cross.lineTo(x - half, y + arm);
    cross.lineTo(x - half, y + half); cross.lineTo(x - arm, y + half);
    cross.lineTo(x - arm, y - half); cross.lineTo(x - half, y - half);
    cross.closeSubPath();
    g.setColour(Colour(0xfff0f0ee).withAlpha(.7f));
    g.fillPath(cross, AffineTransform::translation(nominalScale * .2f, nominalScale * .25f));
    g.setColour(Colour(0xff14212b));
    g.fillPath(cross);
    Path shine;
    shine.addCentredArc(x, y, juce::jmax(.1f, radius - nominalScale * .35f),
                        juce::jmax(.1f, radius - nominalScale * .35f), 0, -1.5f, .1f, true);
    g.setColour(Colour(0xfff0f0ee).withAlpha(.65f));
    g.strokePath(shine, PathStrokeType(juce::jmax(.35f, nominalScale * .4f)));
}
} // namespace vocalis::components
