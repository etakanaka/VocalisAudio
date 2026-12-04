// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "VocalisColours.h"
#include <array>
namespace vocalis::branding {
// Approved Voice geometry: 8-unit bars on 16-unit centres, heights 20/44/72/44/20.
inline constexpr std::array<float,5> waveformHeights{20,44,72,44,20};
inline constexpr float waveformWidth = 72, waveformHeight = 72, barWidth = 8, barPitch = 16, barRadius = 4;
inline void drawWaveform(juce::Graphics& g, juce::Rectangle<float> bounds) {
    juce::Graphics::ScopedSaveState save(g);
    const auto scale = juce::jmin(bounds.getWidth()/waveformWidth,bounds.getHeight()/waveformHeight);
    const auto origin = bounds.getCentre()-juce::Point<float>(waveformWidth*scale/2,waveformHeight*scale/2);
    g.addTransform(juce::AffineTransform::scale(scale).translated(origin.x,origin.y));
    for(size_t i=0;i<waveformHeights.size();++i) {
        const auto h=waveformHeights[i];const auto x=float(i)*barPitch;const auto y=(waveformHeight-h)/2;
        g.setColour(accent.withAlpha(.12f));g.fillRoundedRectangle(x-3,y-3,14,h+6,5);
        g.setColour(waveformHighlight);g.fillRoundedRectangle(x,y,barWidth,h,barRadius);
    }
}
}
