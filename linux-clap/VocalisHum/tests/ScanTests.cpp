#include "PluginProcessor.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <memory>
#include <cstdint>
#include <thread>

struct ScanResult { vocalis::hum::ScanStatus status; float hz; float confidence; float appliedHz; };

ScanResult scan(double toneHz, bool silence = false, bool harmonicSeries = true,
                int fixture = 0, bool weakFundamental = false)
{
    auto processor = std::make_unique<HumProcessor>();
    constexpr double sr = 48000.0;
    processor->prepareToPlay(sr, 512);
    processor->requestScan();
    juce::AudioBuffer<float> block(2, 512);
    juce::MidiBuffer midi;
    int samples = 0;
    while (samples < 96000)
    {
        for (int i = 0; i < block.getNumSamples(); ++i)
        {
            const double t = double(samples + i) / sr;
            const double fundamentalLevel = weakFundamental ? 0.008 : 0.11;
            float x = silence ? 0.0f : float(fundamentalLevel * std::sin(2 * 3.141592653589793 * toneHz * t));
            if (!silence && harmonicSeries && fixture == 0)
                for (int h = 2; h <= 5; ++h)
                    x += float(0.035 / h * std::sin(2 * 3.141592653589793 * toneHz * h * t));
            if (fixture == 1)
            {
                static thread_local uint32_t seed = 0x712ac34u;
                seed = seed * 1664525u + 1013904223u;
                x = (float(seed >> 8) / 8388608.0f - 1.0f) * 0.035f;
            }
            if (fixture == 2)
            {
                const double moving = 105.0 + 52.0 * std::sin(2.0 * 3.141592653589793 * 0.6 * t);
                x = float(0.045 * std::sin(2.0 * 3.141592653589793 * moving * t) +
                          0.018 * std::sin(2.0 * 3.141592653589793 * moving * 2.0 * t));
            }
            if (fixture == 3) x = float(0.15 * std::sin(2.0 * 3.141592653589793 * 8.0 * t));
            if (fixture == 4) x = (samples + i == 200) ? 0.8f : 0.0f;
            if (fixture == 5)
            {
                x = 0.0f;
                if (t >= .65 && t < 1.05)
                    for (int h = 1; h <= 5; ++h)
                        x += float(0.12 / h * std::sin(2 * 3.141592653589793 * 60 * h * t));
            }
            block.setSample(0, i, x); block.setSample(1, i, x);
        }
        processor->processBlock(block, midi);
        samples += block.getNumSamples();
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(6);
    while (std::chrono::steady_clock::now() < deadline &&
           processor->scanStatus.load() == vocalis::hum::ScanStatus::scanning)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    const auto applyDeadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    while (processor->scanStatus.load() == vocalis::hum::ScanStatus::detected &&
           std::chrono::steady_clock::now() < applyDeadline &&
           std::abs(processor->state.getRawParameterValue(vocalis::hum::ids::frequency)->load() -
                    processor->scanFrequency.load()) > 0.02f)
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    return {processor->scanStatus.load(), processor->scanFrequency.load(), processor->scanConfidence.load(),
            processor->state.getRawParameterValue(vocalis::hum::ids::frequency)->load()};
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int failed = 0;
    auto check = [&](bool ok, const char *name)
    { std::cout << (ok ? "PASS " : "FAIL ") << name << '\n'; failed += !ok; };
    std::thread testThread([&]
    {
    const auto a = scan(49.8);
    check(a.status == vocalis::hum::ScanStatus::detected, "49.8 Hz harmonic hum is detected");
    check(std::abs(a.hz - 49.8f) < 0.6f, "49.8 Hz estimate stays within FFT resolution");
    check(std::abs(a.appliedHz - a.hz) < .02f, "accepted Scan result updates the Frequency parameter");
    const auto b = scan(60.2);
    check(b.status == vocalis::hum::ScanStatus::detected, "60.2 Hz harmonic hum is detected");
    check(std::abs(b.hz - 60.2f) < 0.6f, "60.2 Hz estimate stays within FFT resolution");
    check(std::abs(b.appliedHz - b.hz) < .02f, "accepted scan result survives after the detector worker returns");
    const auto c50 = scan(50.0);
    const auto c60 = scan(60.0);
    const auto c502 = scan(50.2, false, true, 0, true);
    const auto c598 = scan(59.8);
    std::cout << std::fixed << std::setprecision(2)
              << "SCAN_RESULT 49.8=" << a.hz << " conf=" << a.confidence
              << " 60.2=" << b.hz << " conf=" << b.confidence
              << " 50.0=" << c50.hz << " 60.0=" << c60.hz
              << " 50.2weak=" << c502.hz << " 59.8=" << c598.hz << '\n';
    check(c50.status == vocalis::hum::ScanStatus::detected && std::abs(c50.hz - 50.0f) < .5f,
          "exact 50 Hz hum is detected at the expected fundamental");
    check(c60.status == vocalis::hum::ScanStatus::detected && std::abs(c60.hz - 60.0f) < .5f,
          "exact 60 Hz hum is detected at the expected fundamental");
    check(c502.status == vocalis::hum::ScanStatus::detected && std::abs(c502.hz - 50.2f) < .6f,
          "weak-fundamental 50.2 Hz buzz is detected from its harmonics");
    check(c598.status == vocalis::hum::ScanStatus::detected && std::abs(c598.hz - 59.8f) < .6f,
          "59.8 Hz hum is detected");
    const auto c = scan(100.0, false, false);
    check(c.status != vocalis::hum::ScanStatus::detected || c.hz > 70.0f,
          "isolated 100 Hz tone is not confidently called 50 Hz hum");
    const auto music = scan(110.0, false, true);
    check(music.status != vocalis::hum::ScanStatus::detected,
          "non-mains musical harmonic series remains low confidence");
    const auto tone120 = scan(120.0, false, false);
    check(tone120.status != vocalis::hum::ScanStatus::detected || tone120.hz > 70.0f,
          "isolated 120 Hz tone is not confidently called 60 Hz hum");
    const auto d = scan(0.0, true);
    check(d.status == vocalis::hum::ScanStatus::noHum, "silence reports no reliable hum");
    check(scan(0.0, false, false, 1).status != vocalis::hum::ScanStatus::detected,
          "broadband noise is rejected");
    check(scan(0.0, false, false, 2).status != vocalis::hum::ScanStatus::detected,
          "frequency-moving speech-like tones are rejected");
    const auto rumble = scan(0.0, false, false, 3);
    std::cout << "RUMBLE status=" << int(rumble.status) << " hz=" << rumble.hz << " conf=" << rumble.confidence << '\n';
    check(rumble.status != vocalis::hum::ScanStatus::detected,
          "subsonic rumble is not reported as electrical hum");
    check(scan(0.0, false, false, 4).status != vocalis::hum::ScanStatus::detected,
          "short transient is rejected");
    const auto briefBuzz = scan(60, false, false, 5);
    check(briefBuzz.status != vocalis::hum::ScanStatus::detected && briefBuzz.appliedHz == 50.f,
          "a brief pitched harmonic burst cannot retune a two-second scan");
    {
        HumProcessor processor;
        processor.prepareToPlay(48000.0, 512);
        processor.requestScan();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        processor.cancelScan();
        check(processor.scanStatus.load() == vocalis::hum::ScanStatus::ready,
              "scan cancellation returns the detector to Ready without waiting for input");
    }
    std::cout << "SUMMARY failures=" << failed << '\n';
    if (auto *manager = juce::MessageManager::getInstance())
        juce::MessageManager::callAsync([manager] { manager->stopDispatchLoop(); });
    });
    if (auto *manager = juce::MessageManager::getInstance()) manager->runDispatchLoop();
    testThread.join();
    return failed == 0 ? 0 : 1;
}
