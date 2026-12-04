// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Branding/VocalisLogo.h"
#include "Branding/VocalisTypography.h"
namespace vocalis::branding {
// Canonical complete header brand measured from Vocalis Meter at its 720 x
// 500 default editor size. These are displayed logical-pixel dimensions;
// callers provide their artwork-to-editor transform so the same mark remains
// the same size in portrait and landscape plugin canvases.
namespace headerBrandSpec {
inline constexpr float waveformWidth = 26.25f;
inline constexpr float waveformHeight = 29.06f;
inline constexpr float wordmarkWidth = 103.125f;
inline constexpr float wordmarkHeight = 30.94f;
inline constexpr float waveformWordmarkGap = 4.65f;
inline constexpr float groupWidth = waveformWidth + waveformWordmarkGap + wordmarkWidth;
inline constexpr float groupHeight = wordmarkHeight;
}

inline juce::Path wordmarkPath() {
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText(font(TextRole::Wordmark,100).withExtraKerningFactor(.02f),"VOCALIS",0,0);
    juce::Path path;glyphs.createPath(path);return path;
}
inline void drawWordmark(juce::Graphics& g, juce::Rectangle<float> bounds) {
    static const auto outline=wordmarkPath();const auto ink=outline.getBounds();
    const auto scale=juce::jmin(bounds.getWidth()/ink.getWidth(),bounds.getHeight()/ink.getHeight());
    const auto transform=juce::AffineTransform::translation(-ink.getX(),-ink.getY()).scaled(scale)
        .translated(bounds.getX(),bounds.getCentreY()-ink.getHeight()*scale/2);
    g.setColour(wordmarkColour);g.fillPath(outline,transform);
}

// Draw the waveform and wordmark as one inseparable, vertically centred group.
// origin is expressed in the caller's current canvas coordinates. sourceScale
// is the active canvas-to-editor scale and editorScale is relative to the
// plugin's default editor size.
inline void drawCanonicalHeaderBranding(juce::Graphics& g,
                                        juce::Point<float> origin,
                                        float sourceScaleX,
                                        float sourceScaleY,
                                        float editorScaleX = 1.0f,
                                        float editorScaleY = 1.0f) {
    const float sx = editorScaleX / juce::jmax(0.001f, sourceScaleX);
    const float sy = editorScaleY / juce::jmax(0.001f, sourceScaleY);
    const float groupHeight = headerBrandSpec::groupHeight * sy;
    const float waveformHeight = headerBrandSpec::waveformHeight * sy;
    drawWaveform(g, {origin.x, origin.y + (groupHeight - waveformHeight) * 0.5f,
                     headerBrandSpec::waveformWidth * sx, waveformHeight});
    drawWordmark(g, {origin.x + (headerBrandSpec::waveformWidth +
                                 headerBrandSpec::waveformWordmarkGap) * sx,
                     origin.y, headerBrandSpec::wordmarkWidth * sx,
                     headerBrandSpec::wordmarkHeight * sy});
}
}
