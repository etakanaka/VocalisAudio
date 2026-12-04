// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "DSP/ClickEngine.h"
#include <juce_audio_utils/juce_audio_utils.h>

namespace vocalis::click::ids {
inline constexpr const char *threshold="threshold", *shape="shape", *clickEnable="clickEnable";
inline constexpr const char *plosiveEnable="plosiveEnable", *sensitivity="sensitivity";
inline constexpr const char *strength="strength", *frequencyLimit="frequencyLimit";
inline constexpr const char *monitor="monitor", *bypass="bypass";
}

class ClickProcessor final : public juce::AudioProcessor
{
public:
    ClickProcessor();
    const juce::String getName() const override { return "Vocalis Click"; }
    void reset() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    juce::AudioProcessorParameter *getBypassParameter() const override;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    int getNumPrograms() override { return 8; }
    int getCurrentProgram() override { return presetIndex.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    juce::String getPresetDisplayName();
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    vocalis::click::Parameters parameters() const noexcept;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState state;
    vocalis::click::Telemetry telemetry;
private:
    void render(juce::AudioBuffer<float> &, bool forceBypass);
    vocalis::click::ClickEngine engine;
    std::atomic<int> presetIndex{0};
    juce::RangedAudioParameter *threshold=nullptr,*shape=nullptr,*clickEnable=nullptr,*plosiveEnable=nullptr;
    juce::RangedAudioParameter *sensitivity=nullptr,*strength=nullptr,*frequencyLimit=nullptr,*monitor=nullptr,*bypass=nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClickProcessor)
};
