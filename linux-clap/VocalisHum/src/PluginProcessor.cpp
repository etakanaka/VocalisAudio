// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <complex>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>
#include <juce_dsp/juce_dsp.h>

namespace
{
using namespace vocalis::hum;
struct Preset { float freq, amount, q; std::array<float, 8> cuts; bool hp; float cutoff; int slope; };
static constexpr Preset presets[]{
    {50, 68, 24, {18, 15, 12, 9, 7, 5, 4, 3}, false, 20, 0},
    {60, 68, 24, {18, 15, 12, 9, 7, 5, 4, 3}, false, 20, 0},
    {50, 86, 30, {32, 29, 24, 20, 16, 13, 10, 8}, false, 20, 0},
    {60, 86, 30, {32, 29, 24, 20, 16, 13, 10, 8}, false, 20, 0},
    {50, 72, 22, {22, 19, 15, 11, 8, 6, 4, 3}, true, 32, 0},
    {50, 80, 32, {24, 20, 16, 13, 10, 8, 6, 4}, false, 20, 0},
    {50, 0, 24, {0, 0, 0, 0, 0, 0, 0, 0}, true, 45, 1},
    {50, 0, 24, {0, 0, 0, 0, 0, 0, 0, 0}, true, 8, 0},
    {50, 72, 24, {18, 15, 12, 10, 8, 7, 6, 5}, false, 20, 0}};

constexpr const char *stateType = "VocalisHumState";
juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout p;
    auto hz = NormalisableRange<float>(20.0f, 500.0f, 0.01f);
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::frequency, 1}, "Frequency", hz, 50.0f, "Hz"));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::amount, 1}, "Amount",
                                                   NormalisableRange<float>(0.0f, 100.0f), 72.0f, "%"));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::q, 1}, "Q", 3.0f, 60.0f, 24.0f));
    for (int i = 0; i < 8; ++i)
        p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::harmonic[size_t(i)], 1},
                "Harmonic " + String(i + 1), NormalisableRange<float>(0.0f, 60.0f),
                Parameters{}.attenuation[size_t(i)], "dB"));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{ids::linkMode, 1}, "Link Mode",
                                                   StringArray{"Linked", "Odd/Even", "Unlinked"}, 0));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{ids::highPass, 1}, "High-Pass", false));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::highPassCutoff, 1}, "High-Pass Cutoff",
                                                   NormalisableRange<float>(4.0f, 100.0f, 0.1f), 20.0f, "Hz"));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{ids::highPassSlope, 1}, "High-Pass Slope",
                                                   StringArray{"12 dB/oct", "24 dB/oct"}, 0));
    p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::outputGain, 1}, "Output Gain",
                                                   NormalisableRange<float>(-24.0f, 24.0f, 0.01f), 0.0f, "dB"));
    p.add(std::make_unique<AudioParameterChoice>(ParameterID{ids::monitor, 1}, "Monitor",
                                                   StringArray{"Audio", "Removed"}, 0));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{ids::bypass, 1}, "Bypass", false));
    return p;
}

bool persistsAcrossWindow(const std::vector<float>& samples, double sampleRate, double frequency)
{
    constexpr size_t sections = 4;
    const size_t sectionSize = samples.size() / sections;
    const double radians = -2.0 * juce::MathConstants<double>::pi * frequency / sampleRate;
    const auto step = std::polar(1.0, radians);
    std::array<double, sections> magnitude{};
    for (size_t section = 0; section < sections; ++section)
    {
        std::complex<double> sum{};
        std::complex<double> phasor{1.0, 0.0};
        for (size_t i = 0; i < sectionSize; ++i)
        {
            sum += double(samples[section * sectionSize + i]) * phasor;
            phasor *= step;
        }
        magnitude[section] = std::abs(sum);
    }

    const auto [lo, hi] = std::minmax_element(magnitude.begin(), magnitude.end());
    // Allow amplitude modulation while rejecting energy confined to one voiced burst.
    return *hi > 0.0 && *lo >= 0.2 * *hi;
}

float db(float value) { return 20.0f * std::log10(std::max(value, 1.0e-7f)); }
}

HumProcessor::HumProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::mono(), true)
                         .withOutput("Output", juce::AudioChannelSet::mono(), true)),
      Thread("Vocalis Hum Scan"), state(*this, nullptr, stateType, createParameterLayout())
{
    frequencyValue = state.getParameter(ids::frequency);
    amountValue = state.getParameter(ids::amount);
    qValue = state.getParameter(ids::q);
    for (size_t i = 0; i < harmonicValues.size(); ++i)
        harmonicValues[i] = state.getParameter(ids::harmonic[i]);
    linkValue = state.getParameter(ids::linkMode);
    hpValue = state.getParameter(ids::highPass);
    hpCutoffValue = state.getParameter(ids::highPassCutoff);
    hpSlopeValue = state.getParameter(ids::highPassSlope);
    outputGainValue = state.getParameter(ids::outputGain);
    monitorValue = state.getParameter(ids::monitor);
    bypassValue = state.getParameter(ids::bypass);
    startThread(juce::Thread::Priority::low);
}

HumProcessor::~HumProcessor()
{
    signalThreadShouldExit();
    notify();
    stopThread(1000);
}

juce::AudioProcessorValueTreeState::ParameterLayout HumProcessor::createParameterLayout()
{
    return makeLayout();
}

void HumProcessor::prepareToPlay(double sr, int)
{
    const double rate = std::isfinite(sr) ? std::clamp(sr, 8000.0, 192000.0) : 48000.0;
    currentSampleRate.store(rate, std::memory_order_relaxed);
    engine.prepare(rate);
    setLatencySamples(0);
}

void HumProcessor::reset()
{
    engine.prepare(currentSampleRate.load(std::memory_order_relaxed));
    for (auto &peak : meters.inputPeak) peak.store(0.0f, std::memory_order_relaxed);
    for (auto &peak : meters.outputPeak) peak.store(0.0f, std::memory_order_relaxed);
}

bool HumProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::mono();
}

juce::AudioProcessorParameter *HumProcessor::getBypassParameter() const
{
    return state.getParameter(ids::bypass);
}

vocalis::hum::Parameters HumProcessor::getHumParameters() const noexcept
{
    vocalis::hum::Parameters p;
    p.frequency = vocalis::claprt::read(*frequencyValue);
    p.amount = vocalis::claprt::read(*amountValue);
    p.q = vocalis::claprt::read(*qValue);
    for (size_t i = 0; i < p.attenuation.size(); ++i)
        p.attenuation[i] = vocalis::claprt::read(*harmonicValues[i]);
    p.linkMode = int(vocalis::claprt::read(*linkValue));
    p.highPassEnabled = vocalis::claprt::read(*hpValue) >= 0.5f;
    p.highPassCutoff = vocalis::claprt::read(*hpCutoffValue);
    p.highPassSlope = int(vocalis::claprt::read(*hpSlopeValue));
    p.outputGainDb = vocalis::claprt::read(*outputGainValue);
    p.monitorMode = int(vocalis::claprt::read(*monitorValue));
    p.bypass = vocalis::claprt::read(*bypassValue) >= 0.5f;
    return p;
}

void HumProcessor::pushAnalysisSamples(const juce::AudioBuffer<float> &b, int inputs) noexcept
{
    if (inputs <= 0 || b.getNumSamples() <= 0) return;
    auto *l = b.getReadPointer(0);
    auto *r = inputs > 1 ? b.getReadPointer(1) : nullptr;
    auto index = analysisWrite.load(std::memory_order_relaxed);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float x = r ? 0.5f * (l[i] + r[i]) : l[i];
        analysisRing[size_t(index % analysisCapacity)].store(std::isfinite(x) ? x : 0.0f,
                                                            std::memory_order_relaxed);
        ++index;
    }
    analysisWrite.store(index, std::memory_order_release);
}

void HumProcessor::render(juce::AudioBuffer<float> &b, bool forceBypass)
{
    juce::ScopedNoDenormals noDenormals;
    const int inputs = getTotalNumInputChannels();
    const int outputs = getTotalNumOutputChannels();
    for (int c = inputs; c < outputs; ++c) b.clear(c, 0, b.getNumSamples());
    if (inputs == 0 || b.getNumSamples() == 0) return;
    pushAnalysisSamples(b, inputs);
    auto p = getHumParameters();
    p.bypass = p.bypass || forceBypass;
    engine.process(b.getWritePointer(0), outputs > 1 ? b.getWritePointer(1) : nullptr,
                   b.getNumSamples(), outputs, p, &meters);
}

void HumProcessor::processBlock(juce::AudioBuffer<float> &b, juce::MidiBuffer &m)
{
    m.clear(); render(b, false);
}
void HumProcessor::processBlockBypassed(juce::AudioBuffer<float> &b, juce::MidiBuffer &m)
{
    m.clear(); render(b, true);
}

const char *HumProcessor::presetName(int index)
{
    static constexpr const char *names[]{"Gentle 50 Hz Hum", "Gentle 60 Hz Hum", "Strong 50 Hz Buzz",
        "Strong 60 Hz Buzz", "Dialogue Hum Cleanup", "Electrical Interference", "Low Rumble",
        "DC Offset Cleanup", "Manual Precision"};
    return juce::isPositiveAndBelow(index, 9) ? names[index] : "";
}
const juce::String HumProcessor::getProgramName(int i) { return presetName(i); }

juce::String HumProcessor::getPresetDisplayName()
{
    const int index = getCurrentProgram();
    const auto& preset = presets[index];
    const auto current = getHumParameters();
    // Allow float round-trip error from the normalised host values.
    const auto matches = [](float a, float b) { return std::abs(a - b) <= 0.0001f; };
    if (!matches(current.frequency, preset.freq) || !matches(current.amount, preset.amount)
        || !matches(current.q, preset.q) || current.highPassEnabled != preset.hp
        || !matches(current.highPassCutoff, preset.cutoff) || current.highPassSlope != preset.slope)
        return "Custom";

    for (size_t i = 0; i < preset.cuts.size(); ++i)
        if (!matches(current.attenuation[i], preset.cuts[i]))
            return "Custom";

    return presetName(index);
}

void HumProcessor::setCurrentProgram(int index)
{
    if (!juce::isPositiveAndBelow(index, getNumPrograms())) return;
    const auto set = [this](const char *id, float value)
    {
        auto *param = state.getParameter(id);
        param->beginChangeGesture(); param->setValueNotifyingHost(param->convertTo0to1(value)); param->endChangeGesture();
    };
    const auto &preset = presets[index];
    set(ids::frequency, preset.freq); set(ids::amount, preset.amount); set(ids::q, preset.q);
    for (size_t i = 0; i < 8; ++i) set(ids::harmonic[i], preset.cuts[i]);
    set(ids::highPass, preset.hp ? 1.0f : 0.0f); set(ids::highPassCutoff, preset.cutoff);
    set(ids::highPassSlope, float(preset.slope));
    presetIndex.store(index);
}

void HumProcessor::getStateInformation(juce::MemoryBlock &d)
{
    auto t = vocalis::claprt::snapshot(state); t.setProperty("schemaVersion", 1, nullptr);
    t.setProperty("factoryPreset", presetIndex.load(), nullptr);
    if (auto xml = t.createXml()) copyXmlToBinary(*xml, d);
}

void HumProcessor::setStateInformation(const void *data, int size)
{
    if (!data || size <= 0 || size > 1024 * 1024) return;
    auto xml = getXmlFromBinary(data, size);
    if (!xml || !xml->hasTagName(stateType)) return;
    auto tree = juce::ValueTree::fromXml(*xml);
    if (int(tree.getProperty("schemaVersion", 1)) != 1) return;
    // APVTS owns canonical parameter values; malformed/older host trees are ignored.
    vocalis::claprt::restore(state, tree);
    presetIndex.store(juce::jlimit(0, getNumPrograms() - 1, int(tree.getProperty("factoryPreset", 0))));
}

void HumProcessor::requestScan() noexcept
{
    scanCancelled.store(false, std::memory_order_release);
    scanStart.store(analysisWrite.load(std::memory_order_acquire), std::memory_order_release);
    scanFrequency.store(0.0f, std::memory_order_relaxed);
    scanConfidence.store(0.0f, std::memory_order_relaxed);
    scanStatus.store(ScanStatus::scanning, std::memory_order_release);
    scanRequested.store(true, std::memory_order_release);
    notify();
}

void HumProcessor::cancelScan() noexcept
{
    scanCancelled.store(true, std::memory_order_release);
    scanRequested.store(false, std::memory_order_release);
    scanStatus.store(ScanStatus::ready, std::memory_order_release);
    notify();
}

void HumProcessor::applyScanFrequency(float hz)
{
    if (scanStatus.load(std::memory_order_acquire) != ScanStatus::detected ||
        scanFrequency.load(std::memory_order_acquire) != hz || hz < 20.0f || hz > 500.0f)
        return;
    auto *parameter = state.getParameter(ids::frequency);
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost(parameter->convertTo0to1(hz));
    parameter->endChangeGesture();
}

void HumProcessor::run()
{
    while (!threadShouldExit())
    {
        if (!scanRequested.exchange(false, std::memory_order_acq_rel)) { wait(25); continue; }
        const uint64_t start = scanStart.load(std::memory_order_acquire);
        const double scanRate = currentSampleRate.load(std::memory_order_relaxed);
        const size_t wanted = std::min(analysisCapacity, size_t(std::round(scanRate * 2.0)));
        const auto timeout = juce::Time::getMillisecondCounterHiRes() + 8000.0;
        while (!threadShouldExit() && !scanCancelled.load(std::memory_order_acquire) &&
               analysisWrite.load(std::memory_order_acquire) - start < wanted &&
               juce::Time::getMillisecondCounterHiRes() < timeout) wait(10);
        if (threadShouldExit()) break;
        if (scanCancelled.load(std::memory_order_acquire)) continue;
        const uint64_t end = analysisWrite.load(std::memory_order_acquire);
        if (end - start < wanted)
        {
            scanStatus.store(ScanStatus::noHum, std::memory_order_release);
            continue;
        }
        std::vector<float> samples(wanted);
        const uint64_t first = end - wanted;
        for (size_t i = 0; i < wanted; ++i)
            samples[i] = analysisRing[size_t((first + i) % analysisCapacity)].load(std::memory_order_relaxed);
        size_t fftSize = 1;
        while (fftSize < wanted) fftSize <<= 1;
        const int order = int(std::log2(double(fftSize)));
        juce::dsp::FFT fft(order);
        std::vector<float> spectrum(2 * fftSize, 0.0f);
        double mean = 0.0;
        for (float x : samples) mean += x;
        mean /= double(samples.size());
        double rms = 0.0;
        for (size_t i = 0; i < wanted; ++i)
        {
            const float window = 0.5f - 0.5f * std::cos(2.0f * 3.14159265358979323846f * float(i) / float(wanted - 1));
            const float x = float(samples[i] - mean) * window;
            spectrum[i] = x; rms += double(x) * x;
        }
        rms = std::sqrt(rms / double(wanted));
        if (rms < 1.0e-6)
        {
            scanStatus.store(ScanStatus::noHum, std::memory_order_release);
            continue;
        }
        fft.performFrequencyOnlyForwardTransform(spectrum.data());
        if (scanCancelled.load(std::memory_order_acquire)) continue;
        const double binHz = scanRate / double(fftSize);
        const size_t bins = fftSize / 2;
        auto peakAt = [&](double hz)
        {
            const int center = int(std::round(hz / binHz));
            float peak = 0.0f;
            for (int d = -1; d <= 1; ++d)
                if (center + d > 1 && size_t(center + d) < bins)
                    peak = std::max(peak, spectrum[size_t(center + d)]);
            return peak;
        };
        auto floorAt = [&](double hz)
        {
            const int center = int(std::round(hz / binHz));
            std::array<float, 12> values{};
            int n = 0;
            for (int d = -8; d <= 8; ++d)
            {
                if (std::abs(d) <= 2 || center + d <= 1 || size_t(center + d) >= bins) continue;
                values[size_t(n++)] = spectrum[size_t(center + d)];
            }
            std::sort(values.begin(), values.begin() + n);
            return n > 0 ? values[size_t(n / 2)] : 1.0e-9f;
        };
        double bestScore = 0.0, secondScore = 0.0, bestHz = 0.0;
        int bestHits = 0;
        for (double candidate = 20.0; candidate <= 500.0; candidate += std::max(0.15, binHz * 0.25))
        {
            if (scanCancelled.load(std::memory_order_acquire)) break;
            double score = 0.0; int hits = 0;
            for (int harmonic = 1; harmonic <= 8; ++harmonic)
            {
                const double hz = candidate * harmonic;
                if (hz >= scanRate * 0.47) break;
                const float peak = peakAt(hz), floor = floorAt(hz);
                const double prominence = db(peak) - db(floor);
                if (prominence > 3.0)
                {
                    ++hits;
                    const double weight = harmonic == 1 ? 1.4 : (harmonic <= 4 ? 1.0 : 0.65);
                    score += weight * std::min(prominence, 30.0);
                }
            }
            // Mild mains priors resolve close candidates without forcing a 50/60 Hz result.
            const double mainsDistance = std::min(std::abs(candidate - 50.0), std::abs(candidate - 60.0));
            score += 2.0 * std::exp(-mainsDistance / 1.5);
            if (hits >= 2 && score > bestScore)
            {
                secondScore = bestScore; bestScore = score; bestHz = candidate; bestHits = hits;
            }
            else if (hits >= 2 && score > secondScore) secondScore = score;
        }
        if (scanCancelled.load(std::memory_order_acquire)) continue;
        const double separation = bestScore > 0.0 ? (bestScore - secondScore) / bestScore : 0.0;
        double confidence = std::clamp(0.10 * bestHits + 0.55 * separation +
                                       0.025 * (bestScore / std::max(1, bestHits)), 0.0, 1.0);
        // Harmonic musical notes and sustained voiced fundamentals are spectrally
        // indistinguishable from hum in a single window. Keep non-mains candidates
        // available as suggestions, but never auto-apply them from this detector.
        if (bestHz > 0.0 && std::min(std::abs(bestHz - 50.0), std::abs(bestHz - 60.0)) <= 2.0
            && confidence >= 0.38)
        {
            int persistent = 0;
            for (int harmonic = 1; harmonic <= 8 && persistent < 2; ++harmonic)
            {
                const auto hz = bestHz * harmonic;
                if (db(peakAt(hz)) - db(floorAt(hz)) >= 10.0f &&
                    persistsAcrossWindow(samples, scanRate, hz))
                    ++persistent;
            }
            if (persistent < 2) confidence = std::min(confidence, 0.37);
        }
        else if (bestHz > 0.0)
            confidence = std::min(confidence, 0.37);
        if (scanCancelled.load(std::memory_order_acquire)) continue;
        if (scanRate != currentSampleRate.load(std::memory_order_relaxed))
        {
            scanStatus.store(ScanStatus::noHum, std::memory_order_release);
            continue;
        }
        if (bestHz > 0.0 && bestHits >= 2 && confidence >= 0.38)
        {
            scanFrequency.store(float(bestHz), std::memory_order_release);
            scanConfidence.store(float(confidence), std::memory_order_release);
            scanStatus.store(ScanStatus::detected, std::memory_order_release);
            const float acceptedHz = float(bestHz);
            juce::WeakReference<HumProcessor> weak(this);
            juce::MessageManager::callAsync([weak, acceptedHz]
            {
                if (weak != nullptr) weak->applyScanFrequency(acceptedHz);
            });
        }
        else if (bestHz > 0.0)
        {
            scanFrequency.store(float(bestHz), std::memory_order_release);
            scanConfidence.store(float(confidence), std::memory_order_release);
            scanStatus.store(ScanStatus::lowConfidence, std::memory_order_release);
        }
        else scanStatus.store(ScanStatus::noHum, std::memory_order_release);
    }
}

juce::AudioProcessorEditor *HumProcessor::createEditor() { return new HumEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new HumProcessor(); }
