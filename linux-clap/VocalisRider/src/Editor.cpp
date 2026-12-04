// Original Vocalis visual candidate. AGPL-3.0-or-later.
#include "Plugin.h"
#include "CsvExportPath.h"
#include "VocalisVisual.h"
extern "C" { __attribute__((visibility("default"))) extern const char vocalis_rider_gui_contract[] = "VOCALIS_RIDER_COMPACT_UI_V1"; __attribute__((visibility("default"))) extern const char vocalis_rider_output_meter_contract[] = "VOCALIS_RIDER_OUTPUT_METER_V1"; }
using namespace juce;using namespace vocalis::visual;
namespace {
class Range final:public Component {Vocalis& p;int selected=1;float dragValue=0,previousY=0;bool dragging=false;const char* id()const{return selected?"rangeMax":"rangeMin";}float y(float v)const{return 15+(12-v)/24.f*float(getHeight()-57);}float change(float v){v=selected?jlimit(jmax(-11.f,p.value("rangeMin")),12.f,v):jlimit(-12.f,jmin(11.f,p.value("rangeMax")),v);p.set(id(),v);repaint();return v;}public:
 explicit Range(Vocalis& v):p(v){setName("range");setWantsKeyboardFocus(true);setTitle("Range minimum and maximum");setDescription("Drag either handle; Shift for fine adjustment; arrows select and adjust; double-click resets.");}
 ~Range() override{if(dragging)p.state.getParameter(id())->endChangeGesture();}
 void paint(Graphics& g) override{auto r=getLocalBounds().toFloat();float cx=r.getCentreX();g.setColour(Colour(0xff6a797a));g.fillRoundedRectangle({cx-4,15,8,r.getHeight()-57},4);for(int h:{0,1}){auto cy=y(p.value(h?"rangeMax":"rangeMin"));auto cap=Rectangle<float>(cx-22,cy-10,44,20);g.setGradientFill(ColourGradient(Colour(0xfff7f8f5),cap.getTopLeft(),Colour(0xffa6b1b0),cap.getBottomLeft(),false));g.fillRoundedRectangle(cap,4);g.setColour(Theme::ink());g.drawRoundedRectangle(cap,4,1);g.drawHorizontalLine(int(cy),cap.getX()+8,cap.getRight()-8);}g.setColour(Theme::ink());g.setFont(Theme::font(Theme::value));g.drawText(String(p.value("rangeMin"),1)+" / "+String(p.value("rangeMax"),1)+" dB",r.removeFromBottom(28),Justification::centred);}
 void mouseDown(const MouseEvent& e) override{selected=std::abs(e.position.y-y(p.value("rangeMax")))<std::abs(e.position.y-y(p.value("rangeMin")))?1:0;previousY=e.position.y;dragValue=p.value(id());dragging=true;p.state.getParameter(id())->beginChangeGesture();}
 void mouseDrag(const MouseEvent& e) override{
  if(!dragging)return;
  const float movement=(previousY-e.position.y)*24.f/float(getHeight()-57);
  previousY=e.position.y;
  dragValue=change(dragValue+movement*(e.mods.isShiftDown()?.1f:1.f));
 }
 void mouseUp(const MouseEvent&) override{if(dragging)p.state.getParameter(id())->endChangeGesture();dragging=false;}
 void mouseDoubleClick(const MouseEvent&) override{for(auto v:{std::pair{"rangeMin",-6.f},std::pair{"rangeMax",6.f}}){auto* param=p.state.getParameter(v.first);bool same=dragging&&String(id())==v.first;if(!same)param->beginChangeGesture();p.set(v.first,v.second);if(!same)param->endChangeGesture();}repaint();}
 bool keyPressed(const KeyPress& k) override{if(k==KeyPress::leftKey||k==KeyPress::rightKey){selected=k==KeyPress::rightKey;return true;}if(k==KeyPress::upKey||k==KeyPress::downKey){auto* param=p.state.getParameter(id());param->beginChangeGesture();change(p.value(id())+(k==KeyPress::upKey?1.f:-1.f)*(k.getModifiers().isShiftDown()?.1f:1.f));param->endChangeGesture();return true;}return false;}
};
class InputMeter final : public Meter, public SettableTooltipClient { public: InputMeter(std::atomic<float>& rms,std::atomic<float>* peak):Meter(rms,peak){setTooltip("Final output RMS dBFS after riding and Output trim; white line: output peak dBFS. Target controls the input RMS riding level.");} };
class Editor final:public AudioProcessorEditor,private Timer {Vocalis& p;Look look;Slider target,spill,vocal,music,idle,rider,output;Range range;InputMeter input;Meter musicMeter;std::array<std::unique_ptr<Slot>,10> slots;std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> attachments;TextButton slow{"SLOW"},fast{"FAST"},off{"OFF"},write{"WRITE"},read{"READ"},bypass{"BYPASS"},prev{"<"},next{">"},exportCsv{"EXPORT CSV"},clear{"CLEAR"},about{"ABOUT"};PresetDisplay presets;Label title,subtitle,activity;std::unique_ptr<FileChooser> chooser;
 void setParam(const char* id,float v){auto* param=p.state.getParameter(id);param->beginChangeGesture();p.set(id,v);param->endChangeGesture();}
 void slider(Slider& s,const char* id,const char* label,bool rotary){s.setLookAndFeel(&look);s.setColour(Slider::textBoxTextColourId,Theme::ink());s.setColour(Slider::textBoxBackgroundColourId,Colour(0xffe5e8e6));s.setName(id);s.setTitle(label);s.setTooltip(String(label)+": drag to adjust; Shift for fine adjustment, arrow keys for steps, double-click to restore default.");s.setSliderStyle(rotary?Slider::RotaryHorizontalVerticalDrag:Slider::LinearVertical);s.setVelocityModeParameters(0.25,1,0.0,true,ModifierKeys::shiftModifier);s.setTextBoxStyle(Slider::TextBoxBelow,false,Theme::readoutWidth,25);s.setTextValueSuffix(" dB");s.setNumDecimalPlacesToDisplay(1);s.setWantsKeyboardFocus(true);auto* param=p.state.getParameter(id);s.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));attachments.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,id,s));}
 void slot(int i,String text,Component& c){slots[size_t(i)]=std::make_unique<Slot>(text,c);addAndMakeVisible(*slots[size_t(i)]);}
 void timerCallback()override{
 for (auto* slider : {&target, &spill, &vocal, &music, &idle, &output})
  vocalis::claprt::refresh(*slider, vocalis::claprt::read(*p.state.getParameter(slider->getName())));
 bool reading=p.value("automation")==2;rider.setEnabled(false);rider.setValue(p.meterGain.load(),dontSendNotification);for(auto a:{std::pair{&slow,p.value("attack")==0},std::pair{&fast,p.value("attack")==1},std::pair{&off,p.value("automation")==0},std::pair{&write,p.value("automation")==1},std::pair{&read,reading},std::pair{&bypass,p.value("bypass")>.5f}})a.first->setToggleState(a.second,dontSendNotification);presets.setText(p.getProgramName(p.getCurrentProgram()));activity.setText(p.dropped.load()>0?"CAPTURE FULL":p.activity.load()?"STATUS: RIDING":"STATUS: IDLE",dontSendNotification);bypass.setButtonText(p.value("bypass")>.5f?"BYPASSED":"ACTIVE");input.repaint();musicMeter.repaint();range.repaint();}
 public:explicit Editor(Vocalis& v):AudioProcessorEditor(v),p(v),range(v),input(v.meterOutput,&v.meterOutputPeak),musicMeter(v.meterMusic){setLookAndFeel(&look);setOpaque(true);
 slider(target,"target","Target",true);slider(spill,"spill","Spill",true);slider(vocal,"vocal","Vocal sensitivity",true);slider(music,"music","Music sensitivity",true);slider(idle,"idle","Idle",false);slider(rider,"rider","Rider",false);slider(output,"output","Output",false);rider.setTooltip("Automatic riding gain display");rider.setDescription("Read-only display of the automatic riding gain");
 slot(0,"TARGET",target);slot(1,"SPILL",spill);slot(2,"VOCAL",vocal);slot(3,"MUSIC",music);slot(4,"RANGE",range);slot(5,"IDLE",idle);slot(6,"RIDER",rider);slot(7,"OUTPUT",output);slot(8,"INPUT",input);slot(9,"SIDECHAIN",musicMeter);input.setName("inputMeter");input.setTitle("Output level, RMS dBFS");input.setDescription("Final output RMS in dBFS after riding and Output trim; white line indicates output peak dBFS. Output trim and gain limits may shift output from Target.");musicMeter.setName("musicMeter");
 title.setText("VOCALIS / RIDER",dontSendNotification);title.setFont(Theme::font(Theme::title,true));title.setColour(Label::textColourId,Colours::white);subtitle.setText("AUTOMATIC LEVEL BALANCING",dontSendNotification);subtitle.setName("headerSubtitle");subtitle.setFont(Theme::font(12.0f));subtitle.setColour(Label::textColourId,Colour(0xffd4dddf));subtitle.setJustificationType(Justification::centredLeft);activity.setFont(Theme::font(Theme::toolbar,true));activity.setColour(Label::textColourId,Colour(0xffb8c8c8));for(Component* c:std::initializer_list<Component*>{&title,&subtitle,&activity,&slow,&fast,&off,&write,&read,&bypass,&prev,&next,&exportCsv,&clear,&about,&presets})addAndMakeVisible(c);
 prev.setName("presetPrevious");next.setName("presetNext");prev.onClick=[this]{p.setCurrentProgram((p.getCurrentProgram()+p.getNumPrograms()-1)%p.getNumPrograms());};next.onClick=[this]{p.setCurrentProgram((p.getCurrentProgram()+1)%p.getNumPrograms());};
 slow.setName("attackSlow");fast.setName("attackFast");off.setName("automationOff");write.setName("automationWrite");read.setName("automationRead");bypass.setName("bypass");clear.setName("clearCapture");exportCsv.setName("exportCapture");about.setName("about");
 slow.onClick=[this]{setParam("attack",0);};fast.onClick=[this]{setParam("attack",1);};off.onClick=[this]{setParam("automation",0);};write.onClick=[this]{setParam("automation",1);};read.onClick=[this]{setParam("automation",2);};bypass.onClick=[this]{setParam("bypass",p.value("bypass")>.5f?0:1);};clear.onClick=[this]{p.clearCapture();};exportCsv.onClick=[this]{chooser=std::make_unique<FileChooser>("Export Rider automation",File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("Vocalis-rider.csv"),"*.csv");chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles|FileBrowserComponent::warnAboutOverwriting,[safe=Component::SafePointer<Editor>(this)](const FileChooser& c){if(!safe||c.getResult()==File())return;auto selected=c.getResult();auto output=vocalis::normaliseCsvExportPath(selected);auto write=[safe,output]{if(safe&&!safe->p.exportCsv(output))AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Export failed","Could not write the selected file.");};if(output!=selected&&output.exists()){AlertWindow::showAsync(MessageBoxOptions().withIconType(MessageBoxIconType::WarningIcon).withTitle("Replace existing file?").withMessage(output.getFileName()+" already exists. Replace it?").withButton("Replace").withButton("Cancel"),[write](int result){if(result==1)write();});}else write();});};about.onClick=[] {AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Vocalis Rider",String("Vocalis Audio — Vocalis Rider Live\nVersion ")+JucePlugin_VersionString+"\nCreated and maintained by Enos Takanaka\nDeveloped with AI assistance using OpenAI Codex, C++ and JUCE.\nNative Linux CLAP\nAGPL-3.0-or-later\nhttps://github.com/etakanaka/VocalisAudio");};
 for(auto* c:std::initializer_list<Component*>{slots[5].get(),slots[8].get(),slots[9].get(),&activity,&off,&write,&read,&exportCsv,&clear,&about})c->setVisible(false);
 addAndMakeVisible(input);input.setVisible(true);
 setResizable(true,true);setResizeLimits(631,467,1200,850);setSize(631,467);timerCallback();startTimerHz(30);}
 void setTestStyle(int label,int knob){Theme::label=label;Theme::knob=knob;for(auto& s:slots)s->refresh();resized();repaint();}
 ~Editor()override{stopTimer();setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{auto bounds=getLocalBounds();Material::paintFaceplate(g,bounds);g.setColour(Theme::dark());g.fillRect(bounds.removeFromTop(65));g.setColour(Colour(0xff70533a));g.fillRect(0,65,11,getHeight()-65);g.fillRect(getWidth()-11,65,11,getHeight()-65);}
 void resized()override{
  const int w=getWidth(),h=getHeight();
  auto header=Rectangle<int>(20,14,w-40,32);
  bypass.setBounds(header.removeFromRight(86));header.removeFromRight(8);next.setBounds(header.removeFromRight(32));
  presets.setBounds(header.removeFromRight(170));prev.setBounds(header.removeFromRight(32));title.setBounds(header.withY(8).withHeight(24));subtitle.setBounds(header.withY(32).withHeight(14));
  const int left=12,meterWidth=70,right=w-82, rowWidth=right-left;
  const int knobOrder[]{1,2,3,0};
  for(int i=0;i<4;++i){int x1=left+rowWidth*i/4,x2=left+rowWidth*(i+1)/4;slots[size_t(knobOrder[i])]->setBounds(x1,65,x2-x1,157);}
  input.setBounds(right,72,meterWidth,h-88);
  slots[5]->setBounds(0,230,120,h-242);
  for(int i=0;i<3;++i){int x1=left+rowWidth*(i+1)/4,x2=left+rowWidth*(i+2)/4;slots[size_t(i==0?4:i==1?6:7)]->setBounds(x1,230,x2-x1,h-242);}
  // Fixed reference anchors: the default +6 / -6 dB handle centres, independent of parameter values.
  const auto rangeBounds=getLocalArea(&range,range.getLocalBounds());
  const float trackHeight=float(rangeBounds.getHeight()-57);
  const int slowCentre=roundToInt(float(rangeBounds.getY()+15)+trackHeight*.25f);
  const int fastCentre=roundToInt(float(rangeBounds.getY()+15)+trackHeight*.75f);
  const int buttonsX=left+rowWidth/18;slow.setBounds(buttonsX,slowCentre-18,84,36);fast.setBounds(buttonsX,fastCentre-18,84,36);
 }

};
}
juce::AudioProcessorEditor* Vocalis::createEditor(){return new Editor(*this);}
void visualSetTestStyle(juce::AudioProcessorEditor& editor,int label,int knob){static_cast<Editor&>(editor).setTestStyle(label,knob);}
