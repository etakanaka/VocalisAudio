#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ClickGeometry.h"
#include <VocalisVisual.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <iostream>
using namespace juce;
Component* find(Component& c,const String& name){if(c.getName()==name)return &c;for(auto* x:c.getChildren())if(auto* q=find(*x,name))return q;return nullptr;}
int main(int argc,char**argv){if(argc!=2)return 2;ScopedJuceInitialiser_GUI gui;ClickProcessor p;p.prepareToPlay(48000,512);auto set=[&](const char* id,float value){auto* q=p.state.getParameter(id);q->setValueNotifyingHost(q->convertTo0to1(value));};set(vocalis::click::ids::threshold,62);set(vocalis::click::ids::clickEnable,1);set(vocalis::click::ids::plosiveEnable,1);set(vocalis::click::ids::sensitivity,90);set(vocalis::click::ids::strength,55);
 {
  ClickProcessor fresh;
  std::unique_ptr<AudioProcessorEditor> view(fresh.createEditor());
  auto* display = find(*view, "presetDisplay");
  if (!display || display->getTitle() != "Preset: Custom") return 16;
  for (int index = 0; index < fresh.getNumPrograms(); ++index) {
   fresh.setCurrentProgram(index);
   Thread::sleep(65);
   Timer::callPendingTimersSynchronously();
   if (display->getTitle() != "Preset: " + fresh.getProgramName(index)) return 17;
  }
  MemoryBlock presetState;
  fresh.getStateInformation(presetState);
  auto* threshold = fresh.state.getParameter(vocalis::click::ids::threshold);
  threshold->setValueNotifyingHost(threshold->convertTo0to1(17.f));
  Thread::sleep(65);
  Timer::callPendingTimersSynchronously();
  if (display->getTitle() != "Preset: Custom") return 18;
  view.reset();
  fresh.setStateInformation(presetState.getData(), int(presetState.getSize()));
  view.reset(fresh.createEditor());
  if (find(*view, "presetDisplay")->getTitle() != "Preset: Clicks + Plosives") return 19;
  std::cout << "Preset display reflects startup, recall, parameter edits and restored state\n";
 }
 AudioBuffer<float> fixture(1,48000);for(int i=0;i<fixture.getNumSamples();++i){double t=double(i)/48000;double env=(t>.45&&t<.72)?std::sin(MathConstants<double>::pi*(t-.45)/.27):0;fixture.setSample(0,i,float(.025*std::sin(MathConstants<double>::twoPi*210*t)+env*.48*std::sin(MathConstants<double>::twoPi*72*t)));}fixture.addSample(0,12000,.9f);MidiBuffer midi;p.processBlock(fixture,midi);bool c=false,pl=false;for(uint32_t i=0;i<std::min<uint32_t>(p.telemetry.writeIndex.load(),vocalis::click::Telemetry::capacity);++i){c|=p.telemetry.eventTypes[i].load()==0;pl|=p.telemetry.eventTypes[i].load()==1;}if(!c||!pl)return 6;std::cout<<"REAL EVENTS click="<<c<<" plosive="<<pl<<"\n";
 std::unique_ptr<AudioProcessorEditor> editor(p.createEditor());if(editor->getWidth()!=840||editor->getHeight()!=440)return 7;for(auto n:{"headerTitle","headerSubtitle","presetPrevious","presetNext","bypass","clickMode","plosiveMode","monitorAudio","monitorDiff","threshold","shape","sensitivity","strength","frequencyLimit"})if(!find(*editor,n)){std::cerr<<"missing "<<n<<"\n";return 8;}

 auto* click=dynamic_cast<Button*>(find(*editor,"clickMode")); auto* plosive=dynamic_cast<Button*>(find(*editor,"plosiveMode"));
 auto* audio=dynamic_cast<Button*>(find(*editor,"monitorAudio")); auto* diff=dynamic_cast<Button*>(find(*editor,"monitorDiff"));
 if(!click||!plosive||!audio||!diff||find(*editor,"clickEnable")||find(*editor,"plosiveEnable"))return 13;
 auto value=[&](const char* id){return p.state.getRawParameterValue(id)->load();};
 auto press=[&](Button* b){static_cast<Component*>(b)->handleCommandMessage(0x2f3f4f99);};
 auto check=[&](bool cond,const char* why){if(!cond){std::cerr<<why<<"\n";std::exit(14);}};
 check(GlyphArrangement::getStringWidth(vocalis::visual::Theme::font(vocalis::visual::Theme::meterScale),"100")<=18.f,"scale glyph fits gutter");
 auto uniform=[&]{using namespace click_geometry;auto a=click->getBounds(),b=plosive->getBounds(),c=audio->getBounds(),d=diff->getBounds();
  check(a.getWidth()==buttonWidth&&b.getWidth()==buttonWidth&&c.getWidth()==buttonWidth&&d.getWidth()==buttonWidth&&a.getHeight()==buttonHeight&&b.getHeight()==buttonHeight&&c.getHeight()==buttonHeight&&d.getHeight()==buttonHeight,"uniform button size");
  check(a.getCentreX()==faderCentreA&&b.getCentreX()==faderCentreB&&c.getCentreX()==inputCentre&&d.getCentreX()==outputCentre,"button-to-region centre alignment");
  check(a.getY()==buttonY&&a.getY()==b.getY()&&a.getY()==c.getY()&&a.getY()==d.getY()&&a.getX()>=faceLeft&&d.getRight()<=faceRight&&b.getX()-a.getRight()>=8&&d.getX()-c.getRight()>=8&&c.getX()-b.getRight()>=8,"button safe gaps and faceplate containment");
  check(GlyphArrangement::getStringWidth(vocalis::visual::Theme::font(vocalis::visual::Theme::toolbar,true),"REMOVED")<=buttonWidth-6,"longest label fits");
 };uniform();
 using namespace click_geometry;
 check(regionB-(regionA+faderWidth)==faderGap && history-(regionB+faderWidth)==faderGap && input-(history+historyWidth)==gutter && output-(input+meterWidth)==gutter,"four common painted-footprint gutters");
 check(faderCentreA-44==regionA && faderCentreA+51==regionA+faderWidth && faderCentreB-44==regionB && faderCentreB+51==regionB+faderWidth,"fader painted envelope");
 check(graphX-13==history && graphX+graphWidth+13==history+historyWidth,"timeline label footprint");
 check(std::abs(historyCentre-(regionB+faderWidth+input)/2)<=1,"history centred between processing and meters");
 check(inputCentre-input==40 && outputCentre-output==40 && output+meterWidth<=faceRight-margin,"meter envelopes and edge margin");
 auto* hist=dynamic_cast<Label*>(find(*editor,"historyLabel"));
 if(hist)std::cout<<"TITLE width="<<GlyphArrangement::getStringWidth(hist->getFont(),hist->getText())<<" available="<<historyWidth<<"\n";
 check(hist && hist->getBounds().getCentreX()==historyCentre && GlyphArrangement::getStringWidth(hist->getFont(),hist->getText())<=historyWidth,"history title footprint");
 for(auto entry:{std::pair<const char*,int>{"input",inputCentre},{"output",outputCentre}}){
  auto* label=find(*editor,String(entry.first)+"Label");auto* meter=find(*editor,String(entry.first)+"Meter");auto* valueBox=find(*editor,String(entry.first)+"Value");
  check(label&&meter&&valueBox&&label->getBounds().getCentreX()==entry.second&&meter->getBounds().getCentreX()==entry.second&&valueBox->getBounds().getCentreX()==entry.second,"meter heading rail and value centre");
 }
 auto* frequency=dynamic_cast<Slider*>(find(*editor,"frequencyLimit"));check(frequency&&frequency->isVisible(),"frequency visible in click panel");auto fr=frequency->getBounds();check(fr.getY()==398 && fr.getX()==click_geometry::history && fr.getWidth()==110 && fr.getHeight()==25,"frequency lower row");check(audio->getButtonText()=="CLEAN" && diff->getButtonText()=="REMOVED","monitor captions");
 check(std::abs(frequency->getValueFromText("175.5 Hz")-175.5)<.01&&frequency->getValueFromText("nan")==frequency->getValue()&&frequency->getValueFromText("inf")==frequency->getValue()&&frequency->getValueFromText("abc")==frequency->getValue(),"finite input validation");
 check(click->getToggleState() && plosive->getToggleState(),"initial engine colours");
 press(click);check(value("clickEnable")<.5f && value("plosiveEnable")>.5f && find(*editor,"THRESHOLD-slot")->isVisible(),"click off / panel");
 press(plosive);check(value("clickEnable")<.5f && value("plosiveEnable")<.5f && find(*editor,"SENSITIVITY-slot")->isVisible(),"both off / plosive panel");
 check(frequency->isVisible(),"frequency visible in plosive panel");frequency->setValue(170,sendNotificationSync);check(std::abs(value("frequencyLimit")-170)<.11f&&value("clickEnable")<.5f&&value("plosiveEnable")<.5f&&value("monitor")<.5f&&find(*editor,"SENSITIVITY-slot")->isVisible(),"frequency independent of engines and panel");
 press(click);check(value("clickEnable")>.5f && value("plosiveEnable")<.5f,"independent click on");
 press(plosive);check(value("clickEnable")>.5f && value("plosiveEnable")>.5f,"both on");
 press(diff);check(value("monitor")>.5f && value("clickEnable")>.5f && value("plosiveEnable")>.5f,"difference isolated");
 press(diff);check(value("monitor")>.5f,"repeated difference");press(audio);check(value("monitor")<.5f,"audio monitor");
 set("clickEnable",0);set("plosiveEnable",0);check(!click->getToggleState()&&!plosive->getToggleState()&&find(*editor,"SENSITIVITY-slot")->isVisible(),"external refresh must preserve edit panel");
 MemoryBlock saved; p.getStateInformation(saved);set("clickEnable",1);set("plosiveEnable",1);p.setStateInformation(saved.getData(),int(saved.getSize()));check(value("clickEnable")<.5f&&value("plosiveEnable")<.5f&&!click->getToggleState()&&!plosive->getToggleState(),"state restore refresh");
 set("clickEnable",1);set("plosiveEnable",1);
 editor->setSize(840,440);
 auto* input=find(*editor,"inputValue");auto* output=find(*editor,"outputValue");auto* first=dynamic_cast<Slider*>(find(*editor,"sensitivity"));auto* second=dynamic_cast<Slider*>(find(*editor,"strength"));
 auto textbox=[&](Slider* s){return editor->getLocalArea(s,s->getLookAndFeel().getSliderLayout(*s).textBoxBounds);};auto f1=textbox(first),f2=textbox(second),mi=editor->getLocalArea(input,input->getLocalBounds()),mo=editor->getLocalArea(output,output->getLocalBounds());
 check(std::abs(f1.getCentreY()-mi.getCentreY())<=1&&f1.getCentreY()==f2.getCentreY()&&mi.getCentreY()==mo.getCentreY(),"fader/meter baseline");
 auto* cv=find(*editor,"clickValue");auto* pv=find(*editor,"plosiveValue");auto cr=editor->getLocalArea(cv,cv->getLocalBounds()),pr=editor->getLocalArea(pv,pv->getLocalBounds());check(cr.getY()==pr.getY()&&std::abs((fr.getX()+pr.getRight())/2-click_geometry::historyCentre)<=1&&!cr.intersects(pr),"centred restoration readouts");
 check(fr.getY()==cr.getY() && !fr.intersects(cr) && !cr.intersects(pr) && find(*editor,"frequencyLabel")->getY()==find(*editor,"clickReductionLabel")->getY() && find(*editor,"clickReductionLabel")->getY()==find(*editor,"plosiveReductionLabel")->getY(),"three-field layout");
 auto prev=find(*editor,"presetPrevious")->getBounds(),next=find(*editor,"presetNext")->getBounds(),active=find(*editor,"bypass")->getBounds();auto* heading=dynamic_cast<Label*>(find(*editor,"headerTitle"));auto* sub=dynamic_cast<Label*>(find(*editor,"headerSubtitle"));int right=20+int(std::ceil(std::max(GlyphArrangement::getStringWidth(heading->getFont(),heading->getText()),GlyphArrangement::getStringWidth(sub->getFont(),sub->getText()))));check(std::abs((prev.getX()-right)-(active.getX()-next.getRight()))<=1,"header gaps");std::cout<<"GEOMETRY brandRight="<<right<<" navigation="<<prev.getX()<<".."<<next.getRight()<<" faders="<<f1.toString()<<","<<f2.toString()<<" meterValues="<<mi.toString()<<","<<mo.toString()<<" restoration="<<cr.toString()<<","<<pr.toString()<<"\n";
 for(int w:{820,840,900,1260}){editor->setSize(w,w==820?428:(w==900?470:w*440/840));uniform();for(auto n:{"headerTitle","headerSubtitle","presetPrevious","presetNext","bypass","clickMode","plosiveMode","monitorAudio","monitorDiff"}){auto* x=find(*editor,n);if(!editor->getLocalBounds().contains(editor->getLocalArea(x,x->getLocalBounds())))return 9;}auto a=click->getBounds(),b=plosive->getBounds(),c=audio->getBounds(),d=diff->getBounds();check(!a.intersects(b)&&!b.intersects(c)&&!c.intersects(d),"top row geometry");auto image=editor->createComponentSnapshot(editor->getLocalBounds());auto f=File(argv[1]).getChildFile("click-"+String(w)+".png");f.getParentDirectory().createDirectory();f.deleteFile();FileOutputStream out(f);if(!PNGImageFormat().writeImageToStream(image,out))return 10;}
 auto* e=dynamic_cast<ClickEditor*>(editor.get());
 editor->setSize(840,440);e->setEditModeForCapture(0);auto clickPanel=editor->createComponentSnapshot(editor->getLocalBounds());e->setEditModeForCapture(1);auto plosivePanel=editor->createComponentSnapshot(editor->getLocalBounds());
 check(clickPanel.getPixelAt(faderCentreA,107)!=plosivePanel.getPixelAt(faderCentreA,107)&&clickPanel.getPixelAt(faderCentreB,107)!=plosivePanel.getPixelAt(faderCentreB,107),"underline follows region-centred button");
 for(int width:{820,840,900,1260}){editor->setSize(width,width==820?428:(width==900?470:width*440/840));for(int panel:{0,1}){e->setEditModeForCapture(panel);uniform();auto* one=dynamic_cast<Slider*>(find(*editor,panel==0?"threshold":"sensitivity"));auto* two=dynamic_cast<Slider*>(find(*editor,panel==0?"shape":"strength"));for(auto* slider:{one,two}){auto layout=slider->getLookAndFeel().getSliderLayout(*slider);auto track=layout.sliderBounds;auto* slot=dynamic_cast<vocalis::visual::Slot*>(slider->getParentComponent());check(slot&&std::abs(slot->name.getBounds().getCentreX()-track.getCentreX())<=1&&std::abs(layout.textBoxBounds.getCentreX()-track.getCentreX())<=1,"heading, rail and readout centres");check(track.getCentreX()+51<=slider->getWidth(),"scale gutter contained");check(track.getY()>=16&&track.getBottom()+15<=layout.textBoxBounds.getY(),"handle/shadow clearance");for(int pct:{0,25,50,75,100}){slider->setValue(pct,sendNotificationSync);float actual=slider->getPositionOfValue(pct);float expected=track.getBottom()-track.getHeight()*float(pct)/100.f;check(std::abs(actual-expected)<.02f,"rail, scale and handle centre mapping");}}}}
 editor->setSize(840,440);for(int panel:{0,1}){e->setEditModeForCapture(panel);uniform();auto* one=dynamic_cast<Slider*>(find(*editor,panel==0?"threshold":"sensitivity"));auto* two=dynamic_cast<Slider*>(find(*editor,panel==0?"shape":"strength"));for(int pct:{0,25,50,75,100}){one->setValue(pct,sendNotificationSync);two->setValue(pct,sendNotificationSync);auto im=editor->createComponentSnapshot(editor->getLocalBounds());auto file=File(argv[1]).getChildFile(String(panel==0?"click-endpoint-":"plosive-endpoint-")+String(pct)+".png");file.deleteFile();FileOutputStream out(file);if(!PNGImageFormat().writeImageToStream(im,out))return 15;}auto layout=one->getLookAndFeel().getSliderLayout(*one);std::cout<<"FADER "<<(panel==0?"click":"plosive")<<" component="<<editor->getLocalArea(one,one->getLocalBounds()).toString()<<" trackLocal="<<layout.sliderBounds.toString()<<" valueLocal="<<layout.textBoxBounds.toString()<<" centres="<<one->getPositionOfValue(100)<<","<<one->getPositionOfValue(0)<<"\n";}
 e->setEditModeForCapture(1);if(!find(*editor,"frequencyLimit")->isVisible()||find(*editor,"THRESHOLD-slot")->isVisible()||!find(*editor,"SENSITIVITY-slot")->isVisible())return 11;editor->setSize(840,440);auto image=editor->createComponentSnapshot(editor->getLocalBounds());auto f=File(argv[1]).getChildFile("click-plosive.png");f.deleteFile();FileOutputStream out(f);if(!PNGImageFormat().writeImageToStream(image,out))return 12;std::cout<<"Compact editor geometry and mode visibility passed\n";return 0;}
