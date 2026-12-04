#include "Components/VocalisHeaderBranding.h"
/*
 * Vocalis Audio — Vocalis Voice
 *
 * Created and maintained by Enos Takanaka
 * Copyright (C) 2026 Enos Takanaka
 *
 * Developed with AI assistance using OpenAI Codex.
 */
// SPDX-License-Identifier: AGPL-3.0-or-later
// Branding geometry adapted directly from Rider Editor::paint, 2026-10-16.
#pragma once
#include "VocalisLookAndFeel.h"
namespace vocalis::design
{
// Playlist is the typography reference. Its default 1536 x 1024 canvas is
// displayed at a uniform 0.625 scale in a 960 x 640 editor.
inline constexpr float playlistDefaultScale = 960.0f / 1536.0f;
inline constexpr float playlistTitleHeight = 36.0f;
inline constexpr float playlistSubtitleHeight = 20.0f;
inline constexpr float playlistPresetHeight = 24.0f;
inline const juce::Rectangle<float> voiceTitleBounds{475, 31, 230, 44};
inline const juce::Rectangle<float> voiceSubtitleBounds{460, 79, 260, 28};

inline float playlistMatchedLogicalHeight(float playlistHeight, float voiceEditorHeight)
{
    const float voiceScaleY = voiceEditorHeight / 1000.0f;
    return playlistHeight * playlistDefaultScale / voiceScaleY;
}

inline void topBar(juce::Graphics &g, float width, float editorHeight,
                   const juce::String &title, const juce::String &subtitle)
{
    // The shared VocalisHeaderPanel renderer owns the framed hardware surface;
    // this helper now paints only the established brand and product content.
    const float sourceScaleX = width / 1580.0f;
    const float sourceScaleY = editorHeight / 1000.0f;
    vocalis::branding::drawCanonicalHeaderBranding(
        g, {135.0f, 69.0f - vocalis::branding::headerBrandSpec::groupHeight *
                                  (editorHeight / 617.0f) /
                                  juce::jmax(0.001f, sourceScaleY) * 0.5f},
        sourceScaleX, sourceScaleY, width / 960.0f, editorHeight / 617.0f);
    // Compensate for Voice's 617/1000 vertical transform so the effective
    // displayed sizes match Playlist's 36/20 typography roles at 0.625 scale.
    const float titleHeight = playlistMatchedLogicalHeight(playlistTitleHeight, editorHeight);
    const float subtitleHeight = playlistMatchedLogicalHeight(playlistSubtitleHeight, editorHeight);
    Suite::label(g, title, voiceTitleBounds, titleHeight, juce::Colour(0xff9860fb), false,
                 juce::Justification::centred);
    Suite::label(g, subtitle, voiceSubtitleBounds, subtitleHeight, juce::Colour(0xff9dcced),
                 false, juce::Justification::centred);
}
} // namespace vocalis::design
