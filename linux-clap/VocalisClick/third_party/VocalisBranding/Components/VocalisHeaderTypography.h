// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../Branding/VocalisColours.h"
#include "../Branding/VocalisTypography.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace vocalis::components::headerTypography
{
// Values are measured from Vocalis Playlist's 1536x1024 editor canvas and
// PlaylistLayout.h. Callers can use a native canvas or convert from the 960px
// default editor units with the reference-to-local scale below.
inline constexpr float titleFontHeight = 36.0f;
inline constexpr float subtitleFontHeight = 20.0f;
inline constexpr float presetFontHeight = 24.0f;
inline constexpr float titleLineHeight = 44.0f;
inline constexpr float subtitleLineHeight = 28.0f;
inline constexpr float lineGap = 4.0f;
inline constexpr float headerCentreY = 66.0f;
inline constexpr float referenceHeaderCentreX = 768.0f;
inline constexpr float titleCentreX = 490.0f;
inline constexpr float titleBlockWidth = 400.0f;
inline constexpr float referenceToDefaultEditorScale = 960.0f / 1536.0f;
inline const juce::Rectangle<float> presetGroup{700.0f, 36.0f, 430.0f, 60.0f};
inline const juce::Rectangle<float> bypassGroup{1282.0f, 36.0f, 128.0f, 60.0f};

struct ProductStack
{
    juce::Rectangle<float> title;
    juce::Rectangle<float> subtitle;
    float titleHeight = titleFontHeight;
    float subtitleHeight = subtitleFontHeight;
};

// Preserve a header's existing vertical placement and height while aligning
// its horizontal frame to the union of the recessed body panels.
inline juce::Rectangle<float> frameAlignedToContent(
    juce::Rectangle<float> contentBounds, float headerY, float headerHeight) noexcept
{
    return {contentBounds.getX(), headerY, contentBounds.getWidth(), headerHeight};
}

inline ProductStack makeProductStack(juce::Rectangle<float> headerBounds,
                                     float referenceScaleX = 1.0f,
                                     float referenceScaleY = 1.0f) noexcept
{
    const float sx = juce::jmax(0.001f, referenceScaleX);
    const float sy = juce::jmax(0.001f, referenceScaleY);
    const float totalHeight = (titleLineHeight + lineGap + subtitleLineHeight) * sy;
    const float top = headerBounds.getCentreY() - totalHeight * 0.5f;
    const float width = titleBlockWidth * sx;
    const float x = headerBounds.getCentreX() +
                    (titleCentreX - referenceHeaderCentreX) * sx - width * 0.5f;
    const float titleHeight = titleLineHeight * sy;
    const float gap = lineGap * sy;
    const float subtitleHeight = subtitleLineHeight * sy;
    return {{x, top, width, titleHeight},
            {x, top + titleHeight + gap, width, subtitleHeight},
            titleFontHeight * sy, subtitleFontHeight * sy};
}

inline void drawProductStack(juce::Graphics &g, const ProductStack &stack,
                             const juce::String &title, const juce::String &subtitle)
{
    g.setColour(juce::Colour(0xff9860fb));
    g.setFont(branding::options(stack.titleHeight));
    g.drawText(title, stack.title, juce::Justification::centred, false);
    g.setColour(juce::Colour(0xff9dcced));
    g.setFont(branding::options(stack.subtitleHeight));
    g.drawText(subtitle, stack.subtitle, juce::Justification::centred, false);
}

inline juce::Rectangle<float> presetBounds(float referenceScaleX = 1.0f,
                                           float referenceScaleY = 1.0f) noexcept
{
    return {presetGroup.getX() * referenceScaleX,
            presetGroup.getY() * referenceScaleY,
            presetGroup.getWidth() * referenceScaleX,
            presetGroup.getHeight() * referenceScaleY};
}

inline juce::Rectangle<float> bypassBounds(float referenceScaleX = 1.0f,
                                           float referenceScaleY = 1.0f) noexcept
{
    return {bypassGroup.getX() * referenceScaleX,
            bypassGroup.getY() * referenceScaleY,
            bypassGroup.getWidth() * referenceScaleX,
            bypassGroup.getHeight() * referenceScaleY};
}

// Position the existing Playlist navigation groups from the corrected frame
// centre. Their offsets and dimensions remain those of the approved header.
inline juce::Rectangle<float> boundsInHeader(
    juce::Rectangle<float> referenceBounds,
    juce::Rectangle<float> headerBounds,
    float referenceScaleX = 1.0f, float referenceScaleY = 1.0f) noexcept
{
    const float sx = juce::jmax(0.001f, referenceScaleX);
    const float sy = juce::jmax(0.001f, referenceScaleY);
    const float referenceCentreX = referenceHeaderCentreX;
    const float referenceCentreY = headerCentreY;
    const auto centre = juce::Point<float>{
        headerBounds.getCentreX() + (referenceBounds.getCentreX() - referenceCentreX) * sx,
        headerBounds.getCentreY() + (referenceBounds.getCentreY() - referenceCentreY) * sy};
    const auto size = juce::Point<float>{referenceBounds.getWidth() * sx,
                                         referenceBounds.getHeight() * sy};
    return {centre.x - size.x * 0.5f, centre.y - size.y * 0.5f, size.x, size.y};
}

inline juce::Rectangle<float> presetBoundsInHeader(
    juce::Rectangle<float> headerBounds, float referenceScaleX = 1.0f,
    float referenceScaleY = 1.0f) noexcept
{
    return boundsInHeader(presetGroup, headerBounds, referenceScaleX, referenceScaleY);
}

inline juce::Rectangle<float> bypassBoundsInHeader(
    juce::Rectangle<float> headerBounds, float referenceScaleX = 1.0f,
    float referenceScaleY = 1.0f) noexcept
{
    return boundsInHeader(bypassGroup, headerBounds, referenceScaleX, referenceScaleY);
}
} // namespace vocalis::components::headerTypography
