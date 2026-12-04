// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class CleanLookAndFeel final : public juce::LookAndFeel_V4
{
  public:
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font &) override;
    juce::Slider::SliderLayout getSliderLayout(juce::Slider &) override;
    void drawLinearSlider(juce::Graphics &, int x, int y, int width, int height,
                          float sliderPosition, float minSliderPosition,
                          float maxSliderPosition, juce::Slider::SliderStyle,
                          juce::Slider &) override;
};
