/* Copyright (C) 2026 Enos Takanaka; AI-assisted using OpenAI Codex. AGPL-3.0-or-later. */
#include "Engine.h"
#include <bit>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
void require(bool b, const char *m)
{
    if (!b)
        throw std::runtime_error(m);
}
playlist::Reading render(playlist::Engine &e, playlist::Controls p, double amplitude,
                         double seconds, double sr = 48000, int block = 257, int channels = 2,
                         uint64_t *hash = nullptr)
{
    std::array<float, 1024> a{}, b{};
    float *ptr[] = {a.data(), b.data()};
    playlist::Reading r;
    for (int n = 0; n < int(seconds * sr);)
    {
        int size = std::min(block, int(seconds * sr) - n);
        for (int i = 0; i < size; ++i)
            a[i] = b[i] = float(amplitude * std::sin(2 * 3.141592653589793 * 997 * (n + i) / sr));
        r = e.process(ptr, channels, size, p);
        for (int i = 0; i < size; ++i)
        {
            require(std::isfinite(a[i]), "nonfinite output");
            if (hash)
                *hash = (*hash ^ std::bit_cast<uint32_t>(a[i])) * 1099511628211ULL;
            require(std::abs(a[i] - b[i]) < 1.e-6 || channels == 1, "stereo linking");
        }
        require(r.gain <= p.up + .0001 && r.gain >= -p.down - .0001, "range");
        n += size;
    }
    return r;
}
int main()
{
    try
    {
        playlist::Controls p;
        playlist::Engine e;
        e.prepare(48000);
        auto r = render(e, p, 0, 3);
        require(r.gain == 0 && !r.active, "silence boost");
        r = render(e, p, .1, 8);
        require(std::abs(r.level - (-20.0)) < .08, "BS1770 stereo 997 calibration");
        require(r.gain > 1, "quiet gain");
        e.prepare(48000);
        r = render(e, p, .1, 8, 48000, 257, 1);
        require(std::abs(r.level - (-23.01)) < .08, "BS1770 mono calibration");
        e.prepare(48000);
        r = render(e, p, .001, 10);
        require(r.gain == 0 && !r.active, "threshold noise boost");
        p.up = 3;
        e.prepare(48000);
        r = render(e, p, .02, 20);
        require(r.gain > 2.5 && r.gain <= 3, "positive clamp");
        p.down = 4;
        r = render(e, p, 1, 20);
        require(r.gain < -3.5 && r.gain >= -4, "negative clamp");
        p = {};
        playlist::Engine slow, fast;
        slow.prepare(48000);
        fast.prepare(48000);
        auto s = render(slow, p, .03, 3);
        p.fast = true;
        auto f = render(fast, p, .03, 3);
        require(f.gain > s.gain + .5, "attack modes identical");
        p = {};
        e.prepare(48000);
        render(e, p, .03, 10);
        r = render(e, p, 0, 3);
        require(!r.active, "silence gate after speech");
        for (double sr : {8000., 44100., 48000., 96000., 192000., 384000.})
            for (int size : {1, 64, 257, 1024})
            {
                e.prepare(sr);
                p.tonal = true;
                p.tone = 1;
                render(e, p, .2, .15, sr, size);
                p.tonal = false;
                render(e, p, .2, .1, sr, size);
            }
        float a[4] = {std::numeric_limits<float>::quiet_NaN(),
                      std::numeric_limits<float>::infinity(),
                      -std::numeric_limits<float>::infinity(), .1f};
        float *b[] = {a};
        e.process(b, 1, 4, p);
        for (auto v : a)
            require(std::isfinite(v), "NaN sanitization");
        e.process(b, 1, 0, p);
        playlist::Engine first, second;
        first.prepare(48000);
        second.prepare(48000);
        p = {};
        uint64_t hash1 = 1469598103934665603ULL, hash2 = hash1;
        auto x = render(first, p, .08, 5, 48000, 64, 2, &hash1);
        auto y = render(second, p, .08, 5, 48000, 257, 2, &hash2);
        require(x.gain == y.gain && x.level == y.level && hash1 == hash2,
                "full audio block-size deterministic");
        e.prepare(48000);
        p.output = 6;
        p.up = 0;
        p.down = 0;
        r = render(e, p, .9, 1);
        require(!r.clip && r.output[0] < .842, "protected output peak");
        p.bypass = true;
        e.prepare(48000);
        require(render(e, p, 1.1, 1).clip, "bypassed output clip detection");
        e.prepare(48000);
        p = {};
        p.bypass = true;
        r = render(e, p, .2, 1);
        require(std::abs(r.output[0] - .2) < .001, "bypass unity");
        // Independent tonal response: neutral identity and bounded spectral changes.
        auto response = [](bool enabled, double tone, double frequency)
        {
            playlist::Engine engine;
            engine.prepare(48000);
            playlist::Controls ctl;
            ctl.up = ctl.down = 0;
            ctl.tonal = enabled;
            ctl.tone = tone;
            float data[256];
            float *ptr[] = {data};
            double sum = 0;
            for (int k = 0; k < 400; ++k)
            {
                for (int i = 0; i < 256; ++i)
                    data[i] = float(
                        .1 * std::sin(2 * 3.141592653589793 * frequency * (k * 256 + i) / 48000));
                engine.process(ptr, 1, 256, ctl);
                if (k > 200)
                    for (float v : data)
                        sum += v * v;
            }
            return sum;
        };
        for (double frequency : {100., 10000.})
        {
            double neutral = response(false, 0, frequency), warm = response(true, -1, frequency),
                   bright = response(true, 1, frequency);
            require(std::abs(10 * std::log10(response(true, 0, frequency) / neutral)) < .001,
                    "neutral tonal unity");
            require(std::abs(10 * std::log10(bright / neutral)) < 1.6 &&
                        std::abs(10 * std::log10(warm / neutral)) < 1.6,
                    "tonal bounds");
            require(frequency < 1000 ? warm > bright : bright > warm, "tonal direction");
        }
        // Observe discontinuities on DC while toggling tone, trim and bypass.
        e.prepare(48000);
        p = {};
        p.up = p.down = 0;
        double last = .1, maxStep = 0;
        for (int n = 0; n < 240000; ++n)
        {
            p.bypass = (n / 24000) % 2;
            p.tonal = (n / 12000) % 2;
            p.tone = (n / 6000) % 2 ? 1 : -1;
            p.output = (n / 48000) % 2 ? 6 : 0;
            float sample = .1f;
            float *ptr[] = {&sample};
            e.process(ptr, 1, 1, p);
            if (n > 1000)
                maxStep = std::max(maxStep, std::abs(sample - last));
            last = sample;
        }
        require(maxStep < .001, "unsmoothed bypass/tonal/trim step");
        // Synthetic speech/music transitions, including fades and transients, without a corpus
        // claim.
        e.prepare(48000);
        p = {};
        float l[256], rr[256];
        float *ptr[] = {l, rr};
        double previous = 0, maxJump = 0;
        auto begin = std::chrono::steady_clock::now();
        for (int block = 0; block < 112500; ++block)
        {
            for (int i = 0; i < 256; ++i)
            {
                double t = (block * 256.0 + i) / 48000;
                double env = block % 1200 < 600 ? .04 : .35;
                double v = env * (.6 * std::sin(2 * 3.141592653589793 * 170 * t) +
                                  .3 * std::sin(2 * 3.141592653589793 * 997 * t));
                if (block % 1200 > 1100)
                    v *= double(1200 - block % 1200) / 100;
                l[i] = rr[i] = float(v);
            }
            auto reading = e.process(ptr, 2, 256, p);
            maxJump = std::max(maxJump, std::abs(double(reading.gain) - previous));
            previous = reading.gain;
            require(std::isfinite(reading.level), "long-run instability");
        }
        double duration =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
        std::cout << "PASS silence, 997 Hz K-weight calibration, quiet/loud material, threshold, "
                     "range, response, tonal switching, stereo, NaN/inf, empty buffers, sample "
                     "rates, block determinism, clip, bypass\nPASS 600 simulated seconds synthetic "
                     "speech/music/transitions/fades in "
                  << duration << " s; maximum block gain movement " << maxJump << " dB\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
