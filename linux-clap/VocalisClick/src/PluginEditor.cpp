// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "ClickGeometry.h"
#include <cmath>
using namespace juce;using namespace vocalis::visual;
namespace {float db(float v){return 20.f*std::log10(std::max(v,1.e-6f));}}
ClickEditor::ClickEditor(ClickProcessor& p):AudioProcessorEditor(p),processor(p),inputMeter(inputDb),outputMeter(outputDb){
 setLookAndFeel(&look);setOpaque(true);setResizable(true,true);setResizeLimits(820,428,1260,660);getConstrainer()->setFixedAspectRatio(840.0/440.0);setSize(840,440);addAndMakeVisible(surface);surface.setInterceptsMouseClicks(false,true);
 auto label=[&](Label& l,const String& text,int size,bool bold,Colour colour){l.setText(text,dontSendNotification);l.setFont(Theme::font(float(size),bold));l.setColour(Label::textColourId,colour);l.setJustificationType(Justification::centred);surface.addAndMakeVisible(l);};
 label(title,"VOCALIS / CLICK",19,true,Colours::white);label(subtitle,"CLICK & PLOSIVE REMOVAL",12,false,Colour(0xffd4dddf));title.setJustificationType(Justification::centredLeft);subtitle.setJustificationType(Justification::centredLeft);title.setName("headerTitle");subtitle.setName("headerSubtitle");
 label(historyLabel,"CLICK / PLOSIVE EVENT HISTORY - LAST 10 SECONDS",14,true,Theme::ink());label(inputLabel,"INPUT",14,true,Theme::ink());label(outputLabel,"OUTPUT",14,true,Theme::ink());label(clickReductionLabel,"CLICK REMOVED",12,true,Theme::ink());label(plosiveReductionLabel,"PLOSIVE REMOVED",12,true,Theme::ink());label(frequencyLabel,"PLOSIVE FREQ",12,true,Theme::ink());
 for(Component* c:std::initializer_list<Component*>{&previous,&next,&bypass,&clickMode,&plosiveMode,&monitorAudio,&monitorDiff,&presets,&frequency,&inputMeter,&outputMeter,&inputValue,&outputValue,&clickValue,&plosiveValue})surface.addAndMakeVisible(c);
 previous.setName("presetPrevious");next.setName("presetNext");bypass.setName("bypass");clickMode.setName("clickMode");plosiveMode.setName("plosiveMode");monitorAudio.setName("monitorAudio");monitorDiff.setName("monitorDiff");
 presets.setName("presetDisplay");frequencyLabel.setName("frequencyLabel");inputValue.setName("inputValue");outputValue.setName("outputValue");clickValue.setName("clickValue");plosiveValue.setName("plosiveValue");clickReductionLabel.setName("clickReductionLabel");plosiveReductionLabel.setName("plosiveReductionLabel");
 previous.onClick=[this]{presetStep(-1);};next.onClick=[this]{presetStep(1);};monitorAudio.onClick=[this]{selectMonitor(0);};monitorDiff.onClick=[this]{selectMonitor(1);};
 auto engine=[this](TextButton& b,const char* id,int panel){auto* parameter=processor.state.getParameter(id);auto attachment=std::make_unique<ParameterAttachment>(*parameter,[&b](float value){b.setToggleState(value>=.5f,dontSendNotification);});auto* bridge=attachment.get();engineAttachments.push_back(std::move(attachment));b.onClick=[this,bridge,parameter,panel]{setMode(panel);bridge->setValueAsCompleteGesture(parameter->getValue()>=.5f?0.f:1.f);};bridge->sendInitialUpdate();};
 engine(clickMode,vocalis::click::ids::clickEnable,0);engine(plosiveMode,vocalis::click::ids::plosiveEnable,1);
 bypass.setClickingTogglesState(true);buttonAttachments.push_back(std::make_unique<BA>(processor.state,vocalis::click::ids::bypass,bypass));
 auto init=[&](Slider& s,const char* id,const char* title,bool vertical){s.setName(id);s.setTitle(title);s.setTooltip(String(title)+": wheel, drag or double-click to type; Shift for fine adjustment.");s.setSliderStyle(vertical?Slider::LinearVertical:Slider::LinearHorizontal);s.setSliderSnapsToMousePosition(false);s.setMouseDragSensitivity(180);s.setVelocityModeParameters(.25,1,0.,true,ModifierKeys::shiftModifier);s.setTextBoxStyle(Slider::TextBoxBelow,false,88,25);s.setColour(Slider::textBoxTextColourId,Theme::ink());s.setColour(Slider::textBoxBackgroundColourId,Colour(0xffe5e8e6));s.setTextValueSuffix(vertical?" %":" Hz");s.setNumDecimalPlacesToDisplay(vertical?1:1);sliderAttachments.push_back(std::make_unique<SA>(processor.state,id,s));};
 init(clickA,vocalis::click::ids::threshold,"Click threshold",true);init(clickB,vocalis::click::ids::shape,"Click shape",true);init(plosiveA,vocalis::click::ids::sensitivity,"Plosive sensitivity",true);init(plosiveB,vocalis::click::ids::strength,"Plosive strength",true);init(frequency,vocalis::click::ids::frequencyLimit,"Frequency limit",false);frequency.prepareValueBox();
 for (auto* s : std::initializer_list<Slider*>{&clickA,&clickB,&plosiveA,&plosiveB,&frequency}) { s->textFromValueFunction = [](double value) { return String(value, 1); }; s->updateText(); }
 clickSlotA=std::make_unique<Slot>("THRESHOLD",clickA);clickSlotB=std::make_unique<Slot>("SHAPE",clickB);plosiveSlotA=std::make_unique<Slot>("SENSITIVITY",plosiveA);plosiveSlotB=std::make_unique<Slot>("STRENGTH",plosiveB);for(auto* s:{clickSlotA.get(),clickSlotB.get(),plosiveSlotA.get(),plosiveSlotB.get()})surface.addAndMakeVisible(*s);
 historyLabel.setName("historyLabel");inputLabel.setName("inputLabel");outputLabel.setName("outputLabel");inputMeter.setName("inputMeter");outputMeter.setName("outputMeter");inputMeter.setTitle("Input sample peak dBFS");outputMeter.setTitle("Output sample peak dBFS");clickValue.setTitle("Click removed signal RMS dBFS");plosiveValue.setTitle("Plosive removed signal RMS dBFS");setMode(0);resized();timerCallback();startTimerHz(20);
}
ClickEditor::~ClickEditor(){stopTimer();engineAttachments.clear();sliderAttachments.clear();buttonAttachments.clear();setLookAndFeel(nullptr);}
void ClickEditor::selectMonitor(int value){auto* q=processor.state.getParameter(vocalis::click::ids::monitor);q->beginChangeGesture();q->setValueNotifyingHost(q->convertTo0to1(float(value)));q->endChangeGesture();timerCallback();}
void ClickEditor::setMode(int m){mode=m;clickSlotA->setVisible(m==0);clickSlotB->setVisible(m==0);plosiveSlotA->setVisible(m==1);plosiveSlotB->setVisible(m==1);repaint();}
void ClickEditor::presetStep(int delta){processor.setCurrentProgram(jlimit(0,7,processor.getCurrentProgram()+delta));timerCallback();}
void ClickEditor::timerCallback(){
 const auto p = processor.parameters();
 const auto refresh = [](Slider& slider, double value) {
  if (slider.isMouseButtonDown(true)) return;
  for (auto* child : slider.getChildren())
   if (const auto* label = dynamic_cast<Label*>(child); label && label->isBeingEdited())
    return;
  slider.setValue(value, dontSendNotification);
 };
 refresh(clickA, p.threshold); refresh(clickB, p.shape);
 refresh(plosiveA, p.sensitivity); refresh(plosiveB, p.strength);
 refresh(frequency, p.frequencyLimit);
 clickMode.setToggleState(p.clickEnabled, dontSendNotification);
 plosiveMode.setToggleState(p.plosiveEnabled, dontSendNotification);
 bypass.setToggleState(p.bypass, dontSendNotification);
 presets.setText(processor.getPresetDisplayName());monitorAudio.setToggleState(!p.difference,dontSendNotification);monitorDiff.setToggleState(p.difference,dontSendNotification);bypass.setButtonText(p.bypass?"BYPASSED":"ACTIVE");float in=processor.telemetry.inputPeak[0].load(),out=processor.telemetry.outputPeak[0].load();inputDb.store(jmax(-60.f,db(in)));outputDb.store(jmax(-60.f,db(out)));inputValue.setText(String(db(in),1)+" dB");outputValue.setText(String(db(out),1)+" dB");float c=processor.telemetry.clickActivity.load(),v=processor.telemetry.plosiveReductionDb.load();clickValue.setText((c<1.e-7f?String("0.0"):String(db(c),1))+" dBFS RMS");plosiveValue.setText((v<=-119.f?String("0.0"):String(v,1))+" dBFS RMS");inputMeter.repaint();outputMeter.repaint();repaint();}
void ClickEditor::paint(Graphics& g){Material::paintFaceplate(g,getLocalBounds());g.addTransform(AffineTransform::scale(float(getWidth())/840,float(getHeight())/440));g.setColour(Theme::dark());g.fillRect(0,0,840,58);g.setColour(Colour(0xff50392d));g.fillRect(0,58,12,382);g.fillRect(828,58,12,382);
 g.setColour(Theme::ink().withAlpha(.65f));g.fillRoundedRectangle(float((mode==0?click_geometry::faderCentreA:click_geometry::faderCentreB)-25),107.f,50.f,2.f,1.f);
 g.setColour(Theme::ink());g.setFont(Theme::font(11));
 const String clickLegend="CLICK EVENT", plosiveLegend="PLOSIVE EVENT";
 const float clickWidth=GlyphArrangement::getStringWidth(g.getCurrentFont(),clickLegend), plosiveWidth=GlyphArrangement::getStringWidth(g.getCurrentFont(),plosiveLegend);
 const float legendWidth=8.f+clickWidth+24.f+8.f+plosiveWidth;
 const float legendLeft=click_geometry::historyCentre-legendWidth*.5f;
 g.drawText(clickLegend,Rectangle<float>(legendLeft+8,348,clickWidth+1,18),Justification::centredLeft);
 const float plosiveLeft=legendLeft+8+clickWidth+24;
 g.drawText(plosiveLegend,Rectangle<float>(plosiveLeft+8,348,plosiveWidth+1,18),Justification::centredLeft);
 g.setColour(Theme::accent());g.drawVerticalLine(roundToInt(legendLeft+1),351,362);g.fillEllipse(plosiveLeft,353,7,7);
 const Rectangle<float> graph(float(click_geometry::graphX),140,float(click_geometry::graphWidth),190);g.setColour(Colour(0xff354649));g.fillRoundedRectangle(graph,3);g.setColour(Colours::white.withAlpha(.12f));for(int i=0;i<=10;++i){float x=graph.getX()+graph.getWidth()*float(i)/10.f;g.drawVerticalLine(roundToInt(x),graph.getY(),graph.getBottom());}
 auto wr=processor.telemetry.writeIndex.load(std::memory_order_acquire);auto now=processor.telemetry.samplePosition.load(std::memory_order_acquire);double sr=std::max(8000.0,processor.getSampleRate());for(uint32_t k=0;k<std::min<uint32_t>(wr,vocalis::click::Telemetry::capacity);++k){auto slot=(wr-1-k)%vocalis::click::Telemetry::capacity;auto sample=processor.telemetry.eventSamples[slot].load(std::memory_order_relaxed);auto type=processor.telemetry.eventTypes[slot].load(std::memory_order_relaxed);float conf=processor.telemetry.eventConfidence[slot].load(std::memory_order_relaxed);double age=now>=sample?double(now-sample)/sr:0;if(age>10)continue;float x=graph.getRight()-float(age/10)*graph.getWidth(),y=graph.getY()+graph.getHeight()*(type==0?.34f:.70f);g.setColour((type==0?Colour(0xffff6472):Colour(0xff6de3f3)).withAlpha(.35f+.65f*conf));if(type==0)g.drawLine(x,y-5,x,y+5,2);else{Path d;d.addRectangle(-3,-3,6,6);g.fillPath(d,AffineTransform::rotation(MathConstants<float>::pi*.25f).translated(x,y));}}
 g.setColour(Theme::ink());g.setFont(Theme::font(10));for(int i=0;i<=10;++i){int x=roundToInt(graph.getX()+graph.getWidth()*i/10.f);g.drawText(String(10-i)+"s",x-13,330,26,16,Justification::centred);}
}
void ClickEditor::resized(){surface.setTransform({});surface.setBounds(0,0,840,440);surface.setTransform(AffineTransform::scale(float(getWidth())/840,float(getHeight())/440));
 title.setBounds(20,8,220,24);subtitle.setBounds(20,32,220,14);bypass.setBounds(734,14,86,32);const int brandRight=20+int(std::ceil(std::max(GlyphArrangement::getStringWidth(title.getFont(),title.getText()),GlyphArrangement::getStringWidth(subtitle.getFont(),subtitle.getText()))));const int navLeft=(brandRight+bypass.getX()-269)/2;previous.setBounds(navLeft,14,32,32);presets.setBounds(navLeft+32,14,205,32);next.setBounds(navLeft+237,14,32,32);
 using namespace click_geometry;
 const Rectangle<int> clickBounds(buttonLeft(faderCentreA),buttonY,buttonWidth,buttonHeight);
 const Rectangle<int> plosiveBounds(buttonLeft(faderCentreB),buttonY,buttonWidth,buttonHeight);
 const Rectangle<int> cleanBounds(buttonLeft(inputCentre),buttonY,buttonWidth,buttonHeight);
 const Rectangle<int> removedBounds(buttonLeft(outputCentre),buttonY,buttonWidth,buttonHeight);
 clickMode.setBounds(clickBounds);plosiveMode.setBounds(plosiveBounds);monitorAudio.setBounds(cleanBounds);monitorDiff.setBounds(removedBounds);
 for(auto* s:{clickSlotA.get(),plosiveSlotA.get()})if(s)s->setBounds(faderCentreA-51,headingY,102,277);
 for(auto* s:{clickSlotB.get(),plosiveSlotB.get()})if(s)s->setBounds(faderCentreB-51,headingY,102,277);
 historyLabel.setBounds(history,headingY,historyWidth,25);
 inputLabel.setBounds(input,headingY,meterWidth,25);outputLabel.setBounds(output,headingY,meterWidth,25);
 inputMeter.setBounds(inputCentre-35,132,70,232);outputMeter.setBounds(outputCentre-35,132,70,232);
 inputValue.setBounds(input,valueY,meterWidth,25);outputValue.setBounds(output,valueY,meterWidth,25);
 frequencyLabel.setBounds(history,376,110,20);clickReductionLabel.setBounds(history+122,376,110,20);plosiveReductionLabel.setBounds(history+244,376,110,20);
 frequency.setBounds(history,398,110,25);clickValue.setBounds(history+122,398,110,25);plosiveValue.setBounds(history+244,398,110,25);
}
AudioProcessorEditor* ClickProcessor::createEditor(){return new ClickEditor(*this);}
