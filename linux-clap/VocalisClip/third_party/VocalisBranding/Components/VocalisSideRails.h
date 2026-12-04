// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "VocalisHardwareScrew.h"

namespace vocalis::components
{
// Canonical side-rail geometry used by Vocalis Playlist. Values preserve the
// rail's effective 24.6 x 30.0 logical-unit proportions at the 960 x 640
// editor size, including the metallic edge treatment and four outer screws.
namespace sideRailSpec
{
inline constexpr float referenceEditorWidth = 420.0f;
inline constexpr float referenceEditorHeight = 630.0f;
inline constexpr float referenceCanvasWidth = 1024.0f;
inline constexpr float referenceCanvasHeight = 1536.0f;
inline constexpr float referenceCanvasScaleX = referenceEditorWidth / referenceCanvasWidth;
inline constexpr float referenceCanvasScaleY = referenceEditorHeight / referenceCanvasHeight;
inline constexpr float railOuterInset = 2.0f * referenceCanvasScaleX;
inline constexpr float railWidth = 60.0f * referenceCanvasScaleX;
// Vocalis Meter's 30 px content origin minus the canonical rail's inner edge.
// This is the suite-wide clear gap from a rail's inside edge to the chassis
// content boundary at the default UI scale.
inline constexpr float contentInset = 30.0f - railOuterInset - railWidth;
inline constexpr float screwCentreInsetX = 31.0f * referenceCanvasScaleX;
inline constexpr float screwCentreInsetY = 36.0f * referenceCanvasScaleY;
inline constexpr float outerHighlightOffset = 2.0f * referenceCanvasScaleX;
inline constexpr float outerHighlightWidth = 1.5f * referenceCanvasScaleX;
inline constexpr float innerShadowOffset = 2.0f * referenceCanvasScaleX;
inline constexpr float innerShadowWidth = 1.2f * referenceCanvasScaleX;
inline constexpr float edgeLineEndInset = 4.0f * referenceCanvasScaleY;
inline constexpr ScrewSize railScrewSize = ScrewSize::Large;

// Returns the artwork-canvas coordinate of the content boundary used by
// Playlist's recessed panels, just inside the left rail. The matching right
// boundary is canvasRight - this value.
inline float contentEdgeInCanvas(float canvasScaleX, float uiScale = 1.0f) noexcept
{
    const float scale = juce::jmax(0.001f, canvasScaleX);
    const float resize = juce::jmax(0.001f, uiScale);
    return (railOuterInset + railWidth + contentInset) * resize / scale;
}

// Symmetric recessed-content bounds derived from Playlist's rail-to-panel
// clearance. canvas is expressed in the caller's painting coordinate system.
inline juce::Rectangle<float> contentBoundsInCanvas(
    juce::Rectangle<float> canvas, float canvasScaleX, float uiScale = 1.0f) noexcept
{
    const float edge = contentEdgeInCanvas(canvasScaleX, uiScale);
    return canvas.withTrimmedLeft(edge).withTrimmedRight(edge);
}

}

// Draws Playlist's rails and four outer mounting screws into a plugin's
// artwork canvas. canvasScaleX/Y are the active canvas-to-editor transforms;
// uiScale is the editor's resize factor relative to its default dimensions.
// This preserves the approved displayed rail width, edge treatment and screw
// tier in all editors even when their artwork canvases have different resolutions.
inline void drawVocalisSideRails(juce::Graphics& g,
                                juce::Rectangle<float> canvas,
                                float canvasScaleX,
                                float canvasScaleY,
                                float uiScale = 1.0f)
{
    using namespace juce;
    const float sx = jmax(0.001f, canvasScaleX);
    const float sy = jmax(0.001f, canvasScaleY);
    const float resize = jmax(0.001f, uiScale);

    const float left = canvas.getX() + sideRailSpec::railOuterInset * resize / sx;
    const float right = canvas.getRight() - sideRailSpec::railOuterInset * resize / sx
                        - sideRailSpec::railWidth * resize / sx;
    const float railWidth = sideRailSpec::railWidth * resize / sx;
    const float height = canvas.getHeight();

    auto drawRail = [&](float x)
    {
        const Rectangle<float> rail{x, canvas.getY(), railWidth, height};
        ColourGradient metal(Colour(0xfff0f1ed), rail.getTopLeft(),
                             Colour(0xff66727d), rail.getTopRight(), false);
        metal.addColour(.14, Colour(0xffd9dcda));
        metal.addColour(.36, Colour(0xffb7bec2));
        metal.addColour(.62, Colour(0xff929ca3));
        metal.addColour(.84, Colour(0xffd4d9d8));
        g.setGradientFill(metal);
        g.fillRect(rail);

        const float top = canvas.getY() + sideRailSpec::edgeLineEndInset * resize / sy;
        const float bottom = canvas.getBottom() - sideRailSpec::edgeLineEndInset * resize / sy;
        g.setColour(Colour(0xffffffff).withAlpha(.48f));
        g.drawLine(x + sideRailSpec::outerHighlightOffset * resize / sx, top,
                   x + sideRailSpec::outerHighlightOffset * resize / sx, bottom,
                   sideRailSpec::outerHighlightWidth * resize / sx);
        g.setColour(Colour(0xff28333d).withAlpha(.62f));
        g.drawLine(x + railWidth - sideRailSpec::innerShadowOffset * resize / sx, top,
                   x + railWidth - sideRailSpec::innerShadowOffset * resize / sx, bottom,
                   sideRailSpec::innerShadowWidth * resize / sx);
    };

    drawRail(left);
    drawRail(right);

    const float screwLeftX = canvas.getX() + sideRailSpec::screwCentreInsetX * resize / sx;
    const float screwRightX = canvas.getRight() - sideRailSpec::screwCentreInsetX * resize / sx;
    const float screwTopY = canvas.getY() + sideRailSpec::screwCentreInsetY * resize / sy;
    const float screwBottomY = canvas.getBottom() - sideRailSpec::screwCentreInsetY * resize / sy;
    const float screwScale = resize / sx;
    for (const auto x : {screwLeftX, screwRightX})
        for (const auto y : {screwTopY, screwBottomY})
            drawHardwareScrew(g, {x, y}, sideRailSpec::railScrewSize, screwScale);
}
} // namespace vocalis::components
