/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. SPDX-License-Identifier: AGPL-3.0-or-later */
#pragma once

#include <array>
#include <juce_graphics/juce_graphics.h>
#include "Components/VocalisSideRails.h"

namespace voiceui::layout
{
inline constexpr float artworkWidth = 1580.0f;
inline constexpr float artworkHeight = 1000.0f;
inline constexpr float defaultEditorWidth = 960.0f;
inline const float chassisContentEdge = vocalis::components::sideRailSpec::contentEdgeInCanvas(
    defaultEditorWidth / artworkWidth);

inline constexpr float headerTop = 14.0f;
inline constexpr float headerHeight = 110.0f;
inline const juce::Rectangle<float> headerPanel{
    chassisContentEdge, headerTop, artworkWidth - 2.0f * chassisContentEdge, headerHeight};
inline constexpr float panelTop = 143.0f;
inline constexpr float panelBottom = 921.0f;
inline constexpr float panelHeight = panelBottom - panelTop;
inline constexpr float sidePanelGap = 16.0f;

inline const std::array<juce::Rectangle<float>, 3> mainPanels{{
    {chassisContentEdge, panelTop, 322.0f - chassisContentEdge, panelHeight},
    {338.0f, panelTop, 918.0f, panelHeight},
    {1272.0f, panelTop, artworkWidth - chassisContentEdge - 1272.0f, panelHeight},
}};

inline const float inputContentShift = mainPanels[0].getCentreX() - 202.0f;
inline const float outputContentShift = mainPanels[2].getCentreX() - 1386.0f;
} // namespace voiceui::layout
