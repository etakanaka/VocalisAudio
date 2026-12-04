// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <complex>
#include <cstdint>

namespace clean::dsp
{
class AdaptiveSuppressor final
{
  public:
    static constexpr int fftSize = 1024;
    static constexpr int hopSize = 256;
    static constexpr int latencySamples = fftSize;
    static constexpr int maxChannels = 2;

    struct Levels
    {
        std::array<float, maxChannels> inputPeak{};
        std::array<float, maxChannels> inputRms{};
        std::array<float, maxChannels> outputPeak{};
        std::array<float, maxChannels> outputRms{};
        float gainReductionDb = 0.0f; // Signed attenuation, bounded to [-48, 0] dB.
    };

    AdaptiveSuppressor();
    void prepare(double sampleRate, int maximumBlockSize, int channels) noexcept;
    void reset() noexcept;
    void process(float *const *channels, int channelCount, int sampleCount,
                 float reductionPercent, bool bypass, Levels &levels) noexcept;

    double getSampleRate() const noexcept { return sampleRate; }
    int getLatencySamples() const noexcept { return latencySamples; }

  private:
    static constexpr int binCount = fftSize / 2 + 1;
    static constexpr int outputRingSize = 4096;
    using Complex = std::complex<float>;
    using Spectrum = std::array<Complex, fftSize>;

    void transform(Spectrum &data, bool inverse) noexcept;
    void processFrame(std::int64_t currentSample, int activeChannels,
                      float reductionStrength) noexcept;
    static float finiteSample(float value) noexcept;

    double sampleRate = 48000.0;
    int preparedChannels = 2;
    std::uint64_t sampleCounter = 0;
    std::array<float, fftSize> window{};
    std::array<float, hopSize> overlapNormalisation{};
    std::array<Complex, fftSize / 2> twiddles{};
    std::array<std::uint16_t, fftSize> bitReverse{};
    std::array<std::array<float, fftSize>, maxChannels> inputRing{};
    std::array<std::array<float, fftSize + 1>, maxChannels> dryDelay{};
    std::array<std::array<float, outputRingSize>, maxChannels> overlapRing{};
    std::array<Spectrum, maxChannels> spectra{};
    std::array<float, binCount> linkedPower{};
    std::array<float, binCount> previousPower{};
    std::array<float, binCount> noisePower{};
    std::array<float, binCount> rawGain{};
    std::array<float, binCount> smoothedGain{};
    bool noiseEstimateReady = false;
    float speechPresence = 0.0f;
    float strengthSmoothed = 0.0f;
    float bypassSmoothed = 0.0f;
    float meterReduction = 0.0f;
};
} // namespace clean::dsp
