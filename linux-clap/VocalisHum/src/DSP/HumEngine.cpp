// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "HumEngine.h"
#include <algorithm>
#include <complex>

namespace vocalis::hum
{
namespace
{
constexpr double pi = 3.14159265358979323846;
constexpr double butterworthDamping = 1.4142135623730950488;
float finiteSample(float x) noexcept { return std::isfinite(x) ? x : 0.0f; }
}

void HumEngine::prepare(double sr) noexcept
{
    sampleRate = std::isfinite(sr) && sr >= 8000.0 ? sr : 48000.0;
    reset();
    Parameters defaults;
    update(defaults);
    for (auto &f : cuts) f.current = f.target;
    hpG = hpTargetG;
    outputGain = outputGainTarget;
}

void HumEngine::reset() noexcept
{
    for (auto &f : cuts) f.state = {};
    for (auto &f : hp) f = {};
    bypassMix = bypassTarget = removedMix = removedTarget = highPassMix = highPassTarget = 0.0f;
    highPassSlopeMix = highPassSlopeTarget = 0.0;
}

std::array<float, 8> HumEngine::effectiveAttenuation(const Parameters &p) noexcept
{
    std::array<float, 8> result{};
    const float amount = std::clamp(p.amount, 0.0f, 100.0f) * 0.01f;
    for (size_t i = 0; i < result.size(); ++i)
        result[i] = std::clamp(p.attenuation[i], 0.0f, 60.0f) * amount;
    return result;
}

HumEngine::PeakCoefficients HumEngine::peaking(double sr, double hz, double q, double gainDb) noexcept
{
    hz = std::clamp(hz, 1.0, std::max(1.0, sr * 0.475));
    q = std::clamp(q, 0.2, 100.0);
    const double A = std::pow(10.0, gainDb / 40.0);
    return {std::tan(pi * hz / sr), 1.0 / (A * q), (A - 1.0 / A) / q};
}

HumEngine::FilterResponse HumEngine::runFilter(FilterState& state, int channel,
                                                   double input, double g, double a1) noexcept
{
    auto& first = state.integrator1[channel];
    auto& second = state.integrator2[channel];
    // The bilinear state-variable realization keeps both integrator states
    // valid when centre frequency or damping changes.
    const double band = (first + g * (input - second)) * a1;
    const double low = second + g * band;
    first = 2.0 * band - first;
    second = 2.0 * low - second;
    return {band, low};
}

double HumEngine::runPeak(PeakFilter& filter, int channel, double input) noexcept
{
    const auto& c = filter.current;
    const double a1 = 1.0 / (1.0 + c.g * (c.g + c.damping));
    return input + c.bandMix * runFilter(filter.state, channel, input, c.g, a1).band;
}

double HumEngine::highPassG(double sr, double hz) noexcept
{
    return std::tan(pi * std::clamp(hz, 1.0, std::max(1.0, sr * 0.45)) / sr);
}

void HumEngine::update(const Parameters &p) noexcept
{
    const auto depths = effectiveAttenuation(p);
    for (size_t i = 0; i < cuts.size(); ++i)
    {
        const double center = double(p.frequency) * double(i + 1);
        cuts[i].target = peaking(sampleRate, center, p.q, -depths[i]);
    }
    hpTargetG = highPassG(sampleRate, p.highPassCutoff);
    highPassTarget = p.highPassEnabled ? 1.0 : 0.0;
    highPassSlopeTarget = p.highPassSlope != 0 ? 1.0 : 0.0;
    outputGainTarget = std::pow(10.0f, std::clamp(p.outputGainDb, -24.0f, 24.0f) / 20.0f);
    bypassTarget = p.bypass ? 1.0f : 0.0f;
    removedTarget = p.monitorMode == 1 ? 1.0f : 0.0f;
}

void HumEngine::process(float *left, float *right, int n, int channels,
                        const Parameters &p, MeterValues *meters) noexcept
{
    if (left == nullptr || n <= 0) return;
    update(p);
    channels = std::clamp(channels, 1, 2);
    const int ramp = std::max(1, int(sampleRate * 0.02));
    std::array<float, 2> inputMax{}, outputMax{};
    constexpr double coefficientBlend = 1.0 / 32.0;
    for (int index = 0; index < n; ++index)
    {
        for (auto &f : cuts)
        {
            f.current.g += (f.target.g - f.current.g) * coefficientBlend;
            f.current.damping += (f.target.damping - f.current.damping) * coefficientBlend;
            f.current.bandMix += (f.target.bandMix - f.current.bandMix) * coefficientBlend;
        }
        hpG += (hpTargetG - hpG) * coefficientBlend;
        const double hpA1 = 1.0 / (1.0 + hpG * (hpG + butterworthDamping));
        const float blend = 1.0f / float(ramp);
        outputGain += (outputGainTarget - outputGain) * blend;
        bypassMix += (bypassTarget - bypassMix) * blend;
        removedMix += (removedTarget - removedMix) * blend;
        highPassMix += (highPassTarget - highPassMix) * blend;
        highPassSlopeMix += (highPassSlopeTarget - highPassSlopeMix) * blend;
        for (int ch = 0; ch < channels; ++ch)
        {
            float *ptr = ch == 0 ? left : right;
            if (ptr == nullptr) continue;
            const float dry = finiteSample(ptr[index]);
            double harmonicSignal = dry;
            for (auto &f : cuts) harmonicSignal = runPeak(f, ch, harmonicSignal);
            const auto hpFirst = runFilter(hp[0], ch, harmonicSignal, hpG, hpA1);
            const double hp12 = harmonicSignal - butterworthDamping * hpFirst.band - hpFirst.low;
            const auto hpSecond = runFilter(hp[1], ch, hp12, hpG, hpA1);
            const double hp24 = hp12 - butterworthDamping * hpSecond.band - hpSecond.low;
            const double hpSignal = hp12 + (hp24 - hp12) * highPassSlopeMix;
            float wet = float(harmonicSignal + (hpSignal - harmonicSignal) * highPassMix);
            wet *= outputGain;
            const float processed = dry * bypassMix + wet * (1.0f - bypassMix);
            const float removed = (dry - wet) * (1.0f - bypassMix);
            const float out = processed * (1.0f - removedMix) + removed * removedMix;
            ptr[index] = finiteSample(out);
            inputMax[size_t(ch)] = std::max(inputMax[size_t(ch)], std::abs(dry));
            outputMax[size_t(ch)] = std::max(outputMax[size_t(ch)], std::abs(out));
        }
    }
    if (meters != nullptr)
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto index = size_t(ch);
            meters->inputPeak[index].store(std::max(inputMax[index],
                meters->inputPeak[index].load(std::memory_order_relaxed) * 0.92f), std::memory_order_relaxed);
            meters->outputPeak[index].store(std::max(outputMax[index],
                meters->outputPeak[index].load(std::memory_order_relaxed) * 0.92f), std::memory_order_relaxed);
        }
}

double HumEngine::responseDb(double hz, double sr, const Parameters &p) noexcept
{
    if (!(hz > 0.0) || !(sr > 0.0)) return -120.0;
    if (p.bypass) return 0.0;
    const auto depths = effectiveAttenuation(p);
    double db = 20.0 * std::log10(std::max(std::pow(10.0, p.outputGainDb / 20.0), 1.0e-6));
    const std::complex<double> s(0.0, std::tan(pi * hz / sr));
    for (size_t i = 0; i < depths.size(); ++i)
    {
        const auto c = peaking(sr, double(p.frequency) * double(i + 1), p.q, -depths[i]);
        const auto normalised = s / c.g;
        const auto squared = normalised * normalised;
        const auto response = 1.0 + c.bandMix * normalised /
            (squared + c.damping * normalised + 1.0);
        db += 20.0 * std::log10(std::max(std::abs(response), 1.0e-12));
    }
    if (p.highPassEnabled)
    {
        const auto normalised = s / highPassG(sr, p.highPassCutoff);
        const auto squared = normalised * normalised;
        const auto response = squared / (squared + butterworthDamping * normalised + 1.0);
        const double highPassDb = 20.0 * std::log10(std::max(std::abs(response), 1.0e-12));
        db += p.highPassSlope != 0 ? 2.0 * highPassDb : highPassDb;
    }
    return db;
}
} // namespace vocalis::hum
