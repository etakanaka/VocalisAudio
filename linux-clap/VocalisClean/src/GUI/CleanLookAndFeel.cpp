// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CleanLookAndFeel.h"
#include "Branding/VocalisTypography.h"
#include "Branding/VocalisColours.h"
#include "Components/VocalisRiderFader.h"

juce::Typeface::Ptr CleanLookAndFeel::getTypefaceForFont(const juce::Font &font)
{
    return vocalis::branding::primary(font.isBold());
}

juce::Slider::SliderLayout CleanLookAndFeel::getSliderLayout(juce::Slider &slider)
{
    if (slider.getName() != "noiseReduction")
        return LookAndFeel_V4::getSliderLayout(slider);
    juce::Slider::SliderLayout layout;
    auto bounds = slider.getLocalBounds();
    constexpr int capHalfHeight = 30;
    layout.sliderBounds = bounds.withTrimmedTop(capHalfHeight).withTrimmedBottom(capHalfHeight);
    layout.textBoxBounds = {};
    return layout;
}

void CleanLookAndFeel::drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height,
                                        float sliderPosition, float minSliderPosition,
                                        float maxSliderPosition,
                                        juce::Slider::SliderStyle, juce::Slider &slider)
{
    juce::ignoreUnused(x, y, width, height, minSliderPosition, maxSliderPosition);
    vocalis::components::drawRiderFader(g, slider, sliderPosition,
        vocalis::components::RiderFaderSize::Compact);
}
