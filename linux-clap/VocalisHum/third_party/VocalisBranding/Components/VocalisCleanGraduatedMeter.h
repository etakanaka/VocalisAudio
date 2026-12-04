// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "../Branding/VocalisColours.h"
#include "../Branding/VocalisTypography.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>

namespace vocalis::components
{
// Clean's recessed 30-segment meter and 6 dB graduation geometry, adapted
// for a linear peak level. The supplied rectangle is the actual meter track.
inline void drawCleanGraduatedLevelMeter(juce::Graphics& g,
                                         juce::Rectangle<float> track, float peak)
{
    using namespace juce;
    const float sx = track.getWidth() / 84.f;
    const float sy = track.getHeight() / 786.f;
    g.setColour(Colour(0xff020911));
    g.fillRoundedRectangle(track, 7.f * sx);
    g.setColour(Colour(0xff496a83));
    g.drawRoundedRectangle(track, 7.f * sx, 2.f * sx);
    g.setColour(Colour(0xff0a1520));
    g.fillRoundedRectangle(track.reduced(6.f * sx, 6.f * sy), 4.f * sx);

    for (int tick = 0; tick <= 60; tick += 6)
    {
        const float y = track.getY() + float(tick) / 60.f * track.getHeight();
        const bool major = tick % 12 == 0;
        const float length = (major ? 21.f : 11.f) * sx;
        g.setColour(major ? vocalis::branding::secondaryText
                          : vocalis::branding::border.withAlpha(.8f));
        g.drawLine(track.getX() - 15.f * sx - length, y,
                   track.getX() - 15.f * sx, y, major ? 1.f : .7f);
        if (major)
        {
            g.setColour(vocalis::branding::secondaryText);
            const float labelWidth = track.getWidth() * (28.f / 36.f);
            g.setFont(vocalis::branding::font(vocalis::branding::TextRole::MeterScale,
                                            track.getWidth() / 3.f));
            g.drawText(String(-tick),
                       Rectangle<float>{track.getX() - 15.f * sx - length - labelWidth - 2.f * sx,
                                        y - 8.f, labelWidth, 16.f},
                       Justification::centredRight, false);
        }
    }

    constexpr int segmentCount = 30;
    const float insetX = 12.f * sx, gap = 6.f * sy;
    const float segmentHeight = (track.getHeight() - 22.f * sy -
                                 float(segmentCount - 1) * gap) / float(segmentCount);
    const float level = 20.f * std::log10(std::max(peak, 1.0e-6f));
    for (int i = 0; i < segmentCount; ++i)
    {
        const float y = track.getY() + 8.f * sy + i * (segmentHeight + gap);
        const bool active = level >= -60.f + float(segmentCount - 1 - i) * 2.f;
        const Colour colour = i < 4 ? Colours::red
                             : i < 9 ? Colours::yellow : Colour(0xff5afb1f);
        g.setColour(active ? colour : colour.darker(3.4f));
        g.fillRoundedRectangle(track.getX() + insetX, y,
                               track.getWidth() - 2.f * insetX, segmentHeight,
                               2.2f * sx);
    }
}
} // namespace vocalis::components
