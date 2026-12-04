// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"
#include <VocalisVisual.h>
#include <VocalisInteraction.h>
class ClickLook final : public vocalis::visual::Look {
public:
 juce::Slider::SliderLayout getSliderLayout(juce::Slider& s) override {
  if (s.getName() == "frequencyLimit") { auto r=s.getLocalBounds(); return {r,r}; }
  auto layout=vocalis::visual::Look::getSliderLayout(s);
  if(s.getSliderStyle()==juce::Slider::LinearVertical) layout.sliderBounds=layout.sliderBounds.reduced(0,16);
  return layout;
 }
 void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float p, float min, float max, juce::Slider::SliderStyle style, juce::Slider& s) override {
  if (s.getName() == "frequencyLimit") return;
  if(style==juce::Slider::LinearVertical) {
   const float centre=float(x)+float(w)*.5f;
   { juce::Graphics::ScopedSaveState state(g);g.excludeClipRegion(juce::Rectangle<int>(int(std::floor(centre+31)),0,s.getWidth(),s.getHeight()));vocalis::visual::Look::drawLinearSlider(g,x,y-8,w,h+16,p,min,max,style,s); }
   g.setFont(vocalis::visual::Theme::font(vocalis::visual::Theme::meterScale));g.setColour(vocalis::visual::Theme::ink().withAlpha(.8f));
   for(int i=0;i<=4;++i){float yy=float(y+h)-float(i)*float(h)/4.f;g.drawLine(centre+29,yy,centre+31,yy,1);auto value=s.getMinimum()+double(i)*(s.getMaximum()-s.getMinimum())/4.;g.drawText(juce::String(int(value)),juce::Rectangle<float>(centre+33,yy-8,18,16),juce::Justification::centredLeft);}
   return;
  }
  vocalis::visual::Look::drawLinearSlider(g,x,y,w,h,p,min,max,style,s);
 }
};
class ValueOnlySlider final : public vocalis::interaction::NumericSlider, private juce::Label::Listener {
public:
 void prepareValueBox(){ for(auto* c:getChildren()) if(auto* label=dynamic_cast<juce::Label*>(c)){valueLabel=label;label->setColour(juce::Label::textWhenEditingColourId,vocalis::visual::Theme::ink());label->setColour(juce::Label::backgroundWhenEditingColourId,juce::Colour(0xffe5e8e6));label->setInterceptsMouseClicks(false,false);label->addListener(this);break;} }
 void mouseDoubleClick(const juce::MouseEvent& e) override {if(valueLabel)valueLabel->setInterceptsMouseClicks(true,true);vocalis::interaction::NumericSlider::mouseDoubleClick(e);}
 ~ValueOnlySlider() override {if(valueLabel)valueLabel->removeListener(this);}
private:
 void labelTextChanged(juce::Label*) override {}
 void editorHidden(juce::Label*,juce::TextEditor&) override {if(valueLabel)valueLabel->setInterceptsMouseClicks(false,false);}
 juce::Label* valueLabel=nullptr;
};
// Click-local meter geometry keeps the shared meter appearance while reserving
// room above the rail so the 0 dB label can be centred on its actual level.
class ClickPeakMeter final : public juce::Component {
public:
 explicit ClickPeakMeter(std::atomic<float>& value):source(value){}
 void paint(juce::Graphics& g) override {
  auto r=juce::Rectangle<float>((float(getWidth())-16.f)*.5f,13.f,16.f,float(getHeight()-18));
  g.setColour(juce::Colour(0xff354649));g.fillRoundedRectangle(r,3);
  auto fill=r.reduced(3);fill=fill.removeFromBottom(fill.getHeight()*juce::jlimit(0.f,1.f,(source.load()+60.f)/60.f));g.setColour(juce::Colour(0xff75ad95));g.fillRoundedRectangle(fill,2);
  g.setFont(vocalis::visual::Theme::font(vocalis::visual::Theme::meterScale));g.setColour(vocalis::visual::Theme::ink().withAlpha(.85f));
  for(int db:{0,-12,-24,-48}){float y=r.getBottom()-(float(db)+60.f)/60.f*r.getHeight();g.drawText(juce::String(db),juce::Rectangle<float>(r.getX()-26,y-8,22,16),juce::Justification::centredRight);}
 }
private:
 std::atomic<float>& source;
};
class ClickEditor final:public juce::AudioProcessorEditor,private juce::Timer {
public:
 explicit ClickEditor(ClickProcessor&);~ClickEditor() override;
 void paint(juce::Graphics&) override;void resized() override;
 void setEditModeForCapture(int m){setMode(m);}
private:
 using Slider=vocalis::interaction::NumericSlider;using SA=juce::AudioProcessorValueTreeState::SliderAttachment;using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
 void timerCallback() override;void setMode(int);void presetStep(int);void selectMonitor(int);
 ClickProcessor& processor;ClickLook look;juce::Component surface;
 juce::Label title,subtitle,historyLabel,inputLabel,outputLabel,clickReductionLabel,plosiveReductionLabel,frequencyLabel;
 Slider clickA,clickB,plosiveA,plosiveB;ValueOnlySlider frequency;
 juce::TextButton previous{"<"},next{">"},bypass{"ACTIVE"},clickMode{"CLICK"},plosiveMode{"PLOSIVE"},monitorAudio{"CLEAN"},monitorDiff{"REMOVED"};
 vocalis::visual::PresetDisplay presets;
 std::unique_ptr<vocalis::visual::Slot> clickSlotA,clickSlotB,plosiveSlotA,plosiveSlotB;
 std::atomic<float> inputDb{-60},outputDb{-60};ClickPeakMeter inputMeter,outputMeter;
 vocalis::visual::ValueDisplay inputValue,outputValue,clickValue,plosiveValue;
 std::vector<std::unique_ptr<SA>> sliderAttachments;std::vector<std::unique_ptr<BA>> buttonAttachments;
 std::vector<std::unique_ptr<juce::ParameterAttachment>> engineAttachments;
 int mode=0;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClickEditor)
};
