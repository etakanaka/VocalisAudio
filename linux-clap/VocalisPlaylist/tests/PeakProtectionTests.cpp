/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. SPDX-License-Identifier: AGPL-3.0-or-later */
#include "PeakProtection.h"
#include <iostream>
#include <stdexcept>

namespace
{
void check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void exercise(double rate)
{
    playlist::PeakProtection stage;
    stage.prepare(rate);
    const auto attack = std::max(192, int(std::ceil(.008 * rate)));
    const auto delay = attack + 63;
    check(stage.latency() == delay, "latency calculation");
    for (int i = 0; i <= delay; ++i)
    {
        const double impulse = i == 0 ? .1 : 0;
        const auto out = stage.tick({impulse, -.25 * impulse}, 0, 2);
        check(out[0] == (i == delay ? .1 : 0), "unity and exact impulse delay");
        check(out[1] == -.25 * out[0], "stereo impulse");
    }
    stage.reset();
    double oldDb = 0, maxPeak = 0, minGain = 1, maxStep = 0;
    for (int i = 0; i < int(rate * 2); ++i)
    {
        const double sample = i >= attack * 2 && i < attack * 10
                                  ? std::cos(2 * std::numbers::pi * .31 * i) * 7 : .1;
        const auto out = stage.tick({-.25 * sample, sample}, 0, 2);
        check(out[0] == -.25 * out[1], "asymmetric stereo linking");
        const double db = 20 * std::log10(stage.gain());
        maxStep = std::max(maxStep, std::abs(db - oldDb));
        maxPeak = std::max(maxPeak, std::abs(out[1]));
        minGain = std::min(minGain, stage.gain());
        oldDb = db;
    }
    check(maxPeak <= .841396 && maxPeak > .1, "standalone peak constraint");
    check(minGain < .15 && oldDb == 0, "reduction and exact release to unity");
    check(maxStep <= 72. / attack + 1e-9, "bounded limiter gain slew");
    stage.reset();
    for (int i = 0; i <= delay; ++i)
    {
        const auto out = stage.tick({2, -.5}, 1, 2);
        check(out[0] == (i == delay ? 2 : 0), "bypass is delayed and unattenuated");
    }
    std::cout << rate << " Hz: delay=" << delay << " samples max_abs=" << maxPeak
              << " max_gain_step=" << maxStep << " dB\n";
}
}
int main()
{
    try
    {
        for (const double rate : {8000., 44100., 48000., 96000., 192000., 384000.})
            exercise(rate);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
