/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio.
   AI-assisted using OpenAI Codex. SPDX-License-Identifier: AGPL-3.0-or-later */
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace playlist
{
class PeakProtection
{
  public:
    using Stereo = std::array<double, 2>;

    void prepare(double rate)
    {
        attack = std::max(192, int(std::ceil(rate * .008)));
        delay.resize(latency());
        window.resize(attack);
        minimum.resize(attack + 1);
        release = std::exp(-1 / (.065 * rate));

        double maxNorm = 1;
        for (int phase = 0; phase < 3; ++phase)
        {
            const double fraction = (phase + 1) * .25;
            double sum = 0;
            for (int tap = 0; tap < taps; ++tap)
            {
                const double offset = tap - left - fraction;
                const double a = std::numbers::pi * offset;
                const double position = offset / right;
                const double w = std::cyl_bessel_i(0., 8.6 * std::sqrt(1 - position * position))
                                 / std::cyl_bessel_i(0., 8.6);
                kernel[phase][tap] = std::sin(a) / a * w;
                sum += kernel[phase][tap];
            }
            double norm = 0;
            for (int tap = 0; tap < taps; ++tap)
            {
                auto& coefficient = kernel[phase][tap];
                coefficient /= sum;
                // A box of 'attack' values in [-maxReduction, 0] can change
                // by at most maxReduction / attack dB per output frame.
                const double exponent = std::abs(tap - left) * maxReduction / (20 * attack);
                variation[phase][tap] = std::abs(coefficient) * (std::pow(10., exponent) - 1);
                norm += std::abs(coefficient) + variation[phase][tap];
            }
            maxNorm = std::max(maxNorm, norm);
        }
        safeFrame = ceiling / maxNorm;
        reset();
    }

    void reset()
    {
        history = {};
        hot = {};
        std::fill(delay.begin(), delay.end(), Frame{});
        std::fill(window.begin(), window.end(), 0.);
        historyIndex = delayIndex = windowIndex = first = last = hotCount = reductionCount = 0;
        absoluteFrame = 0;
        releaseDb = sumDb = 0;
        applied = 1;
    }

    int latency() const { return attack + right - 1; }
    double gain() const { return applied; }

    Stereo tick(Stereo signal, double dryMix, int channels)
    {
        hotCount -= hot[historyIndex];
        hot[historyIndex] = std::max(std::abs(signal[0]), std::abs(signal[1])) > safeFrame;
        hotCount += hot[historyIndex];
        for (int channel = 0; channel < channels; ++channel)
        {
            auto& ring = history[channel];
            ring[historyIndex] = ring[historyIndex + taps] = signal[channel];
        }
        if (++historyIndex == taps)
            historyIndex = 0;

        double cap = 0;
        if (hotCount != 0)
        {
            double peak = 0;
            for (int channel = 0; channel < channels; ++channel)
            {
                const auto* samples = history[channel].data() + historyIndex;
                peak = std::max(peak, std::abs(samples[left]));
                for (int phase = 0; phase < 3; ++phase)
                {
                    double interpolated = 0, perturbation = 0;
                    for (int tap = 0; tap < taps; ++tap)
                    {
                        interpolated += samples[tap] * kernel[phase][tap];
                        perturbation += std::abs(samples[tap]) * variation[phase][tap];
                    }
                    peak = std::max(peak, std::abs(interpolated) + perturbation);
                }
            }
            if (peak > ceiling)
                cap = std::max(-maxReduction, 20 * std::log10(ceiling / peak));
        }

        // The box average and the rolling minimum cover the same number of
        // frames. Every minimum contributing to the emitted gain includes
        // that frame's cap. Smooth release can only make the gain smaller.
        if (first != last && minimum[first].frame + attack <= absoluteFrame)
            first = next(first);
        while (first != last && minimum[previous(last)].db >= cap)
            last = previous(last);
        minimum[last] = {absoluteFrame++, cap};
        last = next(last);

        releaseDb = std::min(releaseDb * release, minimum[first].db);
        if (releaseDb > -.00001 && minimum[first].db == 0)
            releaseDb = 0;
        const double outgoing = window[windowIndex];
        reductionCount += int(releaseDb != 0) - int(outgoing != 0);
        sumDb += releaseDb - outgoing;
        if (reductionCount == 0)
            sumDb = 0;
        window[windowIndex] = releaseDb;
        if (++windowIndex == attack)
            windowIndex = 0;
        applied = sumDb < 0 ? std::pow(10., sumDb / (20 * attack)) : 1;

        const auto frame = delay[delayIndex];
        delay[delayIndex] = {signal, dryMix};
        if (++delayIndex == latency())
            delayIndex = 0;
        Stereo result{};
        const double linked = applied + frame.dryMix * (1 - applied);
        for (int channel = 0; channel < channels; ++channel)
            result[channel] = frame.signal[channel] * linked;
        return result;
    }

  private:
    static constexpr int left = 63, right = 64, taps = left + right + 1;
    static constexpr double ceiling = .8413951416451951; // -1.5 dBFS
    static constexpr double maxReduction = 72;
    struct Frame { Stereo signal{}; double dryMix = 0; };
    struct Limit { uint64_t frame; double db; };

    int next(int index) const { return index == attack ? 0 : index + 1; }
    int previous(int index) const { return index == 0 ? attack : index - 1; }

    std::array<std::array<double, taps * 2>, 2> history{};
    std::array<std::array<double, taps>, 3> kernel{}, variation{};
    std::array<bool, taps> hot{};
    std::vector<Frame> delay;
    std::vector<double> window;
    std::vector<Limit> minimum;
    int attack = 0, historyIndex = 0, delayIndex = 0, windowIndex = 0, first = 0, last = 0,
        hotCount = 0, reductionCount = 0;
    uint64_t absoluteFrame = 0;
    double release = 0, releaseDb = 0, sumDb = 0, applied = 1, safeFrame = 0;
};
} // namespace playlist
