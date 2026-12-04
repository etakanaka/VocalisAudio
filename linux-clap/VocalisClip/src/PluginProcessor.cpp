// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "RtParameterState.h"
#include "PluginEditor.h"
#include "DSP/ClipEngine.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>

namespace {
constexpr const char* posId = "vc_positive_threshold";
constexpr const char* negId = "vc_negative_threshold";
constexpr const char* linkId = "vc_link_thresholds";
constexpr const char* qualityId = "vc_quality";
constexpr const char* gainId = "vc_makeup_gain";
constexpr const char* bypassId = "vc_bypass";
constexpr const char* presetNames[] = {"Gentle Voice Repair", "Digital Hard Clipping", "Interview Overload", "Moderate Peak Damage", "Asymmetric Clipping"};
float db(float a) { return 20.0f * std::log10(std::max(a, 1.0e-6f)); }
}

juce::AudioProcessorValueTreeState::ParameterLayout VocalisClipProcessor::createParameterLayout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{posId, 1}, "Positive Threshold", NormalisableRange<float>(-26.0f, 6.0f, 0.01f), -0.2f, "dBFS"));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{negId, 1}, "Negative Threshold", NormalisableRange<float>(-26.0f, 6.0f, 0.01f), -0.2f, "dBFS"));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{linkId, 1}, "Link Thresholds", true));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{qualityId, 1}, "Quality", StringArray{"LOW", "MEDIUM", "HIGH"}, 1));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{gainId, 1}, "Makeup Gain", NormalisableRange<float>(-24.0f, 12.0f, 0.01f), 0.0f, "dB"));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{bypassId, 1}, "Bypass", false));
    return p;
}

VocalisClipProcessor::VocalisClipProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::mono(), true)
                                      .withOutput("Output", juce::AudioChannelSet::mono(), true)),
      state(*this, nullptr, "VocalisClipState", createParameterLayout()) {
    positive = state.getParameter(posId);
    negative = state.getParameter(negId);
    link = state.getParameter(linkId);
    quality = state.getParameter(qualityId);
    makeup = state.getParameter(gainId);
    bypass = state.getParameter(bypassId);
    static_assert(std::atomic<float>::is_always_lock_free);
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
    for (auto* parameter : {positive, negative, link})
        parameter->addListener(this);
    worker = std::thread([this] { detectorThread(); });
}

VocalisClipProcessor::~VocalisClipProcessor() {
    stopping.store(true, std::memory_order_release);
    if (worker.joinable()) worker.join();
    for (auto* parameter : {positive, negative, link})
        parameter->removeListener(this);
}

void VocalisClipProcessor::prepareToPlay(double rate, int) {
    currentSampleRate=std::max(1.0,rate);
    reset();
}
void VocalisClipProcessor::reset() {
    gainState = {1.0f, 1.0f};
    for (auto& peak : inPeak) peak.store(0);
    for (auto& peak : outPeak) peak.store(0);
    for (auto& bin : histogram) bin.store(0);
    if (scanState.load() == 1 || scanState.load() == 2) cancelDetect();
}
void VocalisClipProcessor::releaseResources() {}
bool VocalisClipProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    return in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::mono();
}
float VocalisClipProcessor::dbToAmplitude(float x) noexcept { return std::pow(10.0f, x / 20.0f); }

void VocalisClipProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const auto channels = juce::jmin(1, buffer.getNumChannels());
    if (channels == 0) return;
    const auto frames = buffer.getNumSamples();
    const float posDb = vocalis::claprt::read(*positive);
    const float negDb = vocalis::claprt::read(*negative);
    float pos = dbToAmplitude(posDb), neg = dbToAmplitude(negDb);
    const bool linked = vocalis::claprt::read(*link) > 0.5f;
    if (linked) pos = neg = std::min(pos, neg);
    const int q = static_cast<int>(vocalis::claprt::read(*quality));
    const auto mode = q <= 0 ? vocalis::clip::Quality::low : q == 1 ? vocalis::clip::Quality::medium : vocalis::clip::Quality::high;
    const float targetGain = dbToAmplitude(vocalis::claprt::read(*makeup));
    const bool isBypassed = vocalis::claprt::read(*bypass) > 0.5f;
    float peakIn[2]{}, peakOut[2]{};
    std::array<std::uint32_t,histogramBins> blockHistogram{};
    const float histogramDecay=std::exp(-static_cast<float>(frames)/(static_cast<float>(currentSampleRate)*0.75f));
    const float meterDecay=std::exp(-static_cast<float>(frames)/(static_cast<float>(currentSampleRate)*0.75f));
    const int scan = scanState.load(std::memory_order_acquire);
    if (scan == 1 && channels > 0) {
        if (auto* playHead=getPlayHead()) {
            if (auto position=playHead->getPosition()) {
                const auto hostSample=position->getTimeInSamples();
                if(hostSample.hasValue()) {
                    const auto expected=expectedHostSample.load(std::memory_order_relaxed);
                    if(expected>=0 && *hostSample!=expected) { cancelDetect(); }
                    else expectedHostSample.store(*hostSample+frames,std::memory_order_relaxed);
                }
            }
        }
    }
    if (scan == 1 && channels > 0 && scanState.load(std::memory_order_acquire)==1) {
        auto offset = capturedFrames.load(std::memory_order_relaxed);
        const auto count = std::min<int>(frames, static_cast<int>(scanFrames) - offset);
        for (int ch = 0; ch < channels; ++ch)
            std::copy_n(buffer.getReadPointer(ch), count, scanBuffer[static_cast<std::size_t>(ch)].data() + offset);
        capturedChannels.store(channels, std::memory_order_relaxed);
        offset += count;
        capturedFrames.store(offset, std::memory_order_relaxed);
        if (offset >= static_cast<int>(scanFrames)) {
            scanState.store(2, std::memory_order_release);
            status.store(static_cast<int>(DetectStatus::analysing), std::memory_order_release);
        }
    }
    for (int ch = 0; ch < channels; ++ch) {
        auto* samples = buffer.getWritePointer(ch);
        for (int i = 0; i < frames; ++i) {
            const float v = samples[i];
            if (!std::isfinite(v)) { samples[i]=0.0f; continue; }
            {
                peakIn[ch] = std::max(peakIn[ch], std::abs(v));
                const int bin = juce::jlimit(0, histogramBins - 1, static_cast<int>((std::clamp(v, -2.0f, 2.0f) + 2.0f) * (histogramBins / 4.0f)));
                ++blockHistogram[static_cast<std::size_t>(bin)];
            }
        }
        if (!isBypassed) vocalis::clip::repair(samples, static_cast<std::size_t>(frames), pos, neg, mode);
        for (int i = 0; i < frames; ++i) {
            float gain = targetGain;
            gainState[ch] += (targetGain - gainState[ch]) * 0.002f;
            gain = gainState[ch];
            if (!isBypassed) samples[i] *= gain;
            if (std::isfinite(samples[i])) peakOut[ch] = std::max(peakOut[ch], std::abs(samples[i]));
        }
    }
    for (int ch = 0; ch < 1; ++ch) {
        const auto index=static_cast<std::size_t>(ch);
        const float oldIn=inPeak[index].load(std::memory_order_relaxed),oldOut=outPeak[index].load(std::memory_order_relaxed);
        inPeak[index].store(std::max(peakIn[std::min(ch, channels - 1)],oldIn*meterDecay),std::memory_order_relaxed);
        outPeak[index].store(std::max(peakOut[std::min(ch, channels - 1)],oldOut*meterDecay),std::memory_order_relaxed);
    }
    inPeak[1].store(0.0f, std::memory_order_relaxed);
    outPeak[1].store(0.0f, std::memory_order_relaxed);
    for(int i=0;i<histogramBins;++i) {
        auto& bin=histogram[static_cast<std::size_t>(i)];
        bin.store(bin.load(std::memory_order_relaxed)*histogramDecay+static_cast<float>(blockHistogram[static_cast<std::size_t>(i)]),std::memory_order_relaxed);
    }
}
void VocalisClipProcessor::processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) {}
juce::AudioProcessorEditor* VocalisClipProcessor::createEditor() { return new VocalisClipEditor(*this); }
juce::AudioProcessorParameter* VocalisClipProcessor::getBypassParameter() const { return state.getParameter(bypassId); }

void VocalisClipProcessor::startDetect() noexcept {
    int expected = 0;
    if (!scanState.compare_exchange_strong(expected, 1, std::memory_order_acq_rel)) {
        if (expected == 1) cancelDetect();
        return;
    }
    capturedFrames.store(0, std::memory_order_relaxed);
    capturedChannels.store(0, std::memory_order_relaxed);
    expectedHostSample.store(-1,std::memory_order_relaxed);
    scanRevision.store(thresholdRevision.load(std::memory_order_acquire), std::memory_order_release);
    resultAvailable.store(false, std::memory_order_release);
    status.store(static_cast<int>(DetectStatus::collecting), std::memory_order_release);
}
void VocalisClipProcessor::cancelDetect() noexcept {
    int expected=1;
    if (scanState.compare_exchange_strong(expected,0,std::memory_order_acq_rel)) {
        capturedFrames.store(0, std::memory_order_relaxed);
        status.store(static_cast<int>(DetectStatus::cancelled), std::memory_order_release);
        return;
    }
    expected=2;
    if (scanState.compare_exchange_strong(expected,0,std::memory_order_acq_rel)) {
        capturedFrames.store(0, std::memory_order_relaxed);
        status.store(static_cast<int>(DetectStatus::cancelled), std::memory_order_release);
    }
}
bool VocalisClipProcessor::consumeDetection(vocalis::clip::Detection& d, std::uint64_t& revision) noexcept {
    if (!resultAvailable.exchange(false, std::memory_order_acq_rel)) return false;
    d = result;
    revision = scanRevision.load(std::memory_order_acquire);
    scanState.store(0, std::memory_order_release);
    return true;
}
bool VocalisClipProcessor::applyDetection(const vocalis::clip::Detection& d, std::uint64_t expectedRevision) {
    if (!d.reliable || expectedRevision != thresholdRevision.load(std::memory_order_acquire)) {
        status.store(static_cast<int>(DetectStatus::stale), std::memory_order_release);
        return false;
    }
    float p = vocalis::claprt::read(*positive), n = vocalis::claprt::read(*negative);
    const bool foundPositive=d.positiveRuns>0, foundNegative=d.negativeRuns>0;
    const bool isLinked=vocalis::claprt::read(*link) > 0.5f;
    if(isLinked) {
        if(foundPositive && foundNegative) p=n=std::max(d.positive,d.negative);
        else if(foundPositive) p=n=d.positive;
        else if(foundNegative) p=n=d.negative;
    } else {
        if(foundPositive) p=d.positive;
        if(foundNegative) n=d.negative;
    }
    preDetectPositive = vocalis::claprt::read(*positive);
    preDetectNegative = vocalis::claprt::read(*negative);
    hasRevert.store(true, std::memory_order_release);
    applyingAuto.store(true, std::memory_order_release);
    auto* pp = state.getParameter(posId);
    auto* np = state.getParameter(negId);
    if(foundPositive || isLinked) {
        pp->beginChangeGesture(); pp->setValueNotifyingHost(pp->convertTo0to1(db(p))); pp->endChangeGesture();
    }
    if((foundNegative && !isLinked) || isLinked) {
        np->beginChangeGesture(); np->setValueNotifyingHost(np->convertTo0to1(db(n))); np->endChangeGesture();
    }
    applyingAuto.store(false, std::memory_order_release);
    status.store(static_cast<int>(DetectStatus::detected), std::memory_order_release);
    return true;
}
bool VocalisClipProcessor::revertDetection() {
    if (!hasRevert.exchange(false, std::memory_order_acq_rel)) return false;
    applyingAuto.store(true, std::memory_order_release);
    auto* pp = state.getParameter(posId); auto* np = state.getParameter(negId);
    pp->beginChangeGesture(); np->beginChangeGesture();
    pp->setValueNotifyingHost(pp->convertTo0to1(preDetectPositive));
    np->setValueNotifyingHost(np->convertTo0to1(preDetectNegative));
    pp->endChangeGesture(); np->endChangeGesture();
    applyingAuto.store(false, std::memory_order_release);
    status.store(static_cast<int>(DetectStatus::ready), std::memory_order_release);
    return true;
}
void VocalisClipProcessor::detectorThread() {
    while (!stopping.load(std::memory_order_acquire)) {
        const int s = scanState.load(std::memory_order_acquire);
        int expected=2;
        if (s == 2 && scanState.compare_exchange_strong(expected,3,std::memory_order_acq_rel)) {
            const int count = capturedFrames.load(std::memory_order_acquire);
            const int channelCount = capturedChannels.load(std::memory_order_acquire);
            const float* ptrs[2]{scanBuffer[0].data(), scanBuffer[1].data()};
            result = vocalis::clip::analyse(ptrs, static_cast<unsigned>(channelCount), static_cast<std::size_t>(count));
            resultAvailable.store(true, std::memory_order_release);
            status.store(static_cast<int>(result.reliable ? DetectStatus::analysing : result.inconclusive ? DetectStatus::lowConfidence : DetectStatus::noClipping), std::memory_order_release);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}
void VocalisClipProcessor::parameterValueChanged(int index, float value) {
    if (restoring)
        return;
    if (index == positive->getParameterIndex() || index == negative->getParameterIndex()) {
        if (!applyingAuto.load(std::memory_order_acquire))
            thresholdRevision.fetch_add(1, std::memory_order_acq_rel);
        if (link->getValue() > 0.5f && !linking.exchange(true)) {
            auto* target = index == positive->getParameterIndex() ? negative : positive;
            target->setValueNotifyingHost(value);
            linking.store(false, std::memory_order_release);
        }
    } else if (index == link->getParameterIndex() && value > 0.5f && !linking.exchange(true)) {
        negative->setValueNotifyingHost(positive->getValue());
        linking.store(false, std::memory_order_release);
    }
}

void VocalisClipProcessor::applyLinkedHostValue(juce::AudioProcessorParameter& parameter) noexcept {
    if (&parameter == positive || &parameter == negative) {
        if (link->getValue() > 0.5f) {
            auto* target = &parameter == positive ? negative : positive;
            target->setValue(parameter.getValue());
        }
        thresholdRevision.fetch_add(1, std::memory_order_relaxed);
    } else if (&parameter == link && link->getValue() > 0.5f) {
        negative->setValue(positive->getValue());
    }
}

void vocalisClipHostParameterChanged(juce::AudioProcessor& processor,
                                    juce::AudioProcessorParameter& parameter) noexcept {
    static_cast<VocalisClipProcessor&>(processor).applyLinkedHostValue(parameter);
}

void VocalisClipProcessor::setCurrentProgram(int index) {
    index = juce::jlimit(0, getNumPrograms() - 1, index);
    currentProgram.store(index);
    const float thresholds[][2] = {{-1.5f,-1.5f},{-0.8f,-0.8f},{-1.0f,-1.0f},{-2.0f,-2.0f},{-0.8f,-1.8f}};
    auto set = [this](const char* id, float v) { auto* p = state.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); };
    set(posId, thresholds[index][0]); set(negId, thresholds[index][1]);
    if (index == 4) set(linkId, 0.0f);
    state.state.setProperty("factoryProgram", index, nullptr);
}
const juce::String VocalisClipProcessor::getProgramName(int index) { return index >= 0 && index < 5 ? presetNames[index] : juce::String{}; }
void VocalisClipProcessor::getStateInformation(juce::MemoryBlock& dest) { auto copy = vocalis::claprt::snapshot(state); copy.setProperty("factoryProgram", currentProgram.load(), nullptr); juce::MemoryOutputStream stream(dest, false); copy.writeToStream(stream); }
void VocalisClipProcessor::setStateInformation(const void* data, int size) {
    auto tree = juce::ValueTree::readFromData(data, static_cast<size_t>(size));
    if (tree.isValid() && tree.hasType(state.state.getType())) {
        juce::ScopedValueSetter<bool> suppressLinking(restoring, true);
        vocalis::claprt::restore(state, tree);
        thresholdRevision.fetch_add(1, std::memory_order_relaxed);
        currentProgram.store(static_cast<int>(tree.getProperty("factoryProgram", 0)));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalisClipProcessor(); }
