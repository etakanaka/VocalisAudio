#include "DSP/HumEngine.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <chrono>
#include <vector>

namespace
{
bool near(double a, double b, double tolerance) { return std::abs(a - b) <= tolerance; }
double sineLevel(vocalis::hum::HumEngine &engine, double hz, vocalis::hum::Parameters p,
                 bool process, double sr = 48000.0)
{
    const int n = int(sr * 2.0);
    std::vector<float> x(static_cast<size_t>(n), 0.0f);
    for (int i = 0; i < n; ++i) x[size_t(i)] = float(0.2 * std::sin(2.0 * 3.141592653589793 * hz * i / sr));
    if (process) engine.process(x.data(), nullptr, n, 1, p);
    double rms = 0;
    for (int i = n / 2; i < n; ++i) rms += double(x[size_t(i)]) * x[size_t(i)];
    return 10.0 * std::log10(rms / (n / 2));
}
}

int main()
{
    using namespace vocalis::hum;
    int failed = 0;
    auto check = [&](bool ok, const char *name) { std::cout << (ok ? "PASS " : "FAIL ") << name << '\n'; failed += !ok; };
    Parameters p;
    p.frequency = 50; p.amount = 100; p.q = 24;
    p.attenuation = {24, 18, 12, 8, 6, 5, 4, 3};
    Parameters factory;
    std::cout << "FACTORY_CURVE 20=" << HumEngine::responseDb(20, 48000, factory)
              << " 40=" << HumEngine::responseDb(40, 48000, factory)
              << " 50=" << HumEngine::responseDb(50, 48000, factory)
              << " 500=" << HumEngine::responseDb(500, 48000, factory) << '\n';
    const double response50 = HumEngine::responseDb(50, 48000, p);
    const double response100 = HumEngine::responseDb(100, 48000, p);
    std::cout << "RESPONSE_AT_CENTRE first=" << response50 << "dB second=" << response100 << "dB\n";
    check(near(response50, -24, 0.15), "first harmonic response matches configured attenuation");
    check(near(response100, -18, 0.15), "second harmonic response matches configured attenuation");
    const auto full = HumEngine::effectiveAttenuation(p);
    p.amount = 50;
    const auto half = HumEngine::effectiveAttenuation(p);
    check(near(half[0], full[0] * .5, .001), "Amount scales effective cuts without replacing stored values");
    check(p.attenuation[0] == 24, "stored harmonic attenuation survives Amount changes");
    p.amount = 0;
    check(std::abs(HumEngine::responseDb(50, 48000, p)) < .01, "zero Amount is transparent with HP disabled");
    p.amount = 100; p.highPassEnabled = true; p.highPassCutoff = 20; p.highPassSlope = 0;
    const double hp12 = HumEngine::responseDb(5, 48000, p);
    p.highPassSlope = 1;
    const double hp24 = HumEngine::responseDb(5, 48000, p);
    std::cout << "HIGHPASS_AT_5HZ 12dB=" << hp12 << "dB 24dB=" << hp24 << "dB\n";
    check(hp24 < hp12 - 8.0, "24 dB/oct high-pass is steeper than 12 dB/oct");
    p = Parameters{}; p.amount = 0;
    HumEngine engine; engine.prepare(48000);
    const double input = sineLevel(engine, 173, p, false);
    const double output = sineLevel(engine, 173, p, true);
    check(near(input, output, .05), "zero Amount signal path is transparent");
    p.amount = 100; p.attenuation[0] = 30; p.frequency = 60;
    engine.prepare(48000);
    const double dry60 = sineLevel(engine, 60, p, false);
    const double cut60 = sineLevel(engine, 60, p, true);
    std::cout << "MEASURED_60HZ_TONE_CHANGE=" << (cut60 - dry60) << "dB\n";
    check(cut60 < dry60 - 25.0, "real-time filter attenuates a 60 Hz tone");
    bool allRates = true;
    for (double sr : {44100.0, 48000.0, 96000.0})
    {
        engine.prepare(sr);
        allRates &= sineLevel(engine, 60, p, true, sr) < sineLevel(engine, 60, p, false, sr) - 25.0;
    }
    check(allRates, "harmonic filters process correctly at 44.1, 48, and 96 kHz");
    p = Parameters{};
    p.frequency = 20; p.amount = 100; p.q = 24;
    p.attenuation.fill(0);
    p.attenuation[0] = 60;
    engine.prepare(192000);
    const auto dry20 = sineLevel(engine, 20, p, false, 192000);
    const auto wet20 = sineLevel(engine, 20, p, true, 192000);
    std::cout << "MEASURED_20HZ_192K_TONE_CHANGE=" << wet20 - dry20 << "dB\n";
    check(near(wet20 - dry20, -60.0, .05), "minimum-frequency notch retains its depth at 192 kHz");
    p = Parameters{}; p.amount = 0; p.highPassEnabled = true; p.highPassCutoff = 20;
    engine.prepare(48000);
    std::vector<float> dc(96000, 0.25f);
    engine.process(dc.data(), nullptr, int(dc.size()), 1, p);
    double dcRms = 0;
    for (size_t i = dc.size() / 2; i < dc.size(); ++i) dcRms += double(dc[i]) * dc[i];
    dcRms = std::sqrt(dcRms / double(dc.size() / 2));
    check(dcRms < 1.0e-4, "high-pass filter removes steady DC offset");
    std::cout << "DC_OUTPUT_RMS=" << dcRms << '\n';
    p = Parameters{}; p.amount = 100; p.monitorMode = 1;
    engine.prepare(48000);
    std::vector<float> removed(96000);
    for (int i = 0; i < int(removed.size()); ++i) removed[size_t(i)] = float(0.2 * std::sin(2 * 3.141592653589793 * 50 * i / 48000.0));
    engine.process(removed.data(), nullptr, int(removed.size()), 1, p);
    double removedRms = 0;
    for (size_t i = removed.size() / 2; i < removed.size(); ++i) removedRms += double(removed[i]) * removed[i];
    removedRms = std::sqrt(removedRms / double(removed.size() / 2));
    check(removedRms > 0.08, "Removed monitoring emits the removed harmonic signal");
    for (bool automateHighPass : {false, true})
    {
        engine.prepare(48000);
        p = Parameters{};
        std::vector<float> x(72000);
        for (size_t i = 0; i < x.size(); ++i)
        {
            const double t = i * (2.0 * 3.141592653589793 / 48000.0);
            x[i] = float(.08 * std::sin(20 * t) + .08 * std::sin(240 * t) + .045 * std::sin(997 * t));
        }
        int position = 0, nextEvent = 1703, event = 0;
        while (position < int(x.size()))
        {
            if (position == nextEvent)
            {
                const bool high = event++ % 2 != 0;
                p.frequency = high ? 500.f : 20.f;
                p.q = high ? 60.f : 3.f;
                if (automateHighPass)
                {
                    p.amount = high ? 100.f : 0.f;
                    p.attenuation.fill(high ? 60.f : 0.f);
                    p.highPassEnabled = high;
                    p.highPassCutoff = high ? 100.f : 4.f;
                    p.highPassSlope = high ? 1 : 0;
                }
                nextEvent += 581;
            }
            const int block = std::min({64, nextEvent - position, int(x.size()) - position});
            engine.process(x.data() + position, nullptr, block, 1, p);
            position += block;
        }
        float peak = 0, largestStep = 0;
        for (size_t i = 1; i < x.size(); ++i)
        {
            peak = std::max(peak, std::abs(x[i]));
            largestStep = std::max(largestStep, std::abs(x[i] - x[i - 1]));
        }
        std::cout << "RAPID_AUTOMATION highpass=" << automateHighPass
                  << " peak=" << peak << " largest_step=" << largestStep << '\n';
        check(peak < 0.5f && largestStep < 0.05f,
              "rapid retuning keeps the controlled waveform below full scale and avoids large sample steps");
    }
    p = Parameters{};
    engine.prepare(48000);
    std::array<float, 512> benchL{}, benchR{};
    for (int i = 0; i < 512; ++i) { benchL[size_t(i)] = float(.1 * std::sin(i * .04)); benchR[size_t(i)] = benchL[size_t(i)]; }
    const auto begin = std::chrono::steady_clock::now();
    constexpr int benchmarkBlocks = 256;
    for (int i = 0; i < benchmarkBlocks; ++i)
        engine.process(benchL.data(), benchR.data(), int(benchL.size()), 2, p);
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
    const double audioSeconds = double(benchmarkBlocks * int(benchL.size())) / 48000.0;
    std::cout << "BENCHMARK seconds_audio=" << audioSeconds << " seconds_wall=" << elapsed
              << " realtime_percent=" << 100.0 * elapsed / audioSeconds << '\n';
    std::cout << "SUMMARY failures=" << failed << '\n';
    return failed == 0 ? 0 : 1;
}
