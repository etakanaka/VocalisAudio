// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "DSP/AdaptiveSuppressor.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
std::atomic<bool> monitorAllocations{false};
std::atomic<std::uint64_t> audioAllocations{0};
}

void *operator new(std::size_t size)
{
    if (monitorAllocations.load(std::memory_order_relaxed))
        audioAllocations.fetch_add(1, std::memory_order_relaxed);
    if (void *memory = std::malloc(size == 0 ? 1 : size))
        return memory;
    throw std::bad_alloc();
}
void *operator new[](std::size_t size) { return ::operator new(size); }
void operator delete(void *memory) noexcept { std::free(memory); }
void operator delete[](void *memory) noexcept { std::free(memory); }
void operator delete(void *memory, std::size_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::size_t) noexcept { std::free(memory); }

namespace
{
void require(bool pass, const std::string &message)
{
    std::cout << (pass ? "PASS " : "FAIL ") << message << '\n';
    if (!pass)
        throw std::runtime_error(message);
}

struct Rendered
{
    std::vector<float> left, right;
    clean::dsp::AdaptiveSuppressor::Levels levels;
};

Rendered render(double sampleRate, float reduction, bool bypass, int totalSamples,
                int blockSize, const std::function<float(int)> &source,
                bool stereo = false)
{
    clean::dsp::AdaptiveSuppressor processor;
    processor.prepare(sampleRate, blockSize, stereo ? 2 : 1);
    Rendered result;
    result.left.resize(size_t(totalSamples));
    if (stereo)
        result.right.resize(size_t(totalSamples));
    std::vector<float> left(static_cast<size_t>(blockSize), 0.0f);
    std::vector<float> right(static_cast<size_t>(blockSize), 0.0f);
    size_t offset = 0;
    while (offset < size_t(totalSamples))
    {
        const int count = int(std::min(size_t(blockSize), size_t(totalSamples) - offset));
        for (int i = 0; i < count; ++i)
        {
            left[size_t(i)] = source(int(offset) + i);
            if (stereo)
                right[size_t(i)] = source(int(offset) + i);
        }
        float *channels[]{left.data(), right.data()};
        processor.process(channels, stereo ? 2 : 1, count, reduction, bypass, result.levels);
        std::copy_n(left.data(), count, result.left.data() + offset);
        if (stereo)
            std::copy_n(right.data(), count, result.right.data() + offset);
        offset += size_t(count);
    }
    return result;
}

double rms(const std::vector<float> &audio, size_t start, size_t end)
{
    double energy = 0.0;
    end = std::min(end, audio.size());
    for (size_t i = start; i < end; ++i)
        energy += double(audio[i]) * audio[i];
    return std::sqrt(energy / double(std::max<size_t>(end - start, 1)));
}

float noise(int sample)
{
    std::uint32_t state = std::uint32_t(sample) + 0x1975cafeu;
    state ^= state >> 16;
    state *= 0x7feb352du;
    state ^= state >> 15;
    state *= 0x846ca68bu;
    state ^= state >> 16;
    return (float(state) / float(UINT32_MAX) * 2.0f - 1.0f) * 0.12f;
}

float voicedSignal(int sample, double sr)
{
    const double t = double(sample) / sr;
    const double phase = 2.0 * 3.141592653589793 * (112.0 * t + 3.0 * t * t);
    const double envelope = 0.52 + 0.15 * std::sin(2.0 * 3.141592653589793 * 3.7 * t);
    return float(envelope * (0.14 * std::sin(phase) + 0.085 * std::sin(2.0 * phase) +
                             0.055 * std::sin(3.0 * phase) + 0.035 * std::sin(4.0 * phase)));
}
}

int main()
{
    using clean::dsp::AdaptiveSuppressor;
    try
    {
        constexpr int sr = 48000;
        constexpr int latency = AdaptiveSuppressor::latencySamples;
        require(AdaptiveSuppressor::fftSize == 1024 && AdaptiveSuppressor::hopSize == 256,
                "fixed STFT geometry is 1024/256");

        auto impulse = render(sr, 0.0f, false, 8192, 127,
                              [](int n) { return n == 0 ? 0.5f : 0.0f; });
        double impulseError = 0.0;
        for (int i = 0; i < int(impulse.left.size()); ++i)
        {
            const float expected = i == latency ? 0.5f : 0.0f;
            impulseError = std::max(impulseError, std::abs(double(impulse.left[size_t(i)] - expected)));
        }
        std::cout << "Impulse reconstruction max error: " << impulseError << "\n";
        require(impulseError < 2.0e-4, "unity mode reconstructs impulse at reported 1024-sample latency");

        auto unity = render(sr, 0.0f, false, sr * 2, 137, [](int n) {
            return 0.17f * std::sin(2.0f * 3.14159265f * 431.0f * float(n) / float(sr));
        });
        double unityError = 0.0;
        for (int i = latency + 100; i < sr * 2; ++i)
        {
            const float expected = 0.17f * std::sin(2.0f * 3.14159265f * 431.0f *
                                                      float(i - latency) / float(sr));
            unityError = std::max(unityError, std::abs(double(unity.left[size_t(i)] - expected)));
        }
        require(unityError < 2.0e-4, "0% mode is unity gain with fixed latency and arbitrary blocks");

        auto cleanNoise = render(sr, 0.0f, false, sr * 3, 193, noise);
        auto suppressedNoise = render(sr, 100.0f, false, sr * 3, 193, noise);
        const auto measureStart = size_t(sr * 1.2);
        const double noiseBefore = rms(cleanNoise.left, measureStart, size_t(sr * 3));
        const double noiseAfter = rms(suppressedNoise.left, measureStart, size_t(sr * 3));
        const double noiseReduction = 20.0 * std::log10(noiseAfter / noiseBefore);
        std::cout << "Stationary broadband noise change: " << noiseReduction << " dB; GR "
                  << suppressedNoise.levels.gainReductionDb << " dB\n";
        require(std::isfinite(noiseReduction) && noiseReduction < -2.0,
                "automatic estimator suppresses stationary broadband noise at high strength");
        require(suppressedNoise.levels.gainReductionDb < -1.0f,
                "gain reduction meter reports attenuation measured from audio");

        auto cleanHum = render(sr, 0.0f, false, sr * 2, 193, [](int n) {
            return .12f * std::sin(2.0f * 3.14159265f * 120.0f * float(n) / float(sr));
        });
        auto suppressedHum = render(sr, 100.0f, false, sr * 2, 193, [](int n) {
            return .12f * std::sin(2.0f * 3.14159265f * 120.0f * float(n) / float(sr));
        });
        const double humChange = 20.0 * std::log10(
            rms(suppressedHum.left, size_t(sr / 2), size_t(sr * 2)) /
            rms(cleanHum.left, size_t(sr / 2), size_t(sr * 2)));
        std::cout << "Steady low-frequency tone change: " << humChange << " dB\n";
        require(humChange < -2.0, "automatic estimator attenuates stable tonal hum");

        auto preRoll = render(sr, 85.0f, false, sr * 3, 251, [&](int n) {
            const float ambience = n < sr / 2 ? noise(n) : noise(n) * 0.32f;
            return n < sr / 2 ? ambience : voicedSignal(n - sr / 2, sr) + ambience;
        });
        const bool speechFinite = std::all_of(preRoll.left.begin(), preRoll.left.end(), [](float x) {
            return std::isfinite(x);
        });
        require(speechFinite, "speech and noise render remains finite");
        const double speechRegionRms = rms(preRoll.left, size_t(sr), size_t(sr * 2));
        require(speechRegionRms > 0.025 && speechRegionRms < 0.25,
                "speech-present processing retains programme energy without gain inflation");
        double cleanEnergy = 0.0, inputNoiseEnergy = 0.0, residualEnergy = 0.0;
        for (int n = sr + latency; n < sr * 2; ++n)
        {
            const int sourceIndex = n - latency;
            const double cleanSpeech = voicedSignal(sourceIndex - sr / 2, sr);
            const double background = double(noise(sourceIndex)) * .32;
            const double error = double(preRoll.left[size_t(n)]) - cleanSpeech;
            cleanEnergy += cleanSpeech * cleanSpeech;
            inputNoiseEnergy += background * background;
            residualEnergy += error * error;
        }
        const double inputSnr = 10.0 * std::log10(cleanEnergy / inputNoiseEnergy);
        const double outputSnr = 10.0 * std::log10(cleanEnergy / residualEnergy);
        std::cout << "Speech-plus-noise SNR: input " << inputSnr << " dB, output " << outputSnr
                  << " dB\n";
        require(outputSnr > inputSnr,
                "speech-present processing improves deterministic speech-to-noise ratio");

        auto zero = render(sr, 100.0f, false, sr, 113, [](int) { return 0.0f; });
        require(std::all_of(zero.left.begin(), zero.left.end(), [](float x) {
                    return std::isfinite(x) && x == 0.0f;
                }), "silence remains silent");

        auto bypassed = render(sr, 100.0f, true, sr, 191, [](int n) {
            return 0.18f * std::sin(2.0f * 3.14159265f * 773.0f * float(n) / float(sr));
        });
        double bypassError = 0.0;
        for (int i = latency + 2000; i < sr; ++i)
        {
            const float expected = 0.18f * std::sin(2.0f * 3.14159265f * 773.0f *
                                                      float(i - latency) / float(sr));
            bypassError = std::max(bypassError, std::abs(double(bypassed.left[size_t(i)] - expected)));
        }
        require(bypassError < 3.0e-4, "bypass restores latency-aligned input without clicks");

        auto stereo = render(sr, 64.0f, false, sr, 127, [](int n) {
            return 0.1f * std::sin(2.0f * 3.14159265f * 317.0f * float(n) / float(sr));
        }, true);
        double channelError = 0.0;
        for (size_t i = 0; i < stereo.left.size(); ++i)
            channelError = std::max(channelError,
                                    std::abs(double(stereo.left[i] - stereo.right[i])));
        require(channelError < 1.0e-6, "linked stereo channels preserve matching channel relationships");

        for (const auto sampleRate : {44100.0, 48000.0, 96000.0})
        {
            for (const auto block : {1, 17, 64, 127, 511})
            {
                auto varied = render(sampleRate, 53.0f, false, 4097, block,
                                     [&](int n) { return noise(n) * 0.3f; });
                const bool finite = std::all_of(varied.left.begin(), varied.left.end(), [](float x) {
                    return std::isfinite(x);
                });
                require(finite, "sample-rate/block-size variant remains finite");
            }
        }

        auto invalid = render(sr, 100.0f, false, 4096, 128, [](int n) {
            if (n == 20) return std::numeric_limits<float>::quiet_NaN();
            if (n == 21) return std::numeric_limits<float>::infinity();
            return n % 128 == 0 ? 20.0f : 0.0f;
        });
        require(std::all_of(invalid.left.begin(), invalid.left.end(), [](float x) {
                    return std::isfinite(x) && std::abs(x) <= 16.0f;
                }), "non-finite and extreme input samples are bounded safely");

        AdaptiveSuppressor realTime;
        constexpr int block = 128;
        realTime.prepare(sr, block, 2);
        std::array<float, block> left{}, right{};
        float *stereoChannels[]{left.data(), right.data()};
        AdaptiveSuppressor::Levels realTimeLevels;
        double processingSeconds = 0.0;
        const auto allocationsBefore = audioAllocations.load(std::memory_order_relaxed);
        monitorAllocations.store(true, std::memory_order_relaxed);
        for (int b = 0; b < 750; ++b)
        {
            for (int i = 0; i < block; ++i)
            {
                const float value = .08f * std::sin(float((b * block) + i) * .037f);
                left[size_t(i)] = value;
                right[size_t(i)] = value * .91f;
            }
            const auto begin = std::chrono::steady_clock::now();
            realTime.process(stereoChannels, 2, block, 64.0f, false, realTimeLevels);
            processingSeconds += std::chrono::duration<double>(
                std::chrono::steady_clock::now() - begin).count();
        }
        monitorAllocations.store(false, std::memory_order_relaxed);
        const auto allocations = audioAllocations.load(std::memory_order_relaxed) - allocationsBefore;
        const double processedSeconds = double(750 * block) / double(sr);
        std::cout << "Stereo DSP benchmark: " << processedSeconds << " s audio in "
                  << processingSeconds << " s compute ("
                  << 100.0 * processingSeconds / processedSeconds
                  << "% of one real-time core); audio allocations=" << allocations << '\n';
        require(allocations == 0, "steady-state DSP callback path performs no heap allocations");

        std::cout << "All deterministic DSP checks passed. Latency=" << latency
                  << " samples (" << (1000.0 * latency / sr) << " ms at 48 kHz)\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "DSP test failure: " << e.what() << '\n';
        return 1;
    }
}
