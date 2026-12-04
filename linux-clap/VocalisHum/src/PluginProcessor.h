// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "DSP/HumEngine.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>

namespace vocalis::hum
{
namespace ids
{
inline constexpr const char *frequency = "frequency";
inline constexpr const char *amount = "amount";
inline constexpr const char *q = "q";
inline constexpr std::array<const char *, 8> harmonic{
    "harmonic1", "harmonic2", "harmonic3", "harmonic4",
    "harmonic5", "harmonic6", "harmonic7", "harmonic8"};
inline constexpr const char *linkMode = "linkMode";
inline constexpr const char *highPass = "highPass";
inline constexpr const char *highPassCutoff = "highPassCutoff";
inline constexpr const char *highPassSlope = "highPassSlope";
inline constexpr const char *outputGain = "outputGain";
inline constexpr const char *monitor = "monitor";
inline constexpr const char *bypass = "bypass";
} // namespace ids

enum class ScanStatus : int { ready, scanning, detected, lowConfidence, noHum };
}

#include "RtParameterState.h"

class HumProcessor final : public juce::AudioProcessor, private juce::Thread
{
  public:
    static_assert(std::atomic<float>::is_always_lock_free,
                  "The scan ring must remain lock-free on the audio thread");
    static_assert(std::atomic<uint64_t>::is_always_lock_free,
                  "The scan write counter must remain lock-free on the audio thread");
    HumProcessor();
    ~HumProcessor() override;
    const juce::String getName() const override { return "Vocalis Hum"; }
    void reset() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    juce::AudioProcessorParameter *getBypassParameter() const override;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    int getNumPrograms() override { return 9; }
    int getCurrentProgram() override { return presetIndex.load(); }
    juce::String getPresetDisplayName();
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;

    juce::AudioProcessorValueTreeState state;
    vocalis::hum::MeterValues meters;
    std::atomic<vocalis::hum::ScanStatus> scanStatus{vocalis::hum::ScanStatus::ready};
    std::atomic<float> scanFrequency{0.0f};
    std::atomic<float> scanConfidence{0.0f};
    void requestScan() noexcept;
    void cancelScan() noexcept;
    vocalis::hum::Parameters getHumParameters() const noexcept;
    double getProcessingSampleRate() const noexcept { return currentSampleRate.load(std::memory_order_relaxed); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

  private:
    void applyScanFrequency(float hz);
    void run() override;
    void pushAnalysisSamples(const juce::AudioBuffer<float> &, int inputChannels) noexcept;
    static const char *presetName(int);
    void render(juce::AudioBuffer<float> &, bool forceBypass);

    vocalis::hum::HumEngine engine;
    std::atomic<int> presetIndex{0};
    std::atomic<double> currentSampleRate{48000.0};
    static constexpr size_t analysisCapacity = 384000;
    std::array<std::atomic<float>, analysisCapacity> analysisRing{};
    std::atomic<uint64_t> analysisWrite{0};
    std::atomic<uint64_t> scanStart{0};
    std::atomic<bool> scanRequested{false};
    std::atomic<bool> scanCancelled{false};
    juce::RangedAudioParameter *frequencyValue = nullptr, *amountValue = nullptr, *qValue = nullptr;
    std::array<juce::RangedAudioParameter *, 8> harmonicValues{};
    juce::RangedAudioParameter *linkValue = nullptr, *hpValue = nullptr, *hpCutoffValue = nullptr;
    juce::RangedAudioParameter *hpSlopeValue = nullptr, *outputGainValue = nullptr, *monitorValue = nullptr;
    juce::RangedAudioParameter *bypassValue = nullptr;
    JUCE_DECLARE_WEAK_REFERENCEABLE(HumProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HumProcessor)
};
