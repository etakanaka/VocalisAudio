/* Vocalis Playlist — Copyright (C) 2026 Enos Takanaka, Vocalis Audio.
   AI-assisted development using OpenAI Codex. SPDX-License-Identifier: AGPL-3.0-or-later */
#pragma once
#include "PeakProtection.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace playlist
{
inline double db(double x)
{
    return 10.0 * std::log10(std::max(x, 1.e-20));
}
inline double amplitude(double x)
{
    return std::pow(10.0, x / 20.0);
}
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double tick(double x)
    {
        double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};
struct Controls
{
    double target = -18, up = 9, down = 12, threshold = -45, tone = 0, output = 0;
    bool fast = false, tonal = false, bypass = false;
};
struct Reading
{
    std::array<float, 2> input{}, output{};
    float level = -120, gain = 0;
    bool active = false, clip = false;
};
class Engine
{
  public:
    void prepare(double rate)
    {
        sr = std::isfinite(rate) ? std::clamp(rate, 8000.0, 384000.0) : 48000.0;
        protection.prepare(sr);
        rangeSlew = 24.0 / std::ceil(.040 * sr);
        reset();
        // Bilinear design from the published BS.1770 48 kHz response.
        const double k = std::tan(3.141592653589793 * 1681.974450955533 / sr),
                     q = .7071752369554196;
        const double vh = std::pow(10.0, 3.999843853973347 / 20),
                     vb = std::pow(vh, .4996667741545416), d = 1 + k / q + k * k;
        for (int c = 0; c < 2; ++c)
        {
            shelf[c] = {(vh + vb * k / q + k * k) / d, 2 * (k * k - vh) / d,
                        (vh - vb * k / q + k * k) / d, 2 * (k * k - 1) / d,
                        (1 - k / q + k * k) / d};
            const double h = std::tan(3.141592653589793 * 38.13547087602444 / sr),
                         hq = .5003270373238773, hd = 1 + h / hq + h * h;
            // RLB numerator is intentionally unity-normalised at 48 kHz (BS.1770 table 2).
            high[c] = {1, -2, 1, 2 * (h * h - 1) / hd, (1 - h / hq + h * h) / hd};
        }
        for (int i = 0; i < 2; ++i)
        {
            detector[i] = std::exp(-1 / (sr * (i == 0 ? 1.0 : .4)));
            raise[i] = std::exp(-1 / (sr * (i == 0 ? 3.0 : 1.2)));
            lower[i] = std::exp(-1 / (sr * (i == 0 ? 1.2 : .45)));
        }
        quickC = std::exp(-1 / (sr * .05));
        smooth = std::exp(-1 / (sr * .02));
        tiltC = 1 - std::exp(-2 * 3.141592653589793 * 1000 / sr);
    }
    void reset()
    {
        gain = energy = quick = raw = toneAmount = trim = wet = 0;
        active = false;
        firstFrame = true;
        dryMix = 0;
        protection.reset();
        age = 0;
        low = {};
        for (int c = 0; c < 2; ++c)
        {
            shelf[c].z1 = shelf[c].z2 = 0;
            high[c].z1 = high[c].z2 = 0;
        }
    }
    Reading process(float *const *channels, int count, int samples, const Controls &p)
    {
        Reading r;
        if (count < 1 || samples < 1)
            return r;
        count = std::min(count, 2);
        for (int i = 0; i < samples; ++i)
        {
            std::array<double, 2> x{};
            double e = 0, rawPower = 0;
            for (int c = 0; c < count; ++c)
            {
                double v = channels[c][i];
                if (!std::isfinite(v))
                    v = 0;
                v = std::clamp(v, -32.0, 32.0);
                x[c] = v;
                r.input[c] = std::max(r.input[c], float(std::abs(v)));
                const double w = high[c].tick(shelf[c].tick(v));
                e += w * w;
                rawPower += v * v;
            }
            int mode = p.fast ? 1 : 0;
            energy = detector[mode] * energy + (1 - detector[mode]) * e;
            quick = quickC * quick + (1 - quickC) * e;
            raw = quickC * raw + (1 - quickC) * rawPower / count;
            double level = -.691 + db(energy), fastLevel = -.691 + db(quick), rawDb = db(raw);
            if (active && rawDb < p.threshold - 3)
                active = false;
            else if (!active && rawDb > p.threshold)
                active = true;
            age = std::min(age + 1.0 / sr, 1.0);
            const double requested = p.target - level;
            double wanted = std::clamp(requested, -p.down, p.up);
            // Freeze upward correction during silence and substantial downward transitions/fades.
            if (!active || age < .4 || fastLevel < level - 3)
                wanted = std::min(wanted, gain);
            if (!active)
                wanted = std::min(
                    0.0, gain); // return positive gain toward unity, never boost the noise floor.
            // Chatter suppression must not strand positive correction during silence.
            if (active && std::abs(wanted - gain) < .3)
                wanted = gain;
            wanted = std::clamp(wanted, -p.down, p.up);
            if (gain > p.up)
                gain = std::max(p.up, gain - rangeSlew);
            else if (gain < -p.down)
                gain = std::min(-p.down, gain + rangeSlew);
            else
            {
                const double coeff = wanted > gain ? raise[mode] : lower[mode];
                gain = std::clamp(coeff * gain + (1 - coeff) * wanted, -p.down, p.up);
            }
            toneAmount = smooth * toneAmount + (1 - smooth) * (p.tonal ? p.tone : 0);
            trim = smooth * trim + (1 - smooth) * p.output;
            wet = smooth * wet + (1 - smooth) * (p.bypass ? 0 : 1);
            double g = amplitude(gain + trim), loGain = amplitude(-1.5 * toneAmount),
                   hiGain = amplitude(1.5 * toneAmount);
            const double bypassTarget = p.bypass ? 1.0 : 0.0;
            dryMix = firstFrame ? bypassTarget : smooth * dryMix + (1 - smooth) * bypassTarget;
            firstFrame = false;
            PeakProtection::Stereo programme{};
            for (int c = 0; c < count; ++c)
            {
                low[c] += tiltC * (x[c] - low[c]);
                double coloured = loGain * low[c] + hiGain * (x[c] - low[c]);
                double y = x[c] + wet * (coloured * g - x[c]);
                programme[c] = std::isfinite(y) ? y : 0.0;
            }
            const auto protectedFrame = protection.tick(programme, dryMix, count);
            for (int c = 0; c < count; ++c)
            {
                const double y = protectedFrame[c];
                channels[c][i] = float(y);
                r.output[c] = std::max(r.output[c], float(std::abs(y)));
                r.clip |= std::abs(y) >= 1;
            }
            r.level = float(level);
            r.active = active;
        }
        // Report the rider contribution actually mixed into the output, including bypass fade.
        // Output trim and tonal shaping retain their separate controls/readouts.
        r.gain = float(20 * std::log10(1 + wet * (amplitude(gain) - 1)));
        return r;
    }
    int latency() const { return protection.latency(); }

    double applied() const
    {
        return gain;
    }
    const Biquad &weightingShelf() const
    {
        return shelf[0];
    }

  private:
    double sr = 48000, energy = 0, quick = 0, raw = 0, gain = 0, age = 0, toneAmount = 0, trim = 0,
           wet = 0, quickC = 0, smooth = 0, tiltC = 0;
    bool active = false, firstFrame = true;
    double dryMix = 0, rangeSlew = 0;
    PeakProtection protection;
    std::array<double, 2> low{}, detector{}, raise{}, lower{};
    std::array<Biquad, 2> shelf{}, high{};
};
} // namespace playlist
