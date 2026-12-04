/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. AI-assisted using OpenAI Codex.
   SPDX-License-Identifier: AGPL-3.0-or-later */
#pragma once
#include "Engine.h"
#include <juce_audio_utils/juce_audio_utils.h>
inline constexpr const char *paramIds[] = {"vp_target",      "vp_max_up",    "vp_max_down",
                                           "vp_response",    "vp_threshold", "vp_tone",
                                           "vp_tone_enable", "vp_output",    "vp_bypass"};
#include "RtParameterState.h"

class PlaylistProcessor final : public juce::AudioProcessor
{
  public:
    PlaylistProcessor();
    const juce::String getName() const override
    {
        return "Vocalis Playlist";
    }
    void reset() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    bool hasEditor() const override
    {
        return true;
    }
    juce::AudioProcessorEditor *createEditor() override;
    double getTailLengthSeconds() const override
    {
        return 0;
    }
    bool acceptsMidi() const override
    {
        return false;
    }
    bool producesMidi() const override
    {
        return false;
    }
    bool isMidiEffect() const override
    {
        return false;
    }
    int getNumPrograms() override
    {
        return 8;
    }
    int getCurrentProgram() override
    {
        return program.load();
    }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    bool matchesCurrentProgram() const;
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::AudioProcessorParameter *getBypassParameter() const override
    {
        return state.getParameter("vp_bypass");
    }
    bool savePreset(const juce::File &);
    bool loadPreset(const juce::File &);
    juce::AudioProcessorValueTreeState state;
    std::array<std::atomic<float>, 2> inputPeak{}, outputPeak{};
    std::atomic<float> detector{-120}, applied{0};
    std::atomic<bool> activity{false}, clipped{false};

  private:
    void run(juce::AudioBuffer<float> &, bool);
    bool restoreState(const void *, int);
    playlist::Engine engine;
    std::array<juce::RangedAudioParameter *, 9> values{};
    std::atomic<int> program{0};
};
