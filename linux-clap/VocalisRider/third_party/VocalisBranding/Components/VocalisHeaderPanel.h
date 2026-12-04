// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "../Branding/VocalisColours.h"
#include "VocalisHardwareScrew.h"
#include <array>

namespace vocalis::components
{
namespace headerPanelSpec
{
// Visual measurements from the current Playlist header at its 960 x 640
// default display size. All values here are displayed logical pixels.
inline constexpr float cornerRadius = 5.0f;
inline constexpr float shadowExpansion = 1.875f;
inline constexpr float shadowRadius = 6.25f;
inline constexpr float outerBorderWidth = 0.9375f;
inline constexpr float innerBorderInset = 1.0625f;
inline constexpr float innerBorderRadius = 4.375f;
inline constexpr float innerBorderWidth = 0.8125f;
inline constexpr float highlightInset = 1.875f;
inline constexpr float highlightRadius = 3.75f;
inline constexpr float highlightWidth = 0.5625f;
inline constexpr float screwInsetX = 7.5f;
inline constexpr float screwInsetY = 7.5f;
inline constexpr ScrewSize screwSize = ScrewSize::Small;

inline std::array<juce::Point<float>, 4> screwCentres(
    juce::Rectangle<float> frame, float localScaleX, float localScaleY) noexcept
{
    return {{{frame.getX() + screwInsetX * localScaleX,
              frame.getY() + screwInsetY * localScaleY},
             {frame.getRight() - screwInsetX * localScaleX,
              frame.getY() + screwInsetY * localScaleY},
             {frame.getX() + screwInsetX * localScaleX,
              frame.getBottom() - screwInsetY * localScaleY},
             {frame.getRight() - screwInsetX * localScaleX,
              frame.getBottom() - screwInsetY * localScaleY}}};
}
}

// Draw in the caller's current coordinate system. sourceScaleX/Y describe
// how a local unit is mapped to editor logical pixels by the active Graphics
// transform. editorScaleX/Y describe the editor's resize relative to its
// default dimensions. Passing 1/1 for source scale supports untransformed
// editors whose bounds are already in editor coordinates.
inline void drawVocalisHeaderPanel(juce::Graphics& g,
                                  juce::Rectangle<float> frame,
                                  float sourceScaleX,
                                  float sourceScaleY,
                                  float editorScaleX = 1.0f,
                                  float editorScaleY = 1.0f)
{
    using namespace juce;
    const float localScaleX = jmax(0.001f, editorScaleX) / jmax(0.001f, sourceScaleX);
    const float localScaleY = jmax(0.001f, editorScaleY) / jmax(0.001f, sourceScaleY);

    auto rounded = [](Rectangle<float> r, float rx, float ry)
    {
        Path path;
        path.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(),
                                 rx, ry, true, true, true, true);
        return path;
    };

    const auto shadow = frame.expanded(3.0f * localScaleX, 3.0f * localScaleY);
    g.setColour(Colours::black);
    g.fillPath(rounded(shadow, 10.0f * localScaleX, 10.0f * localScaleY));

    const auto panel = rounded(frame, 8.0f * localScaleX, 8.0f * localScaleY);
    {
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(panel);
        g.setGradientFill(branding::smoothBlueGradient(frame));
        g.fillRect(frame);
    }
    g.setColour(branding::panelBorder);
    g.strokePath(panel, PathStrokeType(1.5f * localScaleX));

    const auto inset = frame.reduced(1.7f * localScaleX, 1.7f * localScaleY);
    g.setColour(branding::deepNavy);
    g.strokePath(rounded(inset, 7.0f * localScaleX, 7.0f * localScaleY),
                 PathStrokeType(1.3f * localScaleX));

    const auto highlight = frame.reduced(3.0f * localScaleX, 3.0f * localScaleY);
    g.setColour(branding::blueHighlight.withAlpha(0.5f));
    g.strokePath(rounded(highlight, 6.0f * localScaleX, 6.0f * localScaleY),
                 PathStrokeType(0.9f * localScaleX));

    for (const auto centre : headerPanelSpec::screwCentres(frame, localScaleX, localScaleY))
        drawHardwareScrew(g, centre, headerPanelSpec::screwSize, localScaleX);
}
} // namespace vocalis::components
