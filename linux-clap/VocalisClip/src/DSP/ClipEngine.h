// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vocalis::clip {
enum class Quality : int { low = 0, medium = 1, high = 2 };

// Bounded, block-local plateau repair. Only repeated near-identical samples
// beyond a threshold are reconstructed; loud isolated peaks are preserved.
inline void repair(float* x, std::size_t n, float positive, float negative,
                   Quality quality) noexcept {
    if (!x || n < 4) return;
    std::size_t i = 1;
    while (i + 1 < n) {
        if (!std::isfinite(x[i])) { ++i; continue; }
        const bool pos = x[i] >= positive;
        const bool neg = x[i] <= -negative;
        if (!pos && !neg) { ++i; continue; }
        const std::size_t begin = i;
        const float plateau = x[i];
        const float tol = std::max(1.0e-6f, std::abs(plateau) * 2.0e-5f);
        while (i + 1 < n && std::isfinite(x[i + 1]) && std::abs(x[i + 1] - plateau) <= tol) ++i;
        const std::size_t end = i;
        const auto length = end - begin + 1;
        if (length >= 2 && begin > 0 && end + 1 < n) {
            const float left = x[begin - 1], right = x[end + 1];
            const float outerLeft = begin > 1 ? x[begin - 2] : left;
            const float outerRight = end + 2 < n ? x[end + 2] : right;
            const float span = static_cast<float>(length + 1);
            const float m0 = (left - outerLeft) * span;
            const float m1 = (outerRight - right) * span;
            const float m0High = begin >= 3 ? (3.0f*left-4.0f*x[begin-2]+x[begin-3])*0.5f*span : m0;
            const float m1High = end+3 < n ? (-3.0f*right+4.0f*x[end+2]-x[end+3])*0.5f*span : m1;
            for (std::size_t k = 0; k < length; ++k) {
                const float t = static_cast<float>(k + 1) / span;
                float y = left + (right - left) * t;
                if (quality == Quality::low) {
                    y += 0.5f * (m0 - m1) * t * (1.0f - t);
                } else if (quality == Quality::medium) {
                    const float t2=t*t, t3=t2*t;
                    y=(2*t3-3*t2+1)*left+(t3-2*t2+t)*m0+(-2*t3+3*t2)*right+(t3-t2)*m1;
                } else if (quality == Quality::high) {
                    const float t2=t*t, t3=t2*t;
                    y=(2*t3-3*t2+1)*left+(t3-2*t2+t)*m0High+(-2*t3+3*t2)*right+(t3-t2)*m1High;
                }
                const float bound = std::max(std::abs(left), std::abs(right)) + 0.12f;
                x[begin + k] = std::clamp(y, -bound, bound);
            }
        }
        ++i;
    }
}
} // namespace vocalis::clip
