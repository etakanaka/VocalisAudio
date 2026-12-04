// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <chrono>
#include <limits>
int main() {
    VocalisClipProcessor p;
    juce::MidiBuffer midi;
    auto* posParameter=p.state.getParameter("vc_positive_threshold");
    auto* negParameter=p.state.getParameter("vc_negative_threshold");
    auto* linkParameter=p.state.getParameter("vc_link_thresholds");
    linkParameter->setValueNotifyingHost(0.0f);
    posParameter->setValueNotifyingHost(posParameter->convertTo0to1(-7.0f));
    if(std::abs(negParameter->getValue()-negParameter->convertTo0to1(-.2f))>.01f) return 9;
    linkParameter->setValueNotifyingHost(1.0f);
    if(std::abs(posParameter->getValue()-negParameter->getValue())>.001f) return 10;
    posParameter->setValueNotifyingHost(posParameter->convertTo0to1(-.2f));
    for (const double rate : {44100.0,48000.0,96000.0}) {
        p.prepareToPlay(rate, 513);
        for (const int block : {31,127,257,513}) {
            juce::AudioBuffer<float> b(1, block);
            for (int i=0;i<b.getNumSamples();++i) {
                const float v=.9f*std::sin(2.0f*juce::MathConstants<float>::pi*1000.0f*i/rate);
                b.setSample(0,i,std::clamp(v,-.62f,.70f));
            }
            p.processBlock(b,midi);
            for (int i=0;i<b.getNumSamples();++i) if (!std::isfinite(b.getSample(0,i))) return 1;
        }
    }
    p.prepareToPlay(48000.0,4);
    juce::AudioBuffer<float> invalid(1,4);
    invalid.setSample(0,0,std::numeric_limits<float>::quiet_NaN());
    invalid.setSample(0,1,std::numeric_limits<float>::infinity());
    invalid.setSample(0,2,2.0f); invalid.setSample(0,3,-2.0f);
    p.processBlock(invalid,midi);
    for(int i=0;i<4;++i) if(!std::isfinite(invalid.getSample(0,i))) return 11;
    if(invalid.getSample(0,2)<1.5f) return 12; // floating-point headroom is retained
    // Exercise real playback capture, off-thread analysis, host-visible update and revert.
    p.startDetect();
    constexpr int block=256; int samples=0;
    while (samples < 17000) {
        juce::AudioBuffer<float> b(1,block);
        for (int i=0;i<block;++i) {
            const float v=.9f*std::sin(2.0f*juce::MathConstants<float>::pi*440.0f*(samples+i)/44100.0f);
            b.setSample(0,i,std::clamp(v,-.62f,.70f));
        }
        p.processBlock(b,midi); samples+=block;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    vocalis::clip::Detection detection; std::uint64_t revision=0;
    if (!p.consumeDetection(detection,revision) || !detection.reliable) return 3;
    if (!p.applyDetection(detection,revision)) return 4;
    if (std::abs(p.state.getRawParameterValue("vc_positive_threshold")->load()+3.1f)>1.0f) return 5;
    if (!p.revertDetection()) return 6;
    const float beforeClean=p.state.getRawParameterValue("vc_positive_threshold")->load();
    p.startDetect(); samples=0;
    while (samples < 17000) {
        juce::AudioBuffer<float> b(1,block);
        for (int i=0;i<block;++i) {
            const float v=.94f*std::sin(2.0f*juce::MathConstants<float>::pi*437.0f*(samples+i)/44100.0f);
            b.setSample(0,i,v);
        }
        p.processBlock(b,midi); samples+=block;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    vocalis::clip::Detection cleanScan;
    if (!p.consumeDetection(cleanScan,revision) || cleanScan.reliable) return 7;
    if (std::abs(p.state.getRawParameterValue("vc_positive_threshold")->load()-beforeClean)>0.001f) return 8;
    juce::MemoryBlock state; p.getStateInformation(state);
    if (state.getSize()==0) return 2;
    if(p.getNumPrograms()!=5) return 20;
    juce::StringArray programNames;
    for(int i=0;i<5;++i){p.setCurrentProgram(i);const auto name=p.getProgramName(i);if(name.isEmpty()||programNames.contains(name)||p.getCurrentProgram()!=i)return 21;programNames.add(name);const float positive=p.state.getRawParameterValue("vc_positive_threshold")->load();const float negative=p.state.getRawParameterValue("vc_negative_threshold")->load();juce::MemoryBlock saved;p.getStateInformation(saved);p.setCurrentProgram((i+1)%5);p.setStateInformation(saved.getData(),int(saved.getSize()));if(p.getCurrentProgram()!=i||std::abs(p.state.getRawParameterValue("vc_positive_threshold")->load()-positive)>.01f||std::abs(p.state.getRawParameterValue("vc_negative_threshold")->load()-negative)>.01f)return 22;}
    std::cout << "plugin parameter count=" << p.getParameters().size() << ", detector confidence=" << detection.confidence
              << ", positive/negative runs=" << detection.positiveRuns << "/" << detection.negativeRuns << '\n';
}
