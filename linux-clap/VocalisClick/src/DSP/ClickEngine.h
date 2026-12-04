// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace vocalis::click
{
struct Parameters
{
    float threshold = 0.0f, shape = 50.0f;
    bool clickEnabled = true, plosiveEnabled = false, bypass = false, difference = false;
    float sensitivity = 38.0f, strength = 30.0f, frequencyLimit = 150.0f;
};

struct Telemetry
{
    std::atomic<float> inputPeak[2]{{0.0f}, {0.0f}};
    std::atomic<float> outputPeak[2]{{0.0f}, {0.0f}};
    std::atomic<float> clickActivity{0.0f}, plosiveReductionDb{0.0f};
    std::atomic<uint64_t> eventCounter{0};
    std::atomic<uint64_t> samplePosition{0};
    static constexpr uint32_t capacity = 256;
    std::array<std::atomic<uint64_t>, capacity> eventSamples{};
    std::array<std::atomic<float>, capacity> eventConfidence{};
    std::array<std::atomic<uint8_t>, capacity> eventTypes{};
    std::atomic<uint32_t> writeIndex{0};
};

class ClickEngine
{
public:
    void prepare(double sampleRate) noexcept
    {
        sr = std::clamp(sampleRate, 8000.0, 192000.0);
        reset();
    }
    void reset() noexcept
    {
        for (auto &c : channels) c = Channel{};
        samplePosition = 0; clickEnv = plosiveEnv = plosiveActivity = 0.0f; baseline = 1.0e-5f;
        lastClickSample = lastPlosiveSample = 0; plosiveLatched = false; plosiveHoldSamples = 0;
    }

    void process(float *left, float *right, int samples, int channelCount,
                 const Parameters &p, Telemetry *telemetry) noexcept
    {
        if (!left || samples <= 0) return;
        const bool stereo = channelCount > 1 && right;
        float inPeak[2]{}, outPeak[2]{};
        double removedClick2 = 0.0, removedPlosive2 = 0.0;
        for (int i = 0; i < samples; ++i, ++samplePosition)
        {
            float input[2]{clean(left[i]), stereo ? clean(right[i]) : 0.0f};
            float alignedDry[2]{};
            float clickOut[2]{};
            float plosiveOut[2]{};
            const float threshold = std::clamp(p.threshold, 0.0f, 100.0f);
            const float shape = std::clamp(p.shape, 0.0f, 100.0f);
            float confidence = 0.0f;
            // A one-sample delayed linear prediction is tested against robust neighbour scale.
            // The delay makes both uncontaminated neighbours available for reconstruction.
            for (int c = 0; c < (stereo ? 2 : 1); ++c)
            {
                auto &s = channels[size_t(c)];
                s.history[s.cursor] = input[c];
                const int target = (s.cursor + 4) % 5; // sample n-1
                const int before = (target + 4) % 5, after = (target + 1) % 5;
                const float x = s.history[target], a = s.history[before], b = s.history[after];
                alignedDry[c] = x;
                const float predicted = 0.5f * (a + b);
                const float err = std::abs(x - predicted);
                const float context = 0.5f * (std::abs(a) + std::abs(b)) + 0.012f;
                const float ratio = err / context;
                const float required = threshold <= 0.0f ? 1.0e9f : 3.2f - 2.65f * (threshold / 100.0f);
                const float widthGuard = 0.62f + 0.0036f * shape;
                const bool edge = std::abs(x - a) > 0.0004f && std::abs(b - x) > 0.0004f;
                const bool detected = !p.bypass && p.clickEnabled && threshold > 0.0f && edge && ratio > required &&
                    std::abs(x - predicted) > 0.002f + (1.0f - threshold / 100.0f) * 0.018f &&
                    std::abs(x) > widthGuard * std::max(std::abs(a), std::abs(b));
                if (detected)
                {
                    confidence = std::max(confidence, std::clamp((ratio - required) / 5.0f, 0.1f, 1.0f));
                    // Shape is a temporal eligibility control (approximately 0.02–0.18 ms).
                    // The first implementation reconstructs the accepted one-sample core only.
                    clickOut[c] = predicted;
                }
                else clickOut[c] = x;
                s.cursor = (s.cursor + 1) % 5;
            }
            if (confidence > 0.0f && samplePosition - lastClickSample > uint64_t(sr * 0.0005))
            {
                lastClickSample = samplePosition;
                report(telemetry, samplePosition ? samplePosition - 1 : 0, confidence, 0);
            }

            float lowMono = 0.0f, midMono = 0.0f, lowAttack = 0.0f;
            const float f = std::clamp(p.frequencyLimit, 20.0f, 350.0f);
            const float lowA = 1.0f - std::exp(float(-2.0 * 3.141592653589793 * f / sr));
            const float midA = 1.0f - std::exp(float(-2.0 * 3.141592653589793 * 420.0 / sr));
            const int activeChannels = stereo ? 2 : 1;
            for (int c = 0; c < activeChannels; ++c)
            {
                auto &s = channels[size_t(c)];
                const float x = clickOut[c];
                s.low += lowA * (x - s.low);
                s.mid += midA * (x - s.mid);
                lowMono += s.low / float(activeChannels);
                midMono += (s.mid - s.low) / float(activeChannels);
                lowAttack = std::max(lowAttack, std::abs(s.low) - s.previousLowAbs);
                s.previousLowAbs = std::abs(s.low);
            }
            const float lowAbs = std::abs(lowMono), midAbs = std::abs(midMono);
            const float ratio = lowAbs / (midAbs + 0.003f);
            const float sens = std::clamp(p.sensitivity, 0.0f, 100.0f);
            const float ratioGate = 1.65f - 0.009f * sens;
            const float attackGate = 0.0004f + (100.0f - sens) * 0.000035f;
            const float baselineGate = 2.2f - 0.006f * sens;
            const bool plosiveCandidate = !p.bypass && p.plosiveEnabled && sens > 0.0f && lowAbs > 0.012f &&
                lowAbs > baseline * baselineGate && ratio > ratioGate &&
                lowAttack > std::max(attackGate, baseline * 0.02f) &&
                samplePosition > uint64_t(sr * 0.12);
            if (plosiveCandidate) plosiveHoldSamples = uint32_t(sr * 0.10);
            else if (plosiveHoldSamples > 0) --plosiveHoldSamples;
            const bool plosive = plosiveCandidate || plosiveHoldSamples > 0;
            baseline += (lowAbs - baseline) * (lowAbs > baseline ? 0.0005f : 0.00012f);
            const float targetEnv = plosive ? 1.0f : 0.0f;
            const float attack = 1.0f - std::exp(float(-1.0 / (0.004 * sr)));
            const float release = 1.0f - std::exp(float(-1.0 / (0.075 * sr)));
            plosiveEnv += (targetEnv - plosiveEnv) * (targetEnv > plosiveEnv ? attack : release);
            if (plosiveCandidate && plosiveEnv > 0.08f && !plosiveLatched)
            {
                lastPlosiveSample = samplePosition;
                report(telemetry, samplePosition, std::clamp((ratio - ratioGate) / 3.0f, 0.1f, 1.0f), 1);
                plosiveLatched = true;
            }
            if (plosiveEnv < 0.05f) plosiveLatched = false;
            const float strength = std::clamp(p.strength, 0.0f, 100.0f) / 100.0f;
            const float lowGain = 1.0f - plosiveEnv * strength * 0.88f;
            for (int c = 0; c < activeChannels; ++c)
            {
                auto &s = channels[size_t(c)];
                plosiveOut[c] = clickOut[c] - s.low * (1.0f - lowGain);
            }
            // Two-fader UI has no click output mix: the detector event is repaired by interpolation.
            // Maintain dry and processed branches for true combined difference monitoring.
            for (int c = 0; c < activeChannels; ++c)
            {
                const float processed = p.bypass ? alignedDry[c] :
                    (p.plosiveEnabled ? plosiveOut[c] : clickOut[c]);
                const float removed = alignedDry[c] - processed;
                const float output = p.difference && !p.bypass ? removed : processed;
                if (c == 0) left[i] = output; else right[i] = output;
                inPeak[c] = std::max(inPeak[c], std::abs(alignedDry[c]));
                outPeak[c] = std::max(outPeak[c], std::abs(output));
                if (p.clickEnabled && !p.bypass) removedClick2 += double(alignedDry[c] - clickOut[c]) * (alignedDry[c] - clickOut[c]);
                if (p.plosiveEnabled && !p.bypass) removedPlosive2 += double(clickOut[c] - plosiveOut[c]) * (clickOut[c] - plosiveOut[c]);
            }
        }
        if (telemetry)
        {
            telemetry->samplePosition.store(samplePosition, std::memory_order_release);
            for (int c = 0; c < 2; ++c)
            {
                telemetry->inputPeak[c].store(inPeak[c], std::memory_order_relaxed);
                telemetry->outputPeak[c].store(outPeak[c], std::memory_order_relaxed);
            }
            const double denom = std::max(1, samples * (stereo ? 2 : 1));
            clickEnv = smooth(clickEnv, float(std::sqrt(removedClick2 / denom)));
            plosiveActivity = smooth(plosiveActivity,
                float(std::sqrt(removedPlosive2 / denom)));
            telemetry->clickActivity.store(clickEnv, std::memory_order_relaxed);
            telemetry->plosiveReductionDb.store(removedPlosive2 > 0.0 ?
                20.0f * std::log10(float(std::sqrt(removedPlosive2 / denom)) + 1.0e-9f) : -120.0f,
                std::memory_order_relaxed);
        }
    }

    static float shapeMilliseconds(float shape) noexcept { return 0.02f + std::clamp(shape, 0.0f, 100.0f) * 0.0016f; }
private:
    struct Channel { std::array<float, 5> history{}; int cursor=0; float low=0, mid=0, previousLowAbs=0; };
    static float clean(float x) noexcept { return std::isfinite(x) ? std::clamp(x, -8.0f, 8.0f) : 0.0f; }
    static float smooth(float old, float now) noexcept { return old + 0.2f * (now - old); }
    static void report(Telemetry *t, uint64_t sample, float confidence, uint8_t type) noexcept
    {
        if (!t) return;
        const auto i = t->writeIndex.load(std::memory_order_relaxed);
        const auto slot = i % Telemetry::capacity;
        t->eventSamples[slot].store(sample, std::memory_order_relaxed);
        t->eventConfidence[slot].store(confidence, std::memory_order_relaxed);
        t->eventTypes[slot].store(type, std::memory_order_relaxed);
        t->writeIndex.store(i + 1, std::memory_order_release);
        t->eventCounter.fetch_add(1, std::memory_order_relaxed);
    }
    double sr = 48000.0;
    std::array<Channel, 2> channels{};
    uint64_t samplePosition=0, lastClickSample=0, lastPlosiveSample=0;
    float clickEnv=0, plosiveEnv=0, plosiveActivity=0, baseline=1.0e-5f;
    bool plosiveLatched=false;
    uint32_t plosiveHoldSamples=0;
};
} // namespace vocalis::click
