// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"
#include <Components/VocalisPresetNavigator.h>
#include <VocalisVisual.h>
#include <VocalisInteraction.h>

class HumLook final : public vocalis::visual::Look {
public:
 juce::Slider::SliderLayout getSliderLayout(juce::Slider& s) override {
  if (!s.isRotary()) return Look::getSliderLayout(s);
  auto r=s.getLocalBounds(); auto box=r.removeFromBottom(25).withSizeKeepingCentre(84,25);
  return {r,box};
 }
};
class HumChoiceSelector final : public juce::Component {
 class Arrow final : public juce::TextButton { public: Arrow(const juce::String& s,HumChoiceSelector& o):TextButton(s),owner(o){} void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override {owner.mouseWheelMove(e,w);} private: HumChoiceSelector& owner; };
public:
 HumChoiceSelector(juce::RangedAudioParameter& p,juce::StringArray labels):choices(std::move(labels)),previous("<",*this),next(">",*this){
  setName(p.paramID);previous.setName(p.paramID+"Previous");next.setName(p.paramID+"Next");value.setName(p.paramID+"Value");addAndMakeVisible(previous);addAndMakeVisible(value);addAndMakeVisible(next);
  previous.onClick=[this]{step(-1);};next.onClick=[this]{step(1);};attachment=std::make_unique<juce::ParameterAttachment>(p,[this](float v){refresh(v);});attachment->sendInitialUpdate();
 }
 void resized() override {auto r=getLocalBounds();previous.setBounds(r.removeFromLeft(32));next.setBounds(r.removeFromRight(32));value.setBounds(r);}
 void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override {if(!isEnabled()||e.mods.isAnyMouseButtonDown())return;int n=wheel.consume(w.deltaY*(w.isReversed?-1.f:1.f));if(n)step(n);}
 void step(int d){int n=choices.size();if(!n)return;int target=((selected+d)%n+n)%n;if(target!=selected)attachment->setValueAsCompleteGesture(float(target));}
 void refresh(float v){selected=juce::jlimit(0,choices.size()-1,juce::roundToInt(v));value.setText(choices[selected]);}
 const juce::String& getText()const{return value.getText();}
private: juce::StringArray choices;int selected=0;vocalis::interaction::WheelSteps wheel;Arrow previous,next;vocalis::visual::PresetDisplay value;std::unique_ptr<juce::ParameterAttachment> attachment;
};
class HumHarmonicSlider final : public vocalis::interaction::NumericSlider, private juce::Label::Listener {
public:
 ~HumHarmonicSlider() override { if(label) label->removeListener(this); }
 void prepareValueEditor(){for(auto* child:getChildren())if(auto* l=dynamic_cast<juce::Label*>(child)){label=l;l->addListener(this);break;}}
 bool userIsEditing() const noexcept {return isMouseButtonDown() || wheelEditing || textCommit;}
 void finishValueChange() noexcept {textCommit=false;}
 void mouseWheelMove(const juce::MouseEvent& event,const juce::MouseWheelDetails& wheel) override {wheelEditing=true;vocalis::interaction::NumericSlider::mouseWheelMove(event,wheel);wheelEditing=false;}
 double getValueFromText(const juce::String& text) override {
  const auto parsed=vocalis::interaction::NumericSlider::getValueFromText(text);
  const auto committed=juce::jlimit(getMinimum(),getMaximum(),snapValue(parsed,notDragging));
  if(textTransaction)textCommit=std::abs(committed-getValue())>1.e-8;
  return parsed;
 }
private:
 void labelTextChanged(juce::Label*) override {}
 void editorShown(juce::Label*,juce::TextEditor&) override {textTransaction=true; textCommit=false; ++textGeneration;}
 void editorHidden(juce::Label*,juce::TextEditor&) override {
  const auto generation=textGeneration; juce::Component::SafePointer<HumHarmonicSlider> self(this);
  juce::MessageManager::callAsync([self,generation]{if(self && self->textGeneration==generation){self->textTransaction=false;self->textCommit=false;}});
 }
 juce::Component::SafePointer<juce::Label> label;bool wheelEditing=false,textTransaction=false,textCommit=false; unsigned textGeneration=0;
};
class HumEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit HumEditor(HumProcessor&); ~HumEditor() override;
 void paint(juce::Graphics&) override; void resized() override;
 void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override;
private:
 using Slider=vocalis::interaction::NumericSlider;
 using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
 using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
 void timerCallback() override; void setFrequency(float); void setHarmonic(int,float);
 float graphX(float) const; float graphY(float) const; void drawGraph(juce::Graphics&);
 HumProcessor& processor; HumLook look; juce::Component surface;
 juce::Label title, subtitle;
 juce::TextButton previous{"<"},next{">"},bypass{"ACTIVE"},fifty{"50 Hz"},sixty{"60 Hz"},scan{"SCAN"},highPass{"HIGH PASS"};
 vocalis::visual::PresetDisplay presets;
 Slider frequency,amount,q,hpCutoff,output; std::array<HumHarmonicSlider,8> harmonics;
 HumChoiceSelector linkMode,hpSlope,monitor;
 std::vector<std::unique_ptr<SA>> sliders; std::vector<std::unique_ptr<BA>> buttons;
 std::array<double,8> lastHarmonicValues{}; bool applyingHarmonicLinks=false;
 bool graphDragging=false; int draggedHarmonic=-1;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HumEditor)
};
