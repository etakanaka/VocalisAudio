// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

namespace {
using namespace juce; using namespace vocalis::click;
constexpr auto stateType="VocalisClickState";
struct FactoryPreset
{
 float threshold, shape, sensitivity, strength, frequency;
 bool click, plosive;
};
constexpr FactoryPreset presets[] = {{26,28,32,24,135,true,false},{48,20,30,20,140,true,false},{42,70,30,28,160,true,false},{50,76,28,24,170,true,false},{72,55,54,42,180,true,false},{0,35,32,25,120,false,true},{0,35,48,50,160,false,true},{43,48,42,38,155,true,true}};
AudioProcessorValueTreeState::ParameterLayout layout()
{
 AudioProcessorValueTreeState::ParameterLayout p;
 p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::threshold,1},"Threshold",NormalisableRange<float>(0,100),0,"%"));
 p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::shape,1},"Shape",NormalisableRange<float>(0,100),50,"%"));
 p.add(std::make_unique<AudioParameterBool>(ParameterID{ids::clickEnable,1},"Click Enable",true));
 p.add(std::make_unique<AudioParameterBool>(ParameterID{ids::plosiveEnable,1},"Plosive Enable",false));
 p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::sensitivity,1},"Plosive Sensitivity",NormalisableRange<float>(0,100),38,"%"));
 p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::strength,1},"Plosive Strength",NormalisableRange<float>(0,100),30,"%"));
 p.add(std::make_unique<AudioParameterFloat>(ParameterID{ids::frequencyLimit,1},"Frequency Limit",NormalisableRange<float>(20,350,0.1f),150,"Hz"));
 p.add(std::make_unique<AudioParameterChoice>(ParameterID{ids::monitor,1},"Monitor",StringArray{"Audio","Difference"},0));
 p.add(std::make_unique<AudioParameterBool>(ParameterID{ids::bypass,1},"Bypass",false));
 return p;
}
}
ClickProcessor::ClickProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::mono(),true).withOutput("Output",juce::AudioChannelSet::mono(),true)),state(*this,nullptr,stateType,createParameterLayout())
{
 threshold=state.getParameter(vocalis::click::ids::threshold); shape=state.getParameter(vocalis::click::ids::shape);
 clickEnable=state.getParameter(vocalis::click::ids::clickEnable); plosiveEnable=state.getParameter(vocalis::click::ids::plosiveEnable);
 sensitivity=state.getParameter(vocalis::click::ids::sensitivity); strength=state.getParameter(vocalis::click::ids::strength);
 frequencyLimit=state.getParameter(vocalis::click::ids::frequencyLimit); monitor=state.getParameter(vocalis::click::ids::monitor); bypass=state.getParameter(vocalis::click::ids::bypass);
}
juce::AudioProcessorValueTreeState::ParameterLayout ClickProcessor::createParameterLayout(){return layout();}
void ClickProcessor::prepareToPlay(double sr,int){engine.prepare(sr); setLatencySamples(1);}
void ClickProcessor::reset()
{
 engine.reset();
 for(auto& peak : telemetry.inputPeak) peak.store(0, std::memory_order_relaxed);
 for(auto& peak : telemetry.outputPeak) peak.store(0, std::memory_order_relaxed);
 telemetry.clickActivity.store(0, std::memory_order_relaxed);
 telemetry.plosiveReductionDb.store(-120, std::memory_order_relaxed);
 telemetry.eventCounter.store(0, std::memory_order_relaxed);
 telemetry.samplePosition.store(0, std::memory_order_release);
 telemetry.writeIndex.store(0, std::memory_order_release);
}
bool ClickProcessor::isBusesLayoutSupported(const BusesLayout &l) const {return l.getMainInputChannelSet()==juce::AudioChannelSet::mono()&&l.getMainOutputChannelSet()==juce::AudioChannelSet::mono();}
juce::AudioProcessorParameter *ClickProcessor::getBypassParameter() const{return state.getParameter(vocalis::click::ids::bypass);}
vocalis::click::Parameters ClickProcessor::parameters() const noexcept
{
 using namespace vocalis::click;
 const auto value = [](const juce::RangedAudioParameter* parameter) {
  return parameter->convertFrom0to1(parameter->getValue());
 };
 Parameters p;
 p.threshold = value(threshold); p.shape = value(shape);
 p.clickEnabled = value(clickEnable) >= .5f; p.plosiveEnabled = value(plosiveEnable) >= .5f;
 p.sensitivity = value(sensitivity); p.strength = value(strength);
 p.frequencyLimit = value(frequencyLimit); p.difference = value(monitor) >= .5f;
 p.bypass = value(bypass) >= .5f;
 return p;
}
void ClickProcessor::render(juce::AudioBuffer<float>&b,bool force)
{
 juce::ScopedNoDenormals noDenormals;const int in=getTotalNumInputChannels(),out=getTotalNumOutputChannels();for(int c=in;c<out;++c)b.clear(c,0,b.getNumSamples());
 auto p=parameters();p.bypass=p.bypass||force;engine.process(b.getWritePointer(0),out>1?b.getWritePointer(1):nullptr,b.getNumSamples(),out,p,&telemetry);
}
void ClickProcessor::processBlock(juce::AudioBuffer<float>&b,juce::MidiBuffer&m){m.clear();render(b,false);}
void ClickProcessor::processBlockBypassed(juce::AudioBuffer<float>&b,juce::MidiBuffer&m){m.clear();render(b,true);}
const juce::String ClickProcessor::getProgramName(int i){static const char* names[]={"Gentle Dialogue Repair","Digital Clicks","Archival Recording","Vinyl Clicks","Strong Impulses","Gentle Plosive Control","Podcast Air-Blast Repair","Clicks + Plosives"};return juce::isPositiveAndBelow(i,8)?names[i]:"";}
juce::String ClickProcessor::getPresetDisplayName()
{
 const int index = getCurrentProgram();
 const auto& preset = presets[index];
 const auto current = parameters();
 // Allow the round-trip error of normalised float parameters.
 constexpr float epsilon = 0.0001f;
 if (std::abs(current.threshold - preset.threshold) <= epsilon
     && std::abs(current.shape - preset.shape) <= epsilon
     && std::abs(current.sensitivity - preset.sensitivity) <= epsilon
     && std::abs(current.strength - preset.strength) <= epsilon
     && std::abs(current.frequencyLimit - preset.frequency) <= epsilon
     && current.clickEnabled == preset.click && current.plosiveEnabled == preset.plosive)
  return getProgramName(index);
 return "Custom";
}
void ClickProcessor::setCurrentProgram(int i)
{
 if(!juce::isPositiveAndBelow(i,8))return;
 const auto& q = presets[i];
 auto set=[this](const char*id,float v){auto*p=state.getParameter(id);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();};set(vocalis::click::ids::threshold,q.threshold);set(vocalis::click::ids::shape,q.shape);set(vocalis::click::ids::sensitivity,q.sensitivity);set(vocalis::click::ids::strength,q.strength);set(vocalis::click::ids::frequencyLimit,q.frequency);set(vocalis::click::ids::clickEnable,q.click?1:0);set(vocalis::click::ids::plosiveEnable,q.plosive?1:0);presetIndex.store(i);
}
void ClickProcessor::getStateInformation(juce::MemoryBlock& data)
{
 auto tree = state.copyState();
 for (auto child : tree)
  if (auto* parameter = state.getParameter(child.getProperty("id").toString()))
   child.setProperty("value", parameter->convertFrom0to1(parameter->getValue()), nullptr);
 tree.setProperty("schemaVersion", 1, nullptr);
 tree.setProperty("factoryPreset", presetIndex.load(), nullptr);
 if (auto xml = tree.createXml()) copyXmlToBinary(*xml, data);
}

void ClickProcessor::setStateInformation(const void* data, int size)
{
 if (!data || size <= 0 || size > 1024 * 1024) return;
 const auto xml = getXmlFromBinary(data, size);
 if (!xml || !xml->hasTagName(stateType)) return;
 auto tree = juce::ValueTree::fromXml(*xml);
 if (int(tree.getProperty("schemaVersion", 0)) != 1) return;

 // An APVTS listener cache may lag CLAP automation. Apply the restore to the
 // authoritative parameters even when the cache already has the saved value.
 for (auto child : tree)
  if (auto* parameter = state.getParameter(child.getProperty("id").toString()))
  {
   const auto setValue = child.hasProperty("value")
      ? parameter->convertTo0to1(float(child.getProperty("value")))
      : parameter->getDefaultValue();
   parameter->setValueNotifyingHost(setValue);
  }
 state.replaceState(tree);
 presetIndex.store(juce::jlimit(0, 7, int(tree.getProperty("factoryPreset", 0))));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ClickProcessor();}
