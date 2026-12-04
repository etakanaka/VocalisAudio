// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <atomic>

namespace
{
void require(bool pass, const char *message)
{
    std::cout << (pass ? "PASS " : "FAIL ") << message << '\n';
    if (!pass)
        throw std::runtime_error(message);
}
}

int main()
{
    try
    {
        CleanProcessor processor;
        require(processor.getName() == "Vocalis Clean", "processor product name");
        require(processor.state.getParameter(clean::params::noiseReduction) != nullptr,
                "stable Noise Reduction parameter exists");
        require(processor.state.getParameter(clean::params::bypass) != nullptr,
                "stable Bypass parameter exists");
        auto *reduction = processor.state.getParameter(clean::params::noiseReduction);
        auto *bypass = processor.state.getParameter(clean::params::bypass);
        require(std::abs(reduction->getNormalisableRange().start) < 1.0e-6f &&
                    std::abs(reduction->getNormalisableRange().end - 100.0f) < 1.0e-6f,
                "Noise Reduction range remains 0 to 100 percent");
        require(std::abs(processor.state.getRawParameterValue(clean::params::noiseReduction)->load() -
                         41.0f) < 1.0e-4f,
                "Noise Reduction default is 41 percent");
        require(processor.getBypassParameter() == bypass, "CLAP/JUCE bypass maps to stable Bypass parameter");

        processor.prepareToPlay(48000.0, 257);
        require(processor.getLatencySamples() == clean::dsp::AdaptiveSuppressor::latencySamples,
                "processor reports fixed STFT latency");
        juce::AudioBuffer<float> audio(2, 257);
        juce::MidiBuffer midi;
        for (int i = 0; i < audio.getNumSamples(); ++i)
        {
            const float value = .1f * std::sin(float(i) * .12f);
            audio.setSample(0, i, value);
            audio.setSample(1, i, value * .5f);
        }
        processor.processBlock(audio, midi);
        require(processor.meters.inputPeak[0].load() > .09f &&
                    processor.meters.outputPeak[0].load() >= 0.0f,
                "processor publishes audio-derived input and output meters");

        reduction->setValueNotifyingHost(reduction->convertTo0to1(72.5f));
        bypass->setValueNotifyingHost(1.0f);
        juce::MemoryBlock state;
        processor.getStateInformation(state);
        require(!state.isEmpty(), "processor state serializes");
        reduction->setValueNotifyingHost(reduction->convertTo0to1(4.0f));
        bypass->setValueNotifyingHost(0.0f);
        processor.setStateInformation(state.getData(), int(state.getSize()));
        require(std::abs(processor.state.getRawParameterValue(clean::params::noiseReduction)->load() -
                         72.5f) < .11f &&
                    processor.state.getRawParameterValue(clean::params::bypass)->load() > .5f,
                "state restore returns both user controls");

        CleanProcessor independent;
        independent.state.getParameter(clean::params::noiseReduction)->setValueNotifyingHost(
            independent.state.getParameter(clean::params::noiseReduction)->convertTo0to1(11.0f));
        require(std::abs(processor.state.getRawParameterValue(clean::params::noiseReduction)->load() -
                         independent.state.getRawParameterValue(clean::params::noiseReduction)->load()) >
                    10.0f,
                "processor instances own independent parameter state");
        CleanProcessor threaded;threaded.prepareToPlay(48000.0,128);std::atomic<bool> running{true},finite{true};std::atomic<int> changes{0};
        std::thread audioThread([&]{juce::AudioBuffer<float> block(2,128);juce::MidiBuffer m;for(int k=0;k<1800;++k){for(int c=0;c<2;++c)for(int n=0;n<128;++n)block.setSample(c,n,.04f*std::sin(float(k*128+n)*.05f));threaded.processBlock(block,m);for(int c=0;c<2;++c)for(int n=0;n<128;++n)if(!std::isfinite(block.getSample(c,n)))finite=false;}running=false;});
        while(running){auto* param=threaded.state.getParameter(clean::params::noiseReduction);param->setValueNotifyingHost(float(changes.fetch_add(1)%101)/100.f);auto v=threaded.meters.gainReductionDb.load();if(!std::isfinite(v)||v < -48.01f||v > .01f)finite=false;std::this_thread::yield();}
        audioThread.join();require(changes>0&&finite,"concurrent parameter updates, audio processing and atomic meter reads remain finite");
        std::cout << "PASS processor parameter, latency, meter, state and instance checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Plugin test failure: " << e.what() << '\n';
        return 1;
    }
}
