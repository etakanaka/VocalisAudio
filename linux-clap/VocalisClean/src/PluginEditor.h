// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"
#include <VocalisVisual.h>

class CleanEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CleanEditor(CleanProcessor &);
    ~CleanEditor() override;
    void paint(juce::Graphics &) override;
    void resized() override;
private:
    // A three-column integer grid requires widths congruent to 2 modulo 3.
    struct GridConstrainer final : juce::ComponentBoundsConstrainer {
        void checkBounds(juce::Rectangle<int>& bounds, const juce::Rectangle<int>& previous,
                         const juce::Rectangle<int>& limits, bool top, bool left, bool bottom, bool right) override {
            juce::ComponentBoundsConstrainer::checkBounds(bounds,previous,limits,top,left,bottom,right);
            const int corrected=juce::jlimit(getMinimumWidth(),getMaximumWidth(),bounds.getWidth()-(bounds.getWidth()-2)%3);
            if(left) bounds.setLeft(bounds.getRight()-corrected); else bounds.setWidth(corrected);
        }
    } gridConstrainer;
    void timerCallback() override;
    CleanProcessor &processor;
    // Keep the shared painter and full slider hit area; offset only its track/scale
    // rectangle, leaving the built-in editable value box on the readout grid.
    struct CleanLook final : vocalis::visual::Look {
        juce::Slider::SliderLayout getSliderLayout(juce::Slider& slider) override {
            auto layout=vocalis::visual::Look::getSliderLayout(slider);
            if(slider.getName()=="noiseReduction") layout.sliderBounds.removeFromRight(34);
            return layout;
        }
    } look;
    juce::Label title, subtitle;
    juce::Slider reduction;
    juce::TextButton bypass{"BYPASS"};
    vocalis::visual::Meter gainReduction;
    vocalis::visual::ValueDisplay gainValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reductionAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CleanEditor)
};
