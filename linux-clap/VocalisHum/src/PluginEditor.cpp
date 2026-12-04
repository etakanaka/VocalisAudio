// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "HumGeometry.h"
#include <cmath>
using namespace juce; using namespace vocalis::visual;
namespace {
constexpr int W=960,H=640; const auto graph=hum_geometry::graph;
void text(Graphics& g,String s,Rectangle<int> r,int size=12,bool bold=true){g.setColour(Theme::ink());g.setFont(Theme::font(float(size),bold));g.drawText(s,r,Justification::centred,false);}
}
HumEditor::HumEditor(HumProcessor& p):AudioProcessorEditor(p),processor(p),linkMode(*p.state.getParameter(vocalis::hum::ids::linkMode),{"LINKED","ODD/EVEN","UNLINKED"}),hpSlope(*p.state.getParameter(vocalis::hum::ids::highPassSlope),{"12 dB/oct","24 dB/oct"}),monitor(*p.state.getParameter(vocalis::hum::ids::monitor),{"CLEAN","REMOVED"}){
 setLookAndFeel(&look);setOpaque(true);setResizable(true,true);setResizeLimits(920,613,1440,960);getConstrainer()->setFixedAspectRatio(1.5);setSize(W,H);addAndMakeVisible(surface);surface.setInterceptsMouseClicks(false,true);
 auto header=[&](Label& l,String s,float size,bool bold){l.setText(s,dontSendNotification);l.setFont(Theme::font(size,bold));l.setColour(Label::textColourId,Colours::white);l.setJustificationType(Justification::centredLeft);surface.addAndMakeVisible(l);};header(title,"VOCALIS / HUM",19,true);header(subtitle,"HUM & RUMBLE REMOVAL",12,false);
 for(Component* c:std::initializer_list<Component*>{&previous,&next,&bypass,&fifty,&sixty,&scan,&highPass,&presets,&linkMode,&hpSlope,&monitor})surface.addAndMakeVisible(c);
 previous.setName("presetPrevious");next.setName("presetNext");bypass.setName("BYPASS");fifty.setName("select50Hz");sixty.setName("select60Hz");scan.setName("scan");highPass.setName("highPass");
 auto init=[&](Slider& s,const char* id,String suffix,int precision){surface.addAndMakeVisible(s);s.setName(id);s.setTitle(id);s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s.setSliderSnapsToMousePosition(false);s.setMouseDragSensitivity(180);s.setVelocityModeParameters(.25,1,0.,true,ModifierKeys::shiftModifier);s.setTextBoxStyle(Slider::TextBoxBelow,false,84,25);s.setTextValueSuffix(suffix);s.setNumDecimalPlacesToDisplay(precision);s.getProperties().set("vocalisRotaryDiameter",56);sliders.push_back(std::make_unique<SA>(processor.state,id,s));s.textFromValueFunction=[suffix,precision](double v){return String(v,precision);};s.updateText();};
 init(frequency,vocalis::hum::ids::frequency," Hz",1);init(amount,vocalis::hum::ids::amount,"%",1);init(q,vocalis::hum::ids::q,"",1);init(hpCutoff,vocalis::hum::ids::highPassCutoff," Hz",1);init(output,vocalis::hum::ids::outputGain," dB",2);
 for(int i=0;i<8;++i){init(harmonics[size_t(i)],vocalis::hum::ids::harmonic[size_t(i)]," dB",1);harmonics[size_t(i)].prepareValueEditor();}
 highPass.setClickingTogglesState(true);bypass.setClickingTogglesState(true);buttons.push_back(std::make_unique<BA>(processor.state,vocalis::hum::ids::highPass,highPass));buttons.push_back(std::make_unique<BA>(processor.state,vocalis::hum::ids::bypass,bypass));
 previous.onClick=[this]{processor.setCurrentProgram((processor.getCurrentProgram()+8)%9);timerCallback();};next.onClick=[this]{processor.setCurrentProgram((processor.getCurrentProgram()+1)%9);timerCallback();};fifty.onClick=[this]{setFrequency(50);};sixty.onClick=[this]{setFrequency(60);};scan.onClick=[this]{if(processor.scanStatus.load()==vocalis::hum::ScanStatus::scanning)processor.cancelScan();else processor.requestScan();};
 for(int i=0;i<8;++i){lastHarmonicValues[size_t(i)]=harmonics[size_t(i)].getValue();harmonics[size_t(i)].onValueChange=[this,i]{
  auto& slider=harmonics[size_t(i)];const double value=slider.getValue();const double delta=value-lastHarmonicValues[size_t(i)];lastHarmonicValues[size_t(i)]=value;
  const bool userEdit=slider.userIsEditing();slider.finishValueChange();
  if(applyingHarmonicLinks||!userEdit||std::abs(delta)<1.e-8)return;
  const int mode=int(processor.getHumParameters().linkMode);
  applyingHarmonicLinks=true;
  for(int j=0;j<8;++j){if(j==i||!(mode==0||(mode==1&&j%2==i%2)))continue;auto* parameter=processor.state.getParameter(vocalis::hum::ids::harmonic[size_t(j)]);const float current=vocalis::claprt::read(*parameter);parameter->beginChangeGesture();parameter->setValueNotifyingHost(parameter->convertTo0to1(juce::jlimit(0.f,60.f,current+float(delta))));parameter->endChangeGesture();}
  applyingHarmonicLinks=false;
 };}
 resized();timerCallback();startTimerHz(20);
}
HumEditor::~HumEditor(){stopTimer();buttons.clear();sliders.clear();setLookAndFeel(nullptr);}
void HumEditor::resized(){surface.setTransform({});surface.setBounds(0,0,W,H);surface.setTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));title.setBounds(20,8,220,24);subtitle.setBounds(20,32,230,14);previous.setBounds(344,14,32,32);presets.setBounds(376,14,205,32);next.setBounds(581,14,32,32);bypass.setBounds(854,14,86,32);
 frequency.setBounds(370,92,100,105);amount.setBounds(482,92,100,105);q.setBounds(594,92,100,105);hpCutoff.setBounds(58,316,100,105);output.setBounds(806,92,100,105);
 fifty.setBounds(108,96,68,30);sixty.setBounds(180,96,68,30);scan.setBounds(hum_geometry::scanButton);highPass.setBounds(hum_geometry::highPass);hpSlope.setBounds(27,446,160,30);linkMode.setBounds(hum_geometry::linkSelector);monitor.setBounds(hum_geometry::monitorSelector);
 for(int i=0;i<8;++i)harmonics[size_t(i)].setBounds(33+i*112,520,100,105);
}
float HumEditor::graphX(float hz)const{return graph.getX()+std::log(std::clamp(hz,20.f,1000.f)/20.f)/std::log(50.f)*graph.getWidth();}
float HumEditor::graphY(float db)const{return graph.getY()+(6.f-std::clamp(db,-60.f,6.f))/66.f*graph.getHeight();}
void HumEditor::drawGraph(Graphics& g){g.setColour(Colour(0xff354649));g.fillRoundedRectangle(graph,3);g.setFont(Theme::font(10));for(float v:{0.f,-12.f,-24.f,-36.f,-48.f,-60.f}){float y=graphY(v);g.setColour(Colours::white.withAlpha(.13f));g.drawHorizontalLine(roundToInt(y),graph.getX(),graph.getRight());g.setColour(Theme::ink());g.drawText(String(int(v)),int(graph.getX())-36,int(y-8),32,16,Justification::centredRight);}for(float hz:{20.f,50.f,100.f,200.f,500.f,1000.f}){float x=graphX(hz);g.setColour(Colours::white.withAlpha(.12f));g.drawVerticalLine(roundToInt(x),graph.getY(),graph.getBottom());g.setColour(Theme::ink());g.drawText(String(int(hz)),int(x-25),472,50,15,Justification::centred);}
 auto p=processor.getHumParameters();Path curve;for(int i=0;i<=400;++i){float n=float(i)/400, hz=20*std::pow(50.f,n);auto x=graph.getX()+graph.getWidth()*n,y=graphY(float(vocalis::hum::HumEngine::responseDb(hz,processor.getProcessingSampleRate(),p)));if(i==0)curve.startNewSubPath(x,y);else curve.lineTo(x,y);}g.setColour(Colour(0xff79c8c0));g.strokePath(curve,PathStrokeType(2));auto depths=vocalis::hum::HumEngine::effectiveAttenuation(p);for(int i=0;i<8;++i){float hz=p.frequency*float(i+1);if(hz<20||hz>1000)continue;float x=graphX(hz),y=graphY(-depths[size_t(i)]);g.setColour(Colour(0xffa9e4df));g.fillEllipse(x-5,y-5,10,10);}}
void HumEditor::paint(Graphics& g){Material::paintFaceplate(g,getLocalBounds());g.addTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));g.setColour(Theme::dark());g.fillRect(0,0,W,58);g.setColour(Colour(0xff50392d));g.fillRect(0,58,12,H-58);g.fillRect(W-12,58,12,H-58);
 text(g,"FREQUENCY",hum_geometry::primaryHeading);text(g,"AMOUNT",{482,70,100,20});text(g,"Q",{594,70,100,20});text(g,"OUTPUT GAIN",{806,70,100,20});text(g,"DETECTION",hum_geometry::detectionHeading);text(g,"LINK MODE",hum_geometry::linkLabel);text(g,"MONITOR",hum_geometry::monitorLabel);text(g,"HIGH-PASS FILTER",{24,242,168,20});text(g,"CUTOFF",{58,299,100,16});text(g,"SLOPE",{27,425,160,20});text(g,"RESPONSE / HARMONIC MARKERS",hum_geometry::graphTitle,14);for(int i=0;i<8;++i)text(g,"H"+String(i+1),{33+i*112,500,100,20});drawGraph(g);
 auto st=processor.scanStatus.load();String status=st==vocalis::hum::ScanStatus::scanning?"SCANNING":st==vocalis::hum::ScanStatus::detected?"DETECTED "+String(processor.scanFrequency.load(),2)+" Hz":st==vocalis::hum::ScanStatus::lowConfidence?"LOW CONFIDENCE":st==vocalis::hum::ScanStatus::noHum?"NO HUM FOUND":"";if(status.isNotEmpty() && st!=vocalis::hum::ScanStatus::scanning)text(g,status,hum_geometry::scanStatus,11);
 for(int i=0;i<2;++i){float v=i?processor.meters.outputPeak[0].load():processor.meters.inputPeak[0].load();float db=20*std::log10(std::max(v,1.e-6f));int x=824+i*65;text(g,i?"OUTPUT":"INPUT",{x-30,234,60,20});g.setColour(Colour(0xff354649));g.fillRoundedRectangle(float(x-8),260,16,205,3);g.setColour(Colour(0xff75ad95));float h=199*jlimit(0.f,1.f,(db+60)/60);g.fillRoundedRectangle(float(x-5),462-h,10,h,2);text(g,String(db,1)+" dB",{x-32,469,64,20},11,false);}}
void HumEditor::timerCallback(){
 const auto values = processor.getHumParameters();
 vocalis::claprt::refresh(frequency, values.frequency);
 vocalis::claprt::refresh(amount, values.amount);
 vocalis::claprt::refresh(q, values.q);
 vocalis::claprt::refresh(hpCutoff, values.highPassCutoff);
 vocalis::claprt::refresh(output, values.outputGainDb);
 for (size_t i = 0; i < harmonics.size(); ++i)
  if (vocalis::claprt::refresh(harmonics[i], values.attenuation[i]))
   lastHarmonicValues[i] = harmonics[i].getValue();
 linkMode.refresh(float(values.linkMode));
 hpSlope.refresh(float(values.highPassSlope));
 monitor.refresh(float(values.monitorMode));
 highPass.setToggleState(values.highPassEnabled, dontSendNotification);
 bypass.setToggleState(values.bypass, dontSendNotification);
 presets.setText(processor.getPresetDisplayName());bypass.setButtonText(values.bypass?"BYPASSED":"ACTIVE");scan.setButtonText(processor.scanStatus.load()==vocalis::hum::ScanStatus::scanning?"CANCEL":"SCAN");scan.setToggleState(true,dontSendNotification);highPass.setButtonText(highPass.getToggleState()?"ON":"OFF");repaint();}
void HumEditor::setFrequency(float v){auto* p=processor.state.getParameter(vocalis::hum::ids::frequency);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();}
void HumEditor::setHarmonic(int index,float value){if(index<0||index>=8)return;auto p=processor.getHumParameters();int mode=int(processor.getHumParameters().linkMode);float delta=std::clamp(value,0.f,60.f)-p.attenuation[size_t(index)];for(int i=0;i<8;++i)if(mode==0||(mode==1&&i%2==index%2)||i==index){auto* a=processor.state.getParameter(vocalis::hum::ids::harmonic[size_t(i)]);a->beginChangeGesture();a->setValueNotifyingHost(a->convertTo0to1(std::clamp(p.attenuation[size_t(i)]+delta,0.f,60.f)));a->endChangeGesture();}}
void HumEditor::mouseDown(const MouseEvent& e){auto pt=e.getEventRelativeTo(this).position;float x=pt.x*W/getWidth(),y=pt.y*H/getHeight();if(!graph.contains(x,y))return;auto p=processor.getHumParameters();auto d=vocalis::hum::HumEngine::effectiveAttenuation(p);for(int i=0;i<8;++i)if(std::abs(x-graphX(p.frequency*float(i+1)))<12&&std::abs(y-graphY(-d[size_t(i)]))<15){draggedHarmonic=i;graphDragging=true;mouseDrag(e);return;}}
void HumEditor::mouseDrag(const MouseEvent& e){if(!graphDragging)return;float y=e.getEventRelativeTo(this).position.y*H/getHeight();float db=std::clamp(6.f-(y-graph.getY())/graph.getHeight()*66.f,-60.f,0.f);float amountValue=processor.getHumParameters().amount;setHarmonic(draggedHarmonic,amountValue>.01f?-db*100.f/amountValue:0.f);}
void HumEditor::mouseUp(const MouseEvent&){graphDragging=false;draggedHarmonic=-1;}
