#include "PluginProcessor.h"
#include <cmath>
#include <iostream>
namespace { void set(ClickProcessor&p,const char*id,float v){auto*q=p.state.getParameter(id);q->setValueNotifyingHost(q->convertTo0to1(v));}float get(ClickProcessor&p,const char*id){return p.state.getRawParameterValue(id)->load();} }
int main()
{
 using namespace vocalis::click::ids;ClickProcessor a;set(a,threshold,71);set(a,shape,83);set(a,clickEnable,0);set(a,plosiveEnable,1);set(a,sensitivity,66);set(a,strength,47);set(a,frequencyLimit,212);juce::MemoryBlock state;a.getStateInformation(state);ClickProcessor b;b.setStateInformation(state.getData(),int(state.getSize()));
 const bool restored=get(b,threshold)==71&&get(b,shape)==83&&get(b,clickEnable)==0&&get(b,plosiveEnable)==1&&get(b,sensitivity)==66&&get(b,strength)==47&&std::abs(get(b,frequencyLimit)-212)<.11f;
 b.prepareToPlay(48000,128);juce::AudioBuffer<float> audio(1,8192);for(int i=0;i<audio.getNumSamples();++i)audio.setSample(0,i,.16f*std::sin(2*juce::MathConstants<float>::pi*120*i/48000.0f));audio.setSample(0,4096,1.0f);juce::MidiBuffer midi;b.processBlock(audio,midi);bool finite=true;for(int i=0;i<audio.getNumSamples();++i)finite=finite&&std::isfinite(audio.getSample(0,i));
 std::cout<<"state_round_trip_independent_click_plosive_params="<<(restored?"PASS":"FAIL")<<" mono_processing_finite="<<(finite?"PASS":"FAIL")<<" clap_id=audio.vocalis.click schema=1\n";return restored&&finite?0:1;
}
