/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. AI-assisted using OpenAI Codex.
   SPDX-License-Identifier: AGPL-3.0-or-later */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <charconv>
namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{paramIds[0], 1}, "Target Level",
                                                 StringArray{"-24 LKFS", "-18 LKFS", "-14 LKFS"},
                                                 1));
    const char *names[] = {
        "Maximum Increase", "Maximum Reduction", "Response",    "Detector Threshold",
        "Tonal Character",  "Tonal Enable",      "Output Gain", "Bypass"};
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{paramIds[1], 1}, names[0],
                                                NormalisableRange<float>(0, 18, .1f), 9));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{paramIds[2], 1}, names[1],
                                                NormalisableRange<float>(0, 24, .1f), 12));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{paramIds[3], 1}, names[2],
                                                 StringArray{"Slow", "Fast"}, 0));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{paramIds[4], 1}, names[3],
                                                NormalisableRange<float>(-72, -24, .1f), -45));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{paramIds[5], 1}, names[4],
                                                NormalisableRange<float>(-1, 1, .01f), 0));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{paramIds[6], 1}, names[5], false));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{paramIds[7], 1}, names[6],
                                                NormalisableRange<float>(-12, 6, .1f), 0));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{paramIds[8], 1}, names[7], false));
    return l;
}
constexpr const char *names[] = {"Default Programme", "Podcast",         "Interview",
                                 "Voiceover",         "Livestream",      "Music Playlist",
                                 "Mixed Programme",   "Gentle Balancing"};
constexpr float presets[8][9] = {{1, 9, 12, 0, -45, 0, 0, 0, 0},  {1, 9, 12, 0, -42, -.1f, 1, 0, 0},
                                 {1, 12, 12, 0, -45, 0, 0, 0, 0}, {1, 6, 9, 0, -42, .1f, 1, 0, 0},
                                 {1, 9, 15, 1, -42, 0, 0, -1, 0}, {2, 6, 9, 0, -48, 0, 0, -1, 0},
                                 {1, 9, 12, 0, -45, 0, 0, -1, 0}, {0, 3, 6, 0, -42, 0, 0, 0, 0}};
} // namespace
PlaylistProcessor::PlaylistProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "VocalisPlaylistState", layout())
{
    for (int i = 0; i < 9; ++i)
        values[i] = state.getParameter(paramIds[i]);
    static_assert(std::atomic<float>::is_always_lock_free);
}
bool PlaylistProcessor::isBusesLayoutSupported(const BusesLayout &b) const
{
    auto s = b.getMainInputChannelSet();
    return (s == juce::AudioChannelSet::mono() || s == juce::AudioChannelSet::stereo()) &&
           s == b.getMainOutputChannelSet();
}
void PlaylistProcessor::prepareToPlay(double sr, int)
{
    engine.prepare(sr);
    setLatencySamples(engine.latency());
    reset();
}
void PlaylistProcessor::reset()
{
    engine.reset();
    clipped = false;
    detector = -120;
    applied = 0;
    activity = false;
    for (auto &p : inputPeak)
        p = 0;
    for (auto &p : outputPeak)
        p = 0;
}
void PlaylistProcessor::run(juce::AudioBuffer<float> &b, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    playlist::Controls p;
    const double targets[] = {-24, -18, -14};
    p.target = targets[juce::jlimit(0, 2, int(vocalis::claprt::read(*values[0])))];
    p.up = vocalis::claprt::read(*values[1]);
    p.down = vocalis::claprt::read(*values[2]);
    p.fast = vocalis::claprt::read(*values[3]) > .5f;
    p.threshold = vocalis::claprt::read(*values[4]);
    p.tone = vocalis::claprt::read(*values[5]);
    p.tonal = vocalis::claprt::read(*values[6]) > .5f;
    p.output = vocalis::claprt::read(*values[7]);
    p.bypass = bypassed || vocalis::claprt::read(*values[8]) > .5f;
    auto r = engine.process(b.getArrayOfWritePointers(), b.getNumChannels(), b.getNumSamples(), p);
    if (b.getNumSamples() == 0)
        return;
    for (int i = 0; i < 2; ++i)
    {
        inputPeak[i].store(std::max(inputPeak[i].load(), r.input[i]));
        outputPeak[i].store(std::max(outputPeak[i].load(), r.output[i]));
    }
    detector = r.level;
    applied = r.gain;
    activity = r.active;
    if (r.clip)
        clipped = true;
}
void PlaylistProcessor::processBlock(juce::AudioBuffer<float> &b, juce::MidiBuffer &)
{
    run(b, false);
}
void PlaylistProcessor::processBlockBypassed(juce::AudioBuffer<float> &b, juce::MidiBuffer &)
{
    run(b, true);
}
void PlaylistProcessor::setCurrentProgram(int n)
{
    if (n < 0 || n >= 8)
        return;
    program = n;
    for (int i = 0; i < 9; ++i)
    {
        auto *p = state.getParameter(paramIds[i]);
        p->setValueNotifyingHost(p->convertTo0to1(presets[n][i]));
    }
}
const juce::String PlaylistProcessor::getProgramName(int n)
{
    return n >= 0 && n < 8 ? names[n] : "";
}
bool PlaylistProcessor::matchesCurrentProgram() const
{
    const int index = program.load();
    if (index < 0 || index >= 8)
        return false;
    for (int i = 0; i < 9; ++i)
        if (std::abs(vocalis::claprt::read(*values[i]) - presets[index][i]) > 0.001f)
            return false;
    return true;
}
void PlaylistProcessor::getStateInformation(juce::MemoryBlock &b)
{
    auto tree = vocalis::claprt::snapshot(state);
    tree.setProperty("schemaVersion", 1, nullptr);
    tree.setProperty("factoryId", program.load(), nullptr);
    auto xml = tree.createXml();
    copyXmlToBinary(*xml, b);
}
void PlaylistProcessor::setStateInformation(const void *data, int size)
{
    restoreState(data, size);
}
bool PlaylistProcessor::restoreState(const void *data, int size)
{
    if (data == nullptr || size <= 0)
        return false;
    auto xml = getXmlFromBinary(data, size);
    if (!xml || !xml->hasTagName("VocalisPlaylistState"))
        return false;
    auto tree = juce::ValueTree::fromXml(*xml);
    if (int(tree.getProperty("schemaVersion", 1)) > 1)
        return false;
    // Validate the whole snapshot before publishing any parameter or metadata.
    // XML properties are strings: reject partial numeric conversions ("garbage" -> 0).
    std::array<bool, 9> seen{};
    bool hasParameters = false;
    for (auto child : tree)
    {
        const auto id = child.getProperty("id").toString();
        auto *p = state.getParameter(id);
        if (!p)
            continue; // Retain forward-compatible unknown properties/parameters.
        int index = 0;
        while (id != paramIds[index])
            ++index;
        if (seen[index] || !child.hasType("PARAM") || !child.hasProperty("value"))
            return false;
        seen[index] = hasParameters = true;
        const auto text = child.getProperty("value").toString().trim();
        const auto *start = text.toRawUTF8();
        const auto *end = start + text.getNumBytesAsUTF8();
        double parsed = 0;
        const auto result = std::from_chars(start, end, parsed);
        const float v = float(parsed);
        if (result.ec != std::errc{} || result.ptr != end || !std::isfinite(v))
            return false;
        child.setProperty("value", p->convertFrom0to1(juce::jlimit(0.f, 1.f, p->convertTo0to1(v))),
                          nullptr);
    }
    if (!hasParameters)
        return false;
    program = juce::jlimit(0, 7, int(tree.getProperty("factoryId", 0)));
    vocalis::claprt::restore(state, tree);
    return true;
}
bool PlaylistProcessor::savePreset(const juce::File &f)
{
    juce::MemoryBlock b;
    getStateInformation(b);
    return f.replaceWithData(b.getData(), b.getSize());
}
bool PlaylistProcessor::loadPreset(const juce::File &f)
{
    juce::MemoryBlock b;
    if (!f.loadFileAsData(b))
        return false;
    return restoreState(b.getData(), int(b.getSize()));
}
juce::AudioProcessorEditor *PlaylistProcessor::createEditor()
{
    return new PlaylistEditor(*this);
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new PlaylistProcessor;
}
