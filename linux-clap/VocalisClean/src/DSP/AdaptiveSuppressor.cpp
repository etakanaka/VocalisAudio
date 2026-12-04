// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "AdaptiveSuppressor.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace clean::dsp
{
namespace
{
constexpr float powerFloor = 1.0e-20f;
constexpr float twoPi = 2.0f * std::numbers::pi_v<float>;
}

AdaptiveSuppressor::AdaptiveSuppressor()
{
    const auto bits = 10;
    for (int i = 0; i < fftSize; ++i)
    {
        unsigned reversed = 0;
        for (int bit = 0; bit < bits; ++bit)
            reversed = (reversed << 1) | ((unsigned(i) >> bit) & 1u);
        bitReverse[size_t(i)] = static_cast<std::uint16_t>(reversed);
        window[size_t(i)] = .5f - .5f * std::cos(twoPi * float(i) / float(fftSize));
    }
    for (int k = 0; k < fftSize / 2; ++k)
        twiddles[size_t(k)] = std::polar(1.0f, -twoPi * float(k) / float(fftSize));
    for (int phase = 0; phase < hopSize; ++phase)
    {
        float sum = 0.0f;
        for (int overlap = 0; overlap < fftSize / hopSize; ++overlap)
        {
            const float w = window[size_t(phase + overlap * hopSize)];
            sum += w * w;
        }
        overlapNormalisation[size_t(phase)] = sum > 1.0e-8f ? sum : 1.0f;
    }
    reset();
}

void AdaptiveSuppressor::prepare(double sr, int, int channels) noexcept
{
    sampleRate = std::isfinite(sr) && sr >= 8000.0 ? sr : 48000.0;
    preparedChannels = std::clamp(channels, 1, maxChannels);
    reset();
}

void AdaptiveSuppressor::reset() noexcept
{
    sampleCounter = 0;
    for (auto &x : inputRing) x.fill(0.0f);
    for (auto &x : dryDelay) x.fill(0.0f);
    for (auto &x : overlapRing) x.fill(0.0f);
    for (auto &x : spectra) x.fill(Complex{});
    linkedPower.fill(powerFloor);
    previousPower.fill(powerFloor);
    noisePower.fill(powerFloor);
    rawGain.fill(1.0f);
    smoothedGain.fill(1.0f);
    noiseEstimateReady = false;
    speechPresence = 0.0f;
    strengthSmoothed = 0.0f;
    bypassSmoothed = 0.0f;
    meterReduction = 0.0f;
}

float AdaptiveSuppressor::finiteSample(float value) noexcept
{
    return std::isfinite(value) ? std::clamp(value, -16.0f, 16.0f) : 0.0f;
}

void AdaptiveSuppressor::transform(Spectrum &data, bool inverse) noexcept
{
    for (int i = 0; i < fftSize; ++i)
    {
        const auto reversed = int(bitReverse[size_t(i)]);
        if (reversed > i)
            std::swap(data[size_t(i)], data[size_t(reversed)]);
    }

    for (int length = 2; length <= fftSize; length <<= 1)
    {
        const int half = length >> 1;
        const int twiddleStep = fftSize / length;
        for (int start = 0; start < fftSize; start += length)
            for (int j = 0; j < half; ++j)
            {
                Complex twiddle = twiddles[size_t(j * twiddleStep)];
                if (inverse)
                    twiddle = std::conj(twiddle);
                const auto even = data[size_t(start + j)];
                const auto odd = data[size_t(start + j + half)] * twiddle;
                data[size_t(start + j)] = even + odd;
                data[size_t(start + j + half)] = even - odd;
            }
    }

    if (inverse)
    {
        constexpr float reciprocalSize = 1.0f / float(fftSize);
        for (auto &sample : data)
            sample *= reciprocalSize;
    }
}

void AdaptiveSuppressor::processFrame(std::int64_t currentSample, int activeChannels,
                                      float reductionStrength) noexcept
{
    const auto frameStart = currentSample - (fftSize - 1);
    for (int channel = 0; channel < activeChannels; ++channel)
    {
        auto &spectrum = spectra[size_t(channel)];
        for (int i = 0; i < fftSize; ++i)
        {
            const auto sourceIndex = frameStart + i;
            const float source = sourceIndex < 0
                                     ? 0.0f
                                     : inputRing[size_t(channel)][size_t(sourceIndex % fftSize)];
            spectrum[size_t(i)] = Complex(source * window[size_t(i)], 0.0f);
        }
        transform(spectrum, false);
    }

    for (int channel = activeChannels; channel < maxChannels; ++channel)
        spectra[size_t(channel)].fill(Complex{});

    for (int k = 0; k < binCount; ++k)
    {
        float power = 0.0f;
        for (int channel = 0; channel < activeChannels; ++channel)
            power += std::norm(spectra[size_t(channel)][size_t(k)]);
        linkedPower[size_t(k)] = std::max(power / float(activeChannels), powerFloor);
    }

    double logarithmicPower = 0.0;
    double arithmeticPower = 0.0;
    double positiveFlux = 0.0;
    double previousSum = 0.0;
    float peakPower = 0.0f;
    int analysedBins = 0;
    for (int k = 1; k < binCount - 1; ++k)
    {
        const float power = linkedPower[size_t(k)];
        logarithmicPower += std::log(double(power));
        arithmeticPower += power;
        peakPower = std::max(peakPower, power);
        positiveFlux += std::max(0.0, double(power - previousPower[size_t(k)]));
        previousSum += previousPower[size_t(k)];
        previousPower[size_t(k)] = power;
        ++analysedBins;
    }

    const double meanPower = arithmeticPower / std::max(analysedBins, 1);
    const double geometricPower = std::exp(logarithmicPower / std::max(analysedBins, 1));
    const float spectralFlatness = float(geometricPower / std::max(meanPower, double(powerFloor)));
    const float spectralFlux = float(positiveFlux / std::max(previousSum, double(powerFloor)));
    const float peakToMean = float(peakPower / std::max(meanPower, double(powerFloor)));

    // Stationary broadband noise has high flatness and low flux. A stable narrow
    // hum has a high peak/mean ratio. Harmonic, changing dialogue is conservatively
    // treated as speech and freezes upward movement of the noise estimate.
    const bool speechCandidate = (peakToMean > 16.0f && spectralFlatness < .65f &&
                                  spectralFlux > .12f) || spectralFlux > 2.0f;
    speechPresence = speechCandidate ? std::min(1.0f, speechPresence + .62f)
                                     : speechPresence * .90f;
    const bool speechActive = speechPresence > .24f;

    if (!noiseEstimateReady && !speechActive)
    {
        for (int k = 0; k < binCount; ++k)
            noisePower[size_t(k)] = std::max(linkedPower[size_t(k)], powerFloor);
        noiseEstimateReady = true;
    }
    else if (noiseEstimateReady)
    {
        for (int k = 0; k < binCount; ++k)
        {
            const float power = std::max(linkedPower[size_t(k)], powerFloor);
            float alpha = 0.0f;
            if (power < noisePower[size_t(k)])
                alpha = speechActive ? .035f : .09f;
            else if (!speechActive)
                alpha = .04f;
            noisePower[size_t(k)] += alpha * (power - noisePower[size_t(k)]);
        }
    }

    const float strength = std::pow(std::clamp(reductionStrength, 0.0f, 1.0f), 1.25f);
    for (int k = 0; k < binCount; ++k)
    {
        const float power = std::max(linkedPower[size_t(k)], powerFloor);
        const float ratio = noiseEstimateReady ? noisePower[size_t(k)] / power : 0.0f;
        const float floorGain = 1.0f - .88f * strength;
        rawGain[size_t(k)] = strength <= 1.0e-6f
                                 ? 1.0f
                                 : std::max(floorGain, 1.0f / (1.0f + 1.8f * strength * ratio));
    }

    for (int k = 0; k < binCount; ++k)
    {
        const float left = rawGain[size_t(std::max(k - 1, 0))];
        const float right = rawGain[size_t(std::min(k + 1, binCount - 1))];
        const float frequencySmoothed = .64f * rawGain[size_t(k)] + .18f * (left + right);
        const float smoothing = frequencySmoothed > smoothedGain[size_t(k)] ? .52f : .15f;
        smoothedGain[size_t(k)] += smoothing * (frequencySmoothed - smoothedGain[size_t(k)]);
    }

    for (int channel = 0; channel < activeChannels; ++channel)
    {
        auto &spectrum = spectra[size_t(channel)];
        for (int k = 0; k < binCount; ++k)
            spectrum[size_t(k)] *= smoothedGain[size_t(k)];
        for (int k = 1; k < fftSize / 2; ++k)
            spectrum[size_t(fftSize - k)] = std::conj(spectrum[size_t(k)]);
        transform(spectrum, true);

        for (int i = 0; i < fftSize; ++i)
        {
            const auto outputIndex = frameStart + fftSize + i;
            if (outputIndex < 0)
                continue;
            const float value = spectrum[size_t(i)].real() * window[size_t(i)] /
                                overlapNormalisation[size_t(i % hopSize)];
            overlapRing[size_t(channel)][size_t(outputIndex % outputRingSize)] += value;
        }
    }
}

void AdaptiveSuppressor::process(float *const *audio, int channelCount, int sampleCount,
                                float reductionPercent, bool bypass, Levels &levels) noexcept
{
    levels = {};
    const int activeChannels = std::clamp(channelCount, 1, preparedChannels);
    const float targetStrength = std::clamp(reductionPercent * .01f, 0.0f, 1.0f);
    const float targetBypass = bypass ? 1.0f : 0.0f;
    const float parameterSmoothing = float(1.0 - std::exp(-1.0 / (0.020 * sampleRate)));
    const float bypassSmoothing = float(1.0 - std::exp(-1.0 / (0.012 * sampleRate)));
    std::array<double, maxChannels> inputEnergy{}, outputEnergy{}, dryEnergy{};
    double measuredOutputEnergy = 0.0;
    std::array<float, maxChannels> dryPeak{}, outputPeak{};
    std::uint64_t measuredSamples = 0;

    if (audio == nullptr || sampleCount <= 0)
        return;

    for (int sample = 0; sample < sampleCount; ++sample, ++sampleCounter)
    {
        strengthSmoothed += parameterSmoothing * (targetStrength - strengthSmoothed);
        bypassSmoothed += bypassSmoothing * (targetBypass - bypassSmoothed);
        const auto inputIndex = size_t(sampleCounter % fftSize);
        const auto dryWriteIndex = size_t(sampleCounter % (fftSize + 1));
        for (int channel = 0; channel < maxChannels; ++channel)
        {
            float value = 0.0f;
            if (channel < activeChannels && audio[channel] != nullptr)
                value = finiteSample(audio[channel][sample]);
            inputRing[size_t(channel)][inputIndex] = value;
            dryDelay[size_t(channel)][dryWriteIndex] = value;
            inputEnergy[size_t(channel)] += double(value) * value;
            levels.inputPeak[size_t(channel)] = std::max(levels.inputPeak[size_t(channel)],
                                                         std::abs(value));
        }

        const auto currentIndex = static_cast<std::int64_t>(sampleCounter);
        if ((sampleCounter + 1) % hopSize == 0)
            processFrame(currentIndex, activeChannels, strengthSmoothed);

        const auto outputIndex = size_t(sampleCounter % outputRingSize);
        for (int channel = 0; channel < activeChannels; ++channel)
        {
            const float wet = overlapRing[size_t(channel)][outputIndex];
            overlapRing[size_t(channel)][outputIndex] = 0.0f;
            const float dry = sampleCounter >= fftSize
                                  ? dryDelay[size_t(channel)][size_t((sampleCounter - fftSize) %
                                                                      (fftSize + 1))]
                                  : 0.0f;
            const float output = dry * bypassSmoothed + wet * (1.0f - bypassSmoothed);
            audio[channel][sample] = output;
            outputEnergy[size_t(channel)] += double(output) * output;
            outputPeak[size_t(channel)] = std::max(outputPeak[size_t(channel)], std::abs(output));
            if (sampleCounter >= fftSize)
            {
                dryEnergy[size_t(channel)] += double(dry) * dry;
                measuredOutputEnergy += double(output) * output;
                ++measuredSamples;
            }
        }
        for (int channel = activeChannels; channel < maxChannels; ++channel)
            overlapRing[size_t(channel)][outputIndex] = 0.0f;
    }

    const float divisor = float(std::max(sampleCount, 1));
    double summedDry = 0.0;
    for (int channel = 0; channel < activeChannels; ++channel)
    {
        levels.inputRms[size_t(channel)] = float(std::sqrt(inputEnergy[size_t(channel)] / divisor));
        levels.outputPeak[size_t(channel)] = outputPeak[size_t(channel)];
        levels.outputRms[size_t(channel)] = float(std::sqrt(outputEnergy[size_t(channel)] / divisor));
        summedDry += dryEnergy[size_t(channel)];
    }

    float measuredReduction = 0.0f;
    if (measuredSamples > 0 && summedDry > 1.0e-16 && strengthSmoothed > 1.0e-4f &&
        bypassSmoothed < .99f && measuredOutputEnergy > 1.0e-16)
    {
        const float ratioDb = float(10.0 * std::log10(measuredOutputEnergy / summedDry));
        measuredReduction = std::clamp(ratioDb, -48.0f, 0.0f);
    }
    meterReduction += .2f * (measuredReduction - meterReduction);
    levels.gainReductionDb = meterReduction;
}
} // namespace clean::dsp
