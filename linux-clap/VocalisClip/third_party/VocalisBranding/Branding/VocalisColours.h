// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_graphics/juce_graphics.h>
namespace vocalis::branding {
// Canonical blue palette transcribed from the approved Rider Live rendering.
inline const juce::Colour background{0xff152431};
inline const juce::Colour blueHighlight{0xff233c51};
inline const juce::Colour blueMid{0xff152431};
inline const juce::Colour deepNavy{0xff111d27};
inline const juce::Colour recessedBlueStart{0xff152735};
inline const juce::Colour recessedBlueEnd{0xff233645};
inline const juce::Colour panelBorder{0xffc2d0dc};
inline const juce::Colour border{0xff9daebb};
inline const juce::Colour primaryText{0xffd5deed};
inline const juce::Colour secondaryText{0xffb8c7d6};
inline const juce::Colour riderBlueAccent{0xff50748c};
inline const juce::Colour riderLightAccent{0xffc7d3df};
inline const juce::Colour riderYellow{0xffd3d63a};
inline const juce::Colour accent{0xffa378ff};
inline const juce::Colour waveformHighlight{0xffbca7fa};
inline const juce::Colour wordmarkColour{0xffedf3f7};

inline juce::ColourGradient smoothBlueGradient(juce::Rectangle<float> bounds)
{
    // Smooth top-right to bottom-left surface gradient, using Rider's approved
    // blue-to-navy colours.
    return {blueHighlight, bounds.getTopRight(), deepNavy, bounds.getBottomLeft(), false};
}
}
