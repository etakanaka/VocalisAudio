/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. AI-assisted using OpenAI Codex.
   SPDX-License-Identifier: AGPL-3.0-or-later */
#pragma once
#include <array>
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Components/VocalisHardwareScrew.h"
#include "Components/VocalisSideRails.h"
namespace playlistui
{
using Rect = juce::Rectangle<int>;
// Ring captions are whole dB ticks, including fractional gain-range settings.
inline juce::String scaleCaption(float value)
{
    const auto whole = juce::roundToInt(value);
    return (whole > 0 ? "+" : "") + juce::String(whole);
}
inline const Rect canvas{0, 0, 1536, 1024};
inline const int outerContentEdge = juce::roundToInt(
    vocalis::components::sideRailSpec::contentEdgeInCanvas(960.0f / 1536.0f));
inline const int outerContentWidth = canvas.getWidth() - 2 * outerContentEdge;
inline const Rect header{outerContentEdge, 13, outerContentWidth, 106},
    input{outerContentEdge, 129, 320, 666}, centre{376, 129, 784, 666},
    output{1168, 129, 320, 666}, lower{outerContentEdge, 808, outerContentWidth, 172};
inline const Rect previous{680, 36, 48, 60}, preset{736, 36, 270, 60}, next{1014, 36, 48, 60},
    loadUserPreset{1101, 36, 80, 60}, save{1191, 36, 81, 60}, bypass{1282, 36, 128, 60};
inline const Rect increase{720, 178, 96, 96}, minus{621, 363, 62, 66}, plus{851, 363, 62, 66},
    gainWell{694, 344, 148, 92}, maximumReductionSlider{598, 563, 340, 50};
inline const std::array<Rect, 3> targets{
    {{608, 477, 95, 58}, {719, 477, 95, 58}, {830, 477, 95, 58}}};
inline const Rect response{132, 878, 255, 61}, tone{550, 864, 118, 108},
    tonalEnable{752, 877, 151, 62}, threshold{975, 862, 460, 96}, outputTrim{1222, 676, 192, 44},
    inputReadout{122, 676, 192, 44};
inline constexpr float circleX = 768, circleY = 473, outerRadius = 286, innerRadius = 215,
                       arcRadius = 266, tickInner = 293, tickOuter = 303, scaleRadius = 324;
inline juce::Point<float> polar(float angle, float radius)
{
    return {circleX + std::sin(angle) * radius, circleY - std::cos(angle) * radius};
}
inline juce::Rectangle<float> circle(float radius)
{
    return {circleX - radius, circleY - radius, radius * 2, radius * 2};
}
inline juce::AffineTransform transform(int width, int height)
{
    const float scale =
        juce::jmin(float(width) / canvas.getWidth(), float(height) / canvas.getHeight());
    return juce::AffineTransform::scale(scale).translated(
        (width - canvas.getWidth() * scale) * .5f, (height - canvas.getHeight() * scale) * .5f);
}
struct TextRegion
{
    const char *id;
    juce::String text;
    juce::Rectangle<float> bounds;
    float size;
};
// The same regions drive painting and geometric/font regression checks.
inline const std::array<TextRegion, 26> textRegions{
    {{"wordmark", "VOCALIS", {161.44f, 41.248f, 180.0f, 49.504f}, 46},
     {"product", "PLAYLIST", {360, 25, 281, 44}, 36},
     {"subtitle", "AUTOMATIC LEVEL BALANCING", {360, 73, 281, 28}, 20},
     {"range", "CORRECTION RANGE (dB)", {388, 137, 312, 26}, 20},
     {"applied", "APPLIED GAIN", {665, 299, 206, 32}, 24},
     {"gainValue", "-24.0", {698, 350, 140, 48}, 43},
     {"gainUnit", "dB", {738, 408, 60, 28}, 24},
     {"target", "TARGET LEVEL (LKFS)", {600, 440, 336, 32}, 24},
     {"maximumReduction", "MAX REDUCTION", {648, 538, 240, 24}, 19},
     {"detector", "DETECTOR ESTIMATE", {638, 615, 260, 25}, 20},
     {"detectorValue", "-200.7 LKFS", {678, 640, 180, 26}, 21},
     {"explanation", "K-WEIGHTED / NOT INTEGRATED", {568, 765, 400, 24}, 20},
     {"inputHeading", "INPUT", {108, 147, 220, 34}, 26},
     {"inputSubtitle", "SAMPLE PEAK", {88, 188, 260, 28}, 22},
     {"outputHeading", "OUTPUT", {1208, 147, 220, 34}, 26},
     {"outputSubtitle", "SAMPLE PEAK", {1188, 188, 260, 28}, 22},
     {"sense", "SENSE", {289, 287, 72, 30}, 20},
     {"thresholdLabel", "DETECTOR", {108, 730, 220, 28}, 22},
     {"thresholdLabel2", "THRESHOLD", {108, 758, 220, 27}, 22},
     {"outputLabel", "OUTPUT GAIN", {1208, 730, 220, 28}, 22},
     {"attack", "ATTACK", {99, 825, 173, 34}, 24},
     {"tone", "TONAL CHARACTER", {490, 825, 240, 34}, 24},
     {"warm", "Warm", {478, 929, 68, 29}, 22},
     {"bright", "Bright", {673, 929, 75, 29}, 22},
     {"threshold", "DETECTOR THRESHOLD", {984, 825, 350, 34}, 24},
     {"clip", "CLIP", {1393, 245, 64, 30}, 22}}};
inline const TextRegion &text(const char *id)
{
    for (const auto &region : textRegions)
        if (juce::String(region.id) == id)
            return region;
    jassertfalse;
    return textRegions.front();
}
inline juce::Rectangle<float> scaleLabel(int division)
{
    if (division == 0)
        return {744, 140, 48, 28};
    auto point = polar(float(division) * 1.48f / 3, scaleRadius);
    const int sign = division < 0 ? -1 : 1;
    if (std::abs(division) == 3)
        point.x += sign * 24.f;
    if (std::abs(division) == 2)
    {
        point.x += sign * 20.f;
        point.y -= 12;
    }
    if (std::abs(division) == 1)
        point.y -= 4;
    return {point.x - 35, point.y - 14, 70, 28};
}
inline Rect meterWell(int side, int channel)
{
    return {153 + side * 1100 + channel * 82, 232, 48, 402};
}
inline Rect meterChannelLabel(int side, int channel)
{
    return meterWell(side, channel).withY(638).withHeight(28);
}
inline juce::Rectangle<float> meterTick(int side, int db)
{
    // Align labels to the centres of the actual LED segments, not a second scale formula.
    const float y = 608.0f - (db + 60.0f) / 60.0f * 341.0f;
    return {95.0f + side * 1100, y - 14, 44, 28};
}
struct Screw
{
    float x, y;
    vocalis::components::ScrewSize size;
};
inline const std::array<Screw, 16> screws{
    {{68, 157, vocalis::components::ScrewSize::Medium}, {348, 157, vocalis::components::ScrewSize::Medium},
     {1188, 157, vocalis::components::ScrewSize::Medium}, {1468, 157, vocalis::components::ScrewSize::Medium},
     {68, 775, vocalis::components::ScrewSize::Medium}, {348, 775, vocalis::components::ScrewSize::Medium},
     {1188, 775, vocalis::components::ScrewSize::Medium}, {1468, 775, vocalis::components::ScrewSize::Medium},
     {float(outerContentEdge + 12), 25, vocalis::components::ScrewSize::Small},
     {float(canvas.getRight() - outerContentEdge - 12), 25, vocalis::components::ScrewSize::Small},
     {float(outerContentEdge + 12), 107, vocalis::components::ScrewSize::Small},
     {float(canvas.getRight() - outerContentEdge - 12), 107, vocalis::components::ScrewSize::Small},
     {68, 833, vocalis::components::ScrewSize::Small}, {1468, 833, vocalis::components::ScrewSize::Small},
     {68, 962, vocalis::components::ScrewSize::Small}, {1468, 962, vocalis::components::ScrewSize::Small}}};
} // namespace playlistui
