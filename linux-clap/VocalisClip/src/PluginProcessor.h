// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <thread>
#include "DSP/ClipDetector.h"

class VocalisClipProcessor final : public juce::AudioProcessor,
                                   private juce::AudioProcessorParameter::Listener {
public:
    VocalisClipProcessor();
    ~VocalisClipProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void reset() override;
    void applyLinkedHostValue(juce::AudioProcessorParameter&) noexcept;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Vocalis Clip"; }
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    int getNumPrograms() override { return 5; }
    int getCurrentProgram() override { return currentProgram.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState state;
    enum class DetectStatus : int { ready, collecting, analysing, detected, lowConfidence, noClipping, cancelled, stale };
    void startDetect() noexcept;
    void cancelDetect() noexcept;
    DetectStatus detectStatus() const noexcept { return static_cast<DetectStatus>(status.load()); }
    bool consumeDetection(vocalis::clip::Detection&, std::uint64_t& revision) noexcept;
    bool applyDetection(const vocalis::clip::Detection&, std::uint64_t expectedRevision);
    bool revertDetection();
    bool canRevertDetection() const noexcept { return hasRevert.load(std::memory_order_acquire); }
    float histogramBin(int i) const noexcept { return histogram[static_cast<std::size_t>(i)].load(); }
    float inputPeak(int ch) const noexcept { return inPeak[static_cast<std::size_t>(ch)].load(); }
    float outputPeak(int ch) const noexcept { return outPeak[static_cast<std::size_t>(ch)].load(); }
    static constexpr int histogramBins = 128;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void parameterValueChanged(int index, float value) override;
    void parameterGestureChanged(int, bool) override {}
    void detectorThread();
    static float dbToAmplitude(float db) noexcept;
    std::array<std::atomic<float>, histogramBins> histogram{};
    std::array<std::atomic<float>, 2> inPeak{}, outPeak{};
    static constexpr std::size_t scanFrames = 16384;
    std::array<std::array<float, scanFrames>, 2> scanBuffer{};
    std::atomic<int> scanState{0}; // idle, capture, captured, analysing, result
    std::atomic<int> capturedFrames{0};
    std::atomic<int> capturedChannels{0};
    std::atomic<std::int64_t> expectedHostSample{-1};
    std::atomic<int> status{static_cast<int>(DetectStatus::ready)};
    std::atomic<std::uint64_t> thresholdRevision{0}, scanRevision{0};
    vocalis::clip::Detection result{};
    std::atomic<bool> resultAvailable{false};
    std::atomic<bool> stopping{false}, linking{false}, applyingAuto{false};
    bool restoring = false;
    float preDetectPositive = -0.2f, preDetectNegative = -0.2f;
    std::atomic<bool> hasRevert{false};
    std::thread worker;
    juce::RangedAudioParameter* positive = nullptr;
    juce::RangedAudioParameter* negative = nullptr;
    juce::RangedAudioParameter* link = nullptr;
    juce::RangedAudioParameter* quality = nullptr;
    juce::RangedAudioParameter* makeup = nullptr;
    juce::RangedAudioParameter* bypass = nullptr;
    std::atomic<int> currentProgram{0};
    std::array<float, 2> gainState{1.0f, 1.0f};
    double currentSampleRate = 48000.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalisClipProcessor)
};
