// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>

namespace vocalis::hum
{
struct Parameters
{
    float frequency = 50.0f;
    float amount = 72.0f;
    float q = 24.0f;
    std::array<float, 8> attenuation{18, 15, 12, 10, 8, 7, 6, 5};
    int linkMode = 0;
    bool highPassEnabled = false;
    float highPassCutoff = 20.0f;
    int highPassSlope = 0;
    float outputGainDb = 0.0f;
    int monitorMode = 0;
    bool bypass = false;
};

struct MeterValues
{
    std::array<std::atomic<float>, 2> inputPeak{};
    std::array<std::atomic<float>, 2> outputPeak{};
};

class HumEngine
{
  public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void process(float *left, float *right, int samples, int channels,
                 const Parameters &parameters, MeterValues *meters = nullptr) noexcept;

    static std::array<float, 8> effectiveAttenuation(const Parameters &) noexcept;
    static double responseDb(double frequencyHz, double sampleRate,
                             const Parameters &) noexcept;

  private:
    struct PeakCoefficients { double g = 0, damping = 1, bandMix = 0; };
    struct FilterState
    {
        double integrator1[2]{}, integrator2[2]{};
    };
    struct PeakFilter
    {
        PeakCoefficients current{}, target{};
        FilterState state{};
    };
    struct FilterResponse { double band, low; };
    static PeakCoefficients peaking(double sr, double hz, double q, double gainDb) noexcept;
    static double highPassG(double sr, double hz) noexcept;
    static FilterResponse runFilter(FilterState&, int channel, double input, double g, double a1) noexcept;
    static double runPeak(PeakFilter&, int channel, double input) noexcept;
    void update(const Parameters &) noexcept;

    double sampleRate = 48000.0;
    std::array<PeakFilter, 8> cuts{};
    std::array<FilterState, 2> hp{};
    double hpG = 0.0, hpTargetG = 0.0;
    double highPassSlopeMix = 0.0, highPassSlopeTarget = 0.0;
    float outputGain = 1.0f;
    float outputGainTarget = 1.0f;
    float bypassMix = 0.0f;
    float bypassTarget = 0.0f;
    float removedMix = 0.0f;
    float removedTarget = 0.0f;
    double highPassMix = 0.0;
    double highPassTarget = 0.0;
};
} // namespace vocalis::hum
