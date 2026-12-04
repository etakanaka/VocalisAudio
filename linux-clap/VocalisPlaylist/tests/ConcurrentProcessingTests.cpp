/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. AI-assisted using OpenAI Codex.
   SPDX-License-Identifier: AGPL-3.0-or-later */
#include "PluginProcessor.h"
#include <iostream>
#include <thread>
// Runtime stress, not a substitute for ThreadSanitizer or a hard real-time scheduling proof.
int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    PlaylistProcessor p;
    p.prepareToPlay(48000, 256);
    juce::AudioBuffer<float> b(2, 256);
    juce::MidiBuffer midi;
    std::atomic<bool> start{false}, done{false}, failed{false};
    std::thread audio(
        [&]
        {
            while (!start.load())
                std::this_thread::yield();
            for (int block = 0; block < 50000; ++block)
            {
                for (int i = 0; i < 256; ++i)
                {
                    b.setSample(0, i, .1f * std::sin(float(block * 256 + i) * .13f));
                    b.setSample(1, i, .25f * b.getSample(0, i));
                }
                p.processBlock(b, midi);
                for (int i = 0; i < 256; ++i)
                    if (!std::isfinite(b.getSample(0, i)) ||
                        std::abs(b.getSample(1, i) - .25f * b.getSample(0, i)) > 1.e-6f)
                        failed = true;
            }
            done = true;
        });
    std::thread meters(
        [&]
        {
            while (!start.load())
                std::this_thread::yield();
            while (!done.load())
            {
                for (int i = 0; i < 2; ++i)
                    if (!std::isfinite(p.inputPeak[i].exchange(0)) ||
                        !std::isfinite(p.outputPeak[i].exchange(0)))
                        failed = true;
                const float g = p.applied.load();
                if (!std::isfinite(g) || g > 18.001f || g < -24.001f ||
                    !std::isfinite(p.detector.load()))
                    failed = true;
                std::this_thread::yield();
            }
        });
    std::thread controls(
        [&]
        {
            while (!start.load())
                std::this_thread::yield();
            for (int n = 0; n < 4000; ++n)
            {
                for (int i = 0; i < 9; ++i)
                {
                    auto *q = p.state.getParameter(paramIds[i]);
                    const float value = q->isDiscrete()
                                            ? float(n % q->getNumSteps()) / (q->getNumSteps() - 1)
                                            : float(n % 101) / 100;
                    q->setValueNotifyingHost(value);
                }
                if (n % 40 == 0)
                {
                    juce::MemoryBlock state;
                    p.getStateInformation(state);
                    p.setStateInformation(state.getData(), int(state.getSize()));
                }
                std::this_thread::yield();
            }
        });
    start = true;
    audio.join();
    controls.join();
    meters.join();
    if (failed)
    {
        std::cerr << "FAIL concurrent audio/automation/state/meter stress\n";
        return 1;
    }
    std::cout << "PASS 50000 audio callbacks alongside 4000 nine-parameter automation sweeps, 100 "
                 "state roundtrips and concurrent meter exchange; finite output and stereo "
                 "linkage. Runtime stress only.\n";
}
