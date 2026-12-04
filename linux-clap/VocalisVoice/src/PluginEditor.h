/* Vocalis Voice compact candidate; Copyright (C) 2026 Enos Takanaka; AGPL-3.0-or-later. */
#pragma once
#include "PluginProcessor.h"
#include <VocalisVisual.h>
class VoiceEditor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
 explicit VoiceEditor(VoiceProcessor&);
 ~VoiceEditor() override;
 void paint(juce::Graphics&) override;
 void resized() override;
 private:
 VoiceProcessor& processor;
 vocalis::visual::Look look;
 juce::Component toolbar, controls, meters, footer, inputColumn, reductionColumn, outputColumn;
 juce::Label title, subtitle, clipStatus;
 juce::Slider input, intensity, delay, doubler, reverb, output;
 juce::TextButton delayOn{"DELAY"}, doublerOn{"DOUBLER"}, reverbOn{"REVERB"}, bypass{"BYPASS"}, previous{"<"}, next{">"};
 vocalis::visual::PresetDisplay preset;
 std::array<std::unique_ptr<vocalis::visual::RotarySlot>,6> slots;
 std::atomic<float> inL{-60},outL{-60},inLP{-60},outLP{-60};
 vocalis::visual::Meter inMeterL{inL,&inLP},outMeterL{outL,&outLP};
 vocalis::visual::ValueDisplay inputValue, grValue, outputValue;
 vocalis::visual::StatusIndicator grIndicator{"GR"};
 vocalis::visual::GainReductionMeter reduction{processor.meters.gr};
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliders;
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttons;
 juce::TooltipWindow tooltip{this,650};
 void timerCallback() override;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoiceEditor)
};
