// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>

juce::AudioProcessorValueTreeState::ParameterLayout CleanProcessor::createParameters()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<AudioParameterFloat>(
        ParameterID{clean::params::noiseReduction, 1}, "Noise Reduction",
        NormalisableRange<float>(0.0f, 100.0f, 0.1f), 41.0f));
    layout.add(std::make_unique<AudioParameterBool>(
        ParameterID{clean::params::bypass, 1}, "Bypass", false));
    return layout;
}

CleanProcessor::CleanProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, clean::params::stateType, createParameters())
{
    reductionValue = state.getParameter(clean::params::noiseReduction);
    bypassValue = state.getParameter(clean::params::bypass);
    static_assert(std::atomic<float>::is_always_lock_free);
}

void CleanProcessor::prepareToPlay(double sampleRate, int maxBlock)
{
    suppressor.prepare(sampleRate, maxBlock, getTotalNumInputChannels());
    setLatencySamples(clean::dsp::AdaptiveSuppressor::latencySamples);
}

void CleanProcessor::reset()
{
    suppressor.reset();
    meters.gainReductionDb.store(0.0f, std::memory_order_relaxed);
    for (int channel = 0; channel < 2; ++channel)
    {
        meters.inputPeak[size_t(channel)].store(0.0f, std::memory_order_relaxed);
        meters.inputRms[size_t(channel)].store(0.0f, std::memory_order_relaxed);
        meters.outputPeak[size_t(channel)].store(0.0f, std::memory_order_relaxed);
        meters.outputRms[size_t(channel)].store(0.0f, std::memory_order_relaxed);
    }
    meters.inputClipped.store(false, std::memory_order_relaxed);
    meters.outputClipped.store(false, std::memory_order_relaxed);
}

bool CleanProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return input == output &&
           (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}

void CleanProcessor::process(juce::AudioBuffer<float> &buffer, bool hostBypass) noexcept
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = std::clamp(getTotalNumInputChannels(), 1, 2);
    if (buffer.getNumChannels() < channels || buffer.getNumSamples() <= 0)
        return;

    std::array<float *, 2> audio{};
    for (int c = 0; c < channels; ++c)
        audio[size_t(c)] = buffer.getWritePointer(c);

    clean::dsp::AdaptiveSuppressor::Levels levels;
    const bool bypass = hostBypass || vocalis::claprt::read(*bypassValue) > 0.5f;
    suppressor.process(audio.data(), channels, buffer.getNumSamples(),
                       vocalis::claprt::read(*reductionValue), bypass, levels);

    bool inputClip = false, outputClip = false;
    for (int c = 0; c < 2; ++c)
    {
        const bool active = c < channels;
        const float inPeak = active ? levels.inputPeak[size_t(c)] : 0.0f;
        const float inRms = active ? levels.inputRms[size_t(c)] : 0.0f;
        const float outPeak = active ? levels.outputPeak[size_t(c)] : 0.0f;
        const float outRms = active ? levels.outputRms[size_t(c)] : 0.0f;
        meters.inputPeak[size_t(c)].store(inPeak, std::memory_order_relaxed);
        meters.inputRms[size_t(c)].store(inRms, std::memory_order_relaxed);
        meters.outputPeak[size_t(c)].store(outPeak, std::memory_order_relaxed);
        meters.outputRms[size_t(c)].store(outRms, std::memory_order_relaxed);
        inputClip |= inPeak >= 1.0f;
        outputClip |= outPeak >= 1.0f;
    }
    if (inputClip)
        meters.inputClipped.store(true, std::memory_order_relaxed);
    if (outputClip)
        meters.outputClipped.store(true, std::memory_order_relaxed);
    meters.gainReductionDb.store(levels.gainReductionDb, std::memory_order_relaxed);
}

void CleanProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    midi.clear();
    process(buffer, false);
}

void CleanProcessor::processBlockBypassed(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    midi.clear();
    process(buffer, true);
}

juce::AudioProcessorParameter *CleanProcessor::getBypassParameter() const
{
    return state.getParameter(clean::params::bypass);
}

void CleanProcessor::getStateInformation(juce::MemoryBlock &destination)
{
    auto tree = vocalis::claprt::snapshot(state);
    tree.setProperty("schemaVersion", 1, nullptr);
    if (auto xml = tree.createXml())
        copyXmlToBinary(*xml, destination);
}

void CleanProcessor::setStateInformation(const void *data, int size)
{
    if (data == nullptr || size <= 0 || size > 1024 * 1024)
        return;
    auto xml = getXmlFromBinary(data, size);
    if (!xml || !xml->hasTagName(clean::params::stateType) ||
        int(xml->getIntAttribute("schemaVersion", 1)) != 1)
        return;
    vocalis::claprt::restore(state, juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor *CleanProcessor::createEditor()
{
    return new CleanEditor(*this);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new CleanProcessor();
}
