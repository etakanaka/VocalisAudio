// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>

namespace vocalis::clip {
struct Detection {
    bool reliable = false;
    bool inconclusive = false;
    float positive = 0.98f;
    float negative = 0.98f;
    float confidence = 0.0f; // heuristic evidence score, not a probability
    unsigned positiveRuns = 0, negativeRuns = 0;
    std::size_t positiveSamples = 0, negativeSamples = 0;
};

inline Detection analyse(const float* const* channels, unsigned channelCount,
                        std::size_t frames) noexcept {
    Detection out;
    if (channels == nullptr || channelCount == 0 || frames < 64) {
        out.inconclusive = true;
        return out;
    }
    double posSum = 0.0, negSum = 0.0;
    for (unsigned ch = 0; ch < channelCount; ++ch) {
        if (!channels[ch]) continue;
        const auto* x = channels[ch];
        for (std::size_t i = 0; i < frames; ++i) {
            if (!std::isfinite(x[i])) continue;
            const float a = std::abs(x[i]);
            if (a < 0.5f) continue;
            const bool positive = x[i] >= 0.0f;
            std::size_t end = i + 1;
            const float tolerance = std::max(1.0e-6f, a * 2.0e-5f);
            while (end < frames && std::isfinite(x[end]) &&
                   std::abs(x[end] - x[i]) <= tolerance) ++end;
            const auto run = end - i;
            // Requiring a multi-sample, high-level plateau avoids treating
            // ordinary quantisation repeats near a sinusoidal peak as clipping.
            if (run >= 4 && a >= 0.25f) {
                if (positive) { ++out.positiveRuns; out.positiveSamples += run; posSum += a * run; }
                else { ++out.negativeRuns; out.negativeSamples += run; negSum += a * run; }
            }
            i = end - 1;
        }
    }
    const auto total = static_cast<double>(frames) * channelCount;
    const double runRatio = static_cast<double>(out.positiveRuns + out.negativeRuns) /
                            std::max(1.0, total / 2048.0);
    const double sampleRatio = static_cast<double>(out.positiveSamples + out.negativeSamples) /
                               std::max(1.0, total);
    out.confidence = static_cast<float>(std::clamp(0.55 * std::min(runRatio, 1.0) +
                                                   0.45 * std::min(sampleRatio * 30.0, 1.0), 0.0, 1.0));
    const bool pos = out.positiveRuns >= 3 && out.positiveSamples >= 12;
    const bool neg = out.negativeRuns >= 3 && out.negativeSamples >= 12;
    out.reliable = (pos || neg) && out.confidence >= 0.18f;
    out.inconclusive = !out.reliable && (out.positiveRuns + out.negativeRuns > 0);
    if (pos) out.positive = static_cast<float>(std::clamp(posSum / out.positiveSamples * 0.997, 0.05, 1.8));
    if (neg) out.negative = static_cast<float>(std::clamp(negSum / out.negativeSamples * 0.997, 0.05, 1.8));
    return out;
}
} // namespace vocalis::clip
