// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"
#include <VocalisVisual.h>
#include <VocalisInteraction.h>
class ClipHardwareLook final : public vocalis::visual::Look {
public:
 ClipHardwareLook(){setColour(juce::Label::textWhenEditingColourId,vocalis::visual::Theme::ink());setColour(juce::Label::backgroundWhenEditingColourId,juce::Colour(0xffe5e8e6));setColour(juce::TextEditor::textColourId,vocalis::visual::Theme::ink());setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xffe5e8e6));}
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
class ClipPeakMeter final : public juce::Component {
public:
 explicit ClipPeakMeter(std::atomic<float>& value):source(value){}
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

// Discrete choice uses the same buttons and read-only value renderer as the preset navigator.
class ClipQualitySelector final : public juce::Component {
 class Arrow final : public juce::TextButton {
 public:
  Arrow(const juce::String& text,ClipQualitySelector& owner):juce::TextButton(text),parent(owner){}
  void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override {parent.mouseWheelMove(e,w);}
 private: ClipQualitySelector& parent;
 };
public:
 explicit ClipQualitySelector(juce::RangedAudioParameter& parameter):parameter(parameter),choices(parameter.getAllValueStrings()),previous("<",*this),next(">",*this){
  setName("quality");previous.setName("qualityPrevious");next.setName("qualityNext");value.setName("qualityValue");
  addAndMakeVisible(previous);addAndMakeVisible(value);addAndMakeVisible(next);
  previous.onClick=[this]{step(-1);};next.onClick=[this]{step(1);};
  refresh();
 }
 void refresh(){selected=juce::jlimit(0,choices.size()-1,juce::roundToInt(parameter.convertFrom0to1(parameter.getValue())));value.setText(choices[selected]);}
 void resized() override {auto r=getLocalBounds();previous.setBounds(r.removeFromLeft(32));next.setBounds(r.removeFromRight(32));value.setBounds(r);}
 void mouseWheelMove(const juce::MouseEvent& e,const juce::MouseWheelDetails& w) override {
  if(!isEnabled()||e.mods.isAnyMouseButtonDown())return;int count=wheel.consume(w.deltaY*(w.isReversed?-1.f:1.f));if(count)step(count);
 }
 const juce::String& getText()const{return value.getText();}
private:
 void step(int delta){refresh();const int n=choices.size();if(!n)return;const int target=((selected+delta)%n+n)%n;if(target!=selected){parameter.beginChangeGesture();parameter.setValueNotifyingHost(parameter.convertTo0to1(float(target)));parameter.endChangeGesture();refresh();}}
 juce::RangedAudioParameter& parameter;juce::StringArray choices;int selected=0;vocalis::interaction::WheelSteps wheel;Arrow previous,next;vocalis::visual::PresetDisplay value;
};
// UI-only mirrors: processor/APVTS parameters remain the single source of truth.
// Reading them on the editor timer avoids posting JUCE GUI messages from the
// audio thread; user-originated writes still use normal parameter gestures.
class ClipSliderBinding final : private juce::Slider::Listener {
public:
 ClipSliderBinding(juce::RangedAudioParameter& p,juce::Slider& s):parameter(p),slider(s){
  auto range=p.getNormalisableRange();slider.setNormalisableRange(juce::NormalisableRange<double>(range.start,range.end,range.interval,range.skew,range.symmetricSkew));
  slider.textFromValueFunction=[&p](double v){return p.getText(p.convertTo0to1(float(v)),0);};
  slider.valueFromTextFunction=[&p](const juce::String& text){return double(p.convertFrom0to1(p.getValueForText(text)));};
  slider.setDoubleClickReturnValue(true,p.convertFrom0to1(p.getDefaultValue()));refresh();slider.addListener(this);
 }
 ~ClipSliderBinding() override {slider.removeListener(this);}
 void refresh(){if(slider.isMouseButtonDown(true))return;for(auto* child:slider.getChildren())if(auto* label=dynamic_cast<juce::Label*>(child);label&&label->isBeingEdited())return;slider.setValue(parameter.convertFrom0to1(parameter.getValue()),juce::dontSendNotification);}
private:
 void sliderValueChanged(juce::Slider*) override {auto value=parameter.convertTo0to1(float(slider.getValue()));if(!juce::approximatelyEqual(parameter.getValue(),value))parameter.setValueNotifyingHost(value);}
 void sliderDragStarted(juce::Slider*) override {parameter.beginChangeGesture();}
 void sliderDragEnded(juce::Slider*) override {parameter.endChangeGesture();}
 juce::RangedAudioParameter& parameter;juce::Slider& slider;
};
class ClipButtonBinding final : private juce::Button::Listener {
public:
 ClipButtonBinding(juce::RangedAudioParameter& p,juce::Button& b):parameter(p),button(b){refresh();button.addListener(this);}
 ~ClipButtonBinding() override {button.removeListener(this);}
 void refresh(){button.setToggleState(parameter.getValue()>=.5f,juce::dontSendNotification);}
private:
 void buttonClicked(juce::Button*) override {const float v=button.getToggleState()?1.f:0.f;if(!juce::approximatelyEqual(parameter.getValue(),v)){parameter.beginChangeGesture();parameter.setValueNotifyingHost(v);parameter.endChangeGesture();}}
 juce::RangedAudioParameter& parameter;juce::Button& button;
};
class ClipHistogram final : public juce::Component {
public:
 explicit ClipHistogram(VocalisClipProcessor& p):processor(p){setName("histogram");}
 void paint(juce::Graphics&) override;
 void mouseDown(const juce::MouseEvent&) override;
 void mouseDrag(const juce::MouseEvent&) override;
 void mouseUp(const juce::MouseEvent&) override;
 ~ClipHistogram() override {if(dragged)dragged->endChangeGesture();}
private:
 VocalisClipProcessor& processor;juce::RangedAudioParameter* dragged=nullptr;
};
// Keep the pointer's normal and fine movements relative to the last event.
// JUCE's absolute drag otherwise reuses the mouse-down position after Shift is
// released, causing the distance travelled in fine mode to be applied again.
class ClipRotarySlider final : public vocalis::interaction::NumericSlider {
public:
 void mouseDown(const juce::MouseEvent& e) override {
  dragging=isEnabled()&&e.mods.isLeftButtonDown();lastPosition=e.position;dragProportion=valueToProportionOfLength(getValue());
  vocalis::interaction::NumericSlider::mouseDown(e);
 }
 void mouseDrag(const juce::MouseEvent& e) override {
  if(!isEnabled()||!dragging)return;
  const auto distance=(e.position.x-lastPosition.x)+(lastPosition.y-e.position.y);
  lastPosition=e.position;
  const double sensitivity=e.mods.isShiftDown()?0.01:1.0;
  dragProportion=juce::jlimit(0.0,1.0,dragProportion+double(distance)*sensitivity/180.0);
  setValue(proportionOfLengthToValue(dragProportion),juce::sendNotificationSync);
 }
 void mouseUp(const juce::MouseEvent& e) override {dragging=false;vocalis::interaction::NumericSlider::mouseUp(e);}
private:
 juce::Point<float> lastPosition;double dragProportion=0.0;bool dragging=false;
};
class VocalisClipEditor final : public juce::AudioProcessorEditor,private juce::Timer {
public:
 explicit VocalisClipEditor(VocalisClipProcessor&);~VocalisClipEditor() override;
 void paint(juce::Graphics&) override;void resized() override;void refreshUi(){timerCallback();}
private:
 using Slider=ClipRotarySlider;
 using SA=ClipSliderBinding;
 using BA=ClipButtonBinding;
 void timerCallback() override;void stepPreset(int);
 VocalisClipProcessor& processor;ClipHardwareLook look;juce::Component surface;
 juce::Label title,subtitle,histogramTitle,inputLabel,outputLabel,statusLabel,qualityLabel;
 juce::TextButton previous{"<"},next{">"},bypass{"ACTIVE"},link{"LINK"},detect{"DETECT"},revert{"REVERT"};
 ClipQualitySelector quality;vocalis::visual::PresetDisplay presets;
 Slider positive,negative,makeup;
 std::unique_ptr<vocalis::visual::Slot> posSlot,negSlot,gainSlot;
 ClipHistogram histogram;std::atomic<float> inDb{-60},outDb{-60};ClipPeakMeter inputMeter,outputMeter;
 vocalis::visual::ValueDisplay inputValue,outputValue;
 std::unique_ptr<SA> posAttachment,negAttachment,gainAttachment;
 std::unique_ptr<BA> linkAttachment,bypassAttachment;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalisClipEditor)
};
