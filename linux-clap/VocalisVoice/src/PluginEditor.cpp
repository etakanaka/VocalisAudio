/* Vocalis Voice compact candidate; Copyright (C) 2026 Enos Takanaka; AGPL-3.0-or-later. */
#include "PluginEditor.h"
extern "C" { __attribute__((visibility("default"))) extern const char vocalis_voice_gui_contract[] = "VOCALIS_VOICE_COMPACT_UI_V1"; }
using namespace juce;
using namespace vocalis::visual;
namespace {
Rectangle<int> paintedBounds(Component& component, Rectangle<int> region){
 auto image=component.createComponentSnapshot(component.getLocalBounds());region=region.getIntersection(image.getBounds());int left=image.getWidth(),right=-1,top=image.getHeight(),bottom=-1;
 for(int y=region.getY();y<region.getBottom();++y)for(int x=region.getX();x<region.getRight();++x)if(image.getPixelAt(x,y).getAlpha()>0){left=jmin(left,x);right=jmax(right,x);top=jmin(top,y);bottom=jmax(bottom,y);}
 return right<left?Rectangle<int>{}:Rectangle<int>{left,top,right-left+1,bottom-top+1};
}
}
VoiceEditor::VoiceEditor(VoiceProcessor& p):AudioProcessorEditor(p),processor(p) {
 setLookAndFeel(&look);setResizable(true,true);setResizeLimits(600,500,820,580);setSize(620,520);setOpaque(true);
 for(auto* c:{&toolbar,&controls,&meters}) addAndMakeVisible(c);
 title.setText("VOCALIS / VOICE",dontSendNotification);title.setFont(Theme::font(Theme::title,true));title.setColour(Label::textColourId,Colours::white);toolbar.addAndMakeVisible(title);subtitle.setText("VOCAL ENHANCEMENT",dontSendNotification);subtitle.setName("headerSubtitle");subtitle.setFont(Theme::font(12.0f));subtitle.setColour(Label::textColourId,Colour(0xffd4dddf));subtitle.setJustificationType(Justification::centredLeft);toolbar.addAndMakeVisible(subtitle);
 for(auto* c:std::initializer_list<Component*>{&previous,&preset,&next,&bypass}) toolbar.addAndMakeVisible(c);
 previous.setTitle("Previous preset");next.setTitle("Next preset");previous.onClick=[this]{processor.setCurrentProgram((processor.getCurrentProgram()+processor.getNumPrograms()-1)%processor.getNumPrograms());timerCallback();};next.onClick=[this]{processor.setCurrentProgram((processor.getCurrentProgram()+1)%processor.getNumPrograms());timerCallback();};
 const char* names[]{"INPUT","INTENSITY","DELAY","DOUBLER","REVERB","OUTPUT"};int ids[]{0,1,3,5,7,8};Slider* ss[]{&input,&intensity,&delay,&doubler,&reverb,&output};
 for(int i=0;i<6;++i){auto& s=*ss[i];auto* param=processor.state.getParameter(voiceparams::ids[ids[i]]);s.setColour(Slider::textBoxTextColourId,Theme::ink());s.setColour(Slider::textBoxBackgroundColourId,Colour(0xffe5e8e6));s.setName(voiceparams::ids[ids[i]]);s.setTitle(param->getName(80));s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s.setVelocityModeParameters(.25,1,0.,true,ModifierKeys::shiftModifier);s.setTextBoxStyle(Slider::TextBoxBelow,false,Theme::readoutWidth,25);s.setTextValueSuffix(i==1?" %":" dB");s.setNumDecimalPlacesToDisplay(1);s.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));s.setWantsKeyboardFocus(true);s.setTooltip(String(names[i])+": drag; Shift for fine adjustment; double-click to reset");slots[i]=std::make_unique<RotarySlot>(names[i],s,i==1,i==1?RotarySizing::hero:0);(i==1?meters:controls).addAndMakeVisible(*slots[i]);sliders.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,voiceparams::ids[ids[i]],s));}
 Button* bs[]{&delayOn,&doublerOn,&reverbOn,&bypass};int bi[]{2,4,6,9};for(int i=0;i<4;++i){bs[i]->setName(voiceparams::ids[bi[i]]);bs[i]->setClickingTogglesState(true);bs[i]->setWantsKeyboardFocus(true);buttons.push_back(std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,voiceparams::ids[bi[i]],*bs[i]));if(i<3)footer.addAndMakeVisible(*bs[i]);}
 inputValue.setInterceptsMouseClicks(true,false);outputValue.setInterceptsMouseClicks(true,false);grValue.setInterceptsMouseClicks(true,false);inputValue.setTitle("Input signal level");inputValue.setDescription("RMS dBFS — decibels relative to digital full scale");outputValue.setTitle("Output signal level");outputValue.setDescription("RMS dBFS — decibels relative to digital full scale");grValue.setTitle("Gain reduction");grValue.setDescription("Gain attenuation in dB");inputValue.setName("input-meter-value");outputValue.setName("output-meter-value");grValue.setName("gr-meter-value");footer.addAndMakeVisible(grIndicator);

 inMeterL.setName("track-input");outMeterL.setName("track-output");reduction.setName("track-gr");inputColumn.setName("lower-input");slots[1]->setName("lower-intensity");footer.setName("lower-effects");reductionColumn.setName("lower-gr");outputColumn.setName("lower-output");for(auto* c:{&inputColumn,&reductionColumn,&outputColumn,&footer})meters.addAndMakeVisible(*c);inputColumn.addAndMakeVisible(inMeterL);outputColumn.addAndMakeVisible(outMeterL);reductionColumn.addAndMakeVisible(reduction);inputColumn.addAndMakeVisible(inputValue);outputColumn.addAndMakeVisible(outputValue);clipStatus.setFont(Theme::font(Theme::meterScale,true));clipStatus.setColour(Label::textColourId,Colour(0xffa54235));clipStatus.setJustificationType(Justification::centred);outputColumn.addAndMakeVisible(clipStatus);reductionColumn.addAndMakeVisible(grValue);resized();startTimerHz(30);timerCallback();
}
VoiceEditor::~VoiceEditor(){stopTimer();setLookAndFeel(nullptr);}
void VoiceEditor::paint(Graphics& g){Material::paintFaceplate(g,getLocalBounds());g.setColour(Colour(0xff50392d));g.fillRect(0,HeaderGeometry::height,12,getHeight()-HeaderGeometry::height);g.fillRect(getWidth()-12,HeaderGeometry::height,12,getHeight()-HeaderGeometry::height);g.setColour(Theme::dark());g.fillRect(0,0,getWidth(),HeaderGeometry::height);}
void VoiceEditor::resized(){if(!slots[1])return;auto r=getLocalBounds().reduced(20,8);toolbar.setBounds(r.removeFromTop(44));r.removeFromTop(12);controls.setBounds(r.removeFromTop(186));r.removeFromTop(8);meters.setBounds(r);
 FlexBox head;head.alignItems=FlexBox::AlignItems::center;head.items.add(FlexItem(title).withFlex(1).withMinWidth(150).withHeight(32));head.items.add(FlexItem(previous).withWidth(32).withHeight(32));head.items.add(FlexItem(preset).withWidth(170).withHeight(32));head.items.add(FlexItem(next).withWidth(32).withHeight(32));head.items.add(FlexItem(bypass).withWidth(86).withHeight(32).withMargin({0,0,0,8}));head.performLayout(toolbar.getLocalBounds().toFloat());auto titleArea=title.getBounds();title.setBounds(titleArea.withY(0).withHeight(24));subtitle.setBounds(titleArea.withY(24).withHeight(14));
 FlexBox row;for(int i:{0,2,3,4,5})row.items.add(FlexItem(*slots[size_t(i)]).withFlex(1).withMinWidth(108));row.performLayout(controls.getLocalBounds().toFloat());
 // Anchor outer meter bar centres to the corresponding upper-knob centres.
 Component* columns[]{&inputColumn,slots[1].get(),&footer,&reductionColumn,&outputColumn};
 const int h=meters.getHeight();const int left=slots[0]->getBounds().getCentreX(),right=slots[5]->getBounds().getCentreX();const float span=float(right-left);
 const int centers[]{left,roundToInt(left+span*.27f),roundToInt(left+span*.62f),roundToInt(left+span*.82f),right};const int widths[]{90,170,95,80,90};
 const int heroHeight=RotarySizing::labelHeight+RotarySizing::hero+2*RotarySizing::inset+RotarySizing::readoutHeight;
 for(int i=0;i<5;++i){columns[i]->setBounds(centers[i]-widths[i]/2,0,widths[i],h);columns[i]->getProperties().set("envelopeLeft",0);columns[i]->getProperties().set("envelopeRight",widths[i]);}
 FlexBox effects;effects.flexDirection=FlexBox::Direction::column;effects.justifyContent=FlexBox::JustifyContent::center;for(Component* b:std::initializer_list<Component*>{&grIndicator,&delayOn,&doublerOn,&reverbOn})effects.items.add(FlexItem(*b).withHeight(34).withMargin({3,3,3,3}));
 auto in=inputColumn.getLocalBounds();in.removeFromTop(24);inputValue.setBounds(in.removeFromBottom(25).withSizeKeepingCentre(76,25));in.reduce(0,3);inMeterL.setBounds(in);auto out=outputColumn.getLocalBounds();clipStatus.setBounds(out.removeFromTop(24));outputValue.setBounds(out.removeFromBottom(25).withSizeKeepingCentre(76,25));out.reduce(0,3);outMeterL.setBounds(out);auto gr=reductionColumn.getLocalBounds();gr.removeFromTop(24);grValue.setBounds(gr.removeFromBottom(25).withSizeKeepingCentre(66,25));reduction.setBounds(gr);
 // Anchor the actual heading ink to the signal-meter track top; keep the value at the meter baseline.
 auto& hero=*slots[1];auto& label=hero.name;auto labelImage=label.createComponentSnapshot(label.getLocalBounds());int inkTop=labelImage.getHeight(),inkBottom=-1;
 for(int yy=0;yy<labelImage.getHeight();++yy)for(int xx=0;xx<labelImage.getWidth();++xx)if(labelImage.getPixelAt(xx,yy).getAlpha()>0){inkTop=jmin(inkTop,yy);inkBottom=jmax(inkBottom,yy);}
 if(inkBottom<inkTop){inkTop=0;inkBottom=label.getHeight()-1;}
 auto meterArea=inMeterL.getLocalBounds().toFloat().reduced(3);auto meterTrack=meterArea.withSizeKeepingCentre(16,meterArea.getHeight()-4).toNearestInt();int trackTop=meters.getLocalArea(&inMeterL,meterTrack).getY();
 int labelY=trackTop-inkTop;label.setTopLeftPosition(label.getX(),labelY);int inkEnd=labelY+inkBottom+1;int valueTop=meters.getLocalArea(&inputValue,inputValue.getLocalBounds()).getY();
 int dialCentre=roundToInt((float(inkEnd)+float(valueTop))*.5f);int sliderAreaHeight=2*(valueTop-dialCentre);int sliderTop=valueTop-sliderAreaHeight;
 intensity.setBounds(0,sliderTop,hero.getWidth(),sliderAreaHeight+RotarySizing::readoutHeight);
 auto effectsArea=footer.getLocalBounds().withY(dialCentre-heroHeight/2).withHeight(heroHeight);effects.performLayout(effectsArea.toFloat());
 // Centre the stack between the painted dial (including ticks) and the complete GR footprint.
 // Measured only during layout; changing live values never moves controls.
 auto dialPaint=meters.getLocalArea(&intensity,paintedBounds(intensity,intensity.getLookAndFeel().getSliderLayout(intensity).sliderBounds));
 auto stackPaint=meters.getLocalArea(&footer,paintedBounds(footer,footer.getLocalBounds()));
 auto grPaint=meters.getLocalArea(&reductionColumn,paintedBounds(reductionColumn,reductionColumn.getLocalBounds()));
 int available=grPaint.getX()-dialPaint.getRight()-stackPaint.getWidth();jassert(available>=0);
 if(available>=0){int desired=dialPaint.getRight()+roundToInt(float(available)*.5f);footer.setTopLeftPosition(footer.getX()+desired-stackPaint.getX(),footer.getY());}

}
void VoiceEditor::timerCallback(){
 for (auto* slider : {&input, &intensity, &delay, &doubler, &reverb, &output})
  vocalis::claprt::refresh(*slider, vocalis::claprt::read(*processor.state.getParameter(slider->getName())));
 for (auto* button : {&delayOn, &doublerOn, &reverbOn, &bypass})
  button->setToggleState(vocalis::claprt::read(*processor.state.getParameter(button->getName())) > .5f, dontSendNotification);
 auto& m=processor.meters;auto db=[](float f){return Decibels::gainToDecibels(f,-60.f);};inL.store(db(jmax(m.inputRms[0].load(),m.inputRms[1].load())));outL.store(db(jmax(m.outputRms[0].load(),m.outputRms[1].load())));inLP.store(db(jmax(m.inputPeak[0].load(),m.inputPeak[1].load())));outLP.store(db(jmax(m.outputPeak[0].load(),m.outputPeak[1].load())));inMeterL.repaint();outMeterL.repaint();reduction.repaint();inputValue.setText(String(inL.load(),1)+" dB");outputValue.setText(String(outL.load(),1)+" dB");grValue.setText(String(m.gr.load(),1)+" dB");grValue.setTooltip("Gain attenuation in dB");inputValue.setTooltip("Input RMS dBFS — decibels relative to digital full scale; sensitivity: "+String(m.sensitivity.load()==0?"LOW":m.sensitivity.load()==1?"GOOD":m.sensitivity.load()==2?"STRONG":"HIGH"));outputValue.setTooltip(m.clip.load()?"Output RMS dBFS — decibels relative to digital full scale; clip detected":"Output RMS dBFS — decibels relative to digital full scale");clipStatus.setText(m.clip.load()?"CLIP":"",dontSendNotification);bypass.setButtonText(bypass.getToggleState()?"BYPASSED":"ACTIVE");preset.setText(processor.matchesCurrentPreset()?processor.getProgramName(processor.getCurrentProgram()):"Custom");}
AudioProcessorEditor* VoiceProcessor::createEditor(){return new VoiceEditor(*this);}
