// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "DSP/AdaptiveSuppressor.h"
#include <juce_audio_utils/juce_audio_utils.h>

namespace clean::params
{
inline constexpr const char *noiseReduction = "clean_noise_reduction";
inline constexpr const char *bypass = "clean_bypass";
inline constexpr const char *stateType = "VocalisCleanState";
inline constexpr const char *clapId = "audio.vocalis.clean";
}

#include "RtParameterState.h"

class CleanProcessor final : public juce::AudioProcessor
{
  public:
    struct MeterData
    {
        std::array<std::atomic<float>, 2> inputPeak{}, inputRms{}, outputPeak{}, outputRms{};
        std::atomic<float> gainReductionDb{0.0f};
        std::atomic<bool> inputClipped{false}, outputClipped{false};
    };

    CleanProcessor();
    const juce::String getName() const override { return "Vocalis Clean"; }
    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor *createEditor() override;
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::AudioProcessorParameter *getBypassParameter() const override;

    juce::AudioProcessorValueTreeState state;
    MeterData meters;
    clean::dsp::AdaptiveSuppressor suppressor;

  private:
    void process(juce::AudioBuffer<float> &, bool hostBypass) noexcept;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    juce::RangedAudioParameter *reductionValue = nullptr;
    juce::RangedAudioParameter *bypassValue = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CleanProcessor)
};
