#include "Plugin.h"
#include "VocalisVisual.h"
#include <iostream>
using namespace juce;
namespace juce::detail { bool dispatchNextMessageOnSystemQueue(bool); }
static void pump(int ms=40){auto end=Time::getMillisecondCounter()+uint32(ms);while(Time::getMillisecondCounter()<end){juce::detail::dispatchNextMessageOnSystemQueue(true);Thread::sleep(1);}}
static Component* find(Component& c,const String& n){if(c.getName()==n)return &c;for(auto* child:c.getChildren())if(auto* r=find(*child,n))return r;return nullptr;}
static MouseEvent ev(Component& c,Point<float> at,Point<float> start,bool fine=false){return {Desktop::getInstance().getMainMouseSource(),at,ModifierKeys(ModifierKeys::leftButtonModifier|(fine?ModifierKeys::shiftModifier:0)),1,0,0,0,0,&c,&c,Time::getCurrentTime(),start,Time::getCurrentTime(),1,at!=start};}
struct Watch:AudioProcessorParameter::Listener {int begin=0,end=0;void parameterValueChanged(int,float)override{}void parameterGestureChanged(int,bool v)override{v?++begin:++end;}};
int main(){ScopedJuceInitialiser_GUI init;Vocalis p;auto e=std::unique_ptr<AudioProcessorEditor>(p.createEditor());e->setVisible(true);int failures=0;auto test=[&](bool ok,const String& what){std::cout<<(ok?"PASS ":"FAIL ")<<what<<std::endl;failures+=!ok;};auto snapshot=[&](const String& name){auto f=File::getCurrentWorkingDirectory().getChildFile(name);f.deleteFile();FileOutputStream o(f);PNGImageFormat().writeImageToStream(e->createComponentSnapshot(e->getLocalBounds()),o);};
auto* display=dynamic_cast<vocalis::visual::PresetDisplay*>(find(*e,"presetNavigator"));auto* prev=dynamic_cast<Button*>(find(*e,"presetPrevious"));auto* next=dynamic_cast<Button*>(find(*e,"presetNext"));test(display&&prev&&next,"read-only display and arrows present");if(!display||!prev||!next)return 1;bool thisClick=true,childClick=true;display->getInterceptsMouseClicks(thisClick,childClick);test(!display->getWantsKeyboardFocus()&&!thisClick&&!childClick,"readout does not take focus or mouse clicks");test(dynamic_cast<ComboBox*>(static_cast<Component*>(display))==nullptr,"no ComboBox or dropdown interaction");p.setCurrentProgram(0);pump();test(display->getText()==p.getProgramName(0),"programmatic preset reflected");auto pt=display->getLocalBounds().toFloat().getCentre();display->mouseDown(ev(*display,pt,pt));display->mouseUp(ev(*display,pt,pt));MouseWheelDetails wheel{};wheel.deltaY=1;display->mouseWheelMove(ev(*display,pt,pt),wheel);display->keyPressed(KeyPress(KeyPress::downKey));pump();test(p.getCurrentProgram()==0&&display->getText()==p.getProgramName(0),"click wheel and keyboard do not change preset");prev->triggerClick();pump();test(p.getCurrentProgram()==7&&display->getText()==p.getProgramName(7),"previous wraps to last and updates name");snapshot("preset-previous.png");next->triggerClick();pump();test(p.getCurrentProgram()==0&&display->getText()==p.getProgramName(0),"next wraps to first and updates name");snapshot("preset-next.png");for(int i=1;i<=8;++i){next->triggerClick();pump(35);int expected=i%8;test(p.getCurrentProgram()==expected&&display->getText()==p.getProgramName(expected),String("arrow selects preset ")+String(expected));}
for(auto sz:{Point<int>{760,520},Point<int>{820,580},Point<int>{1200,850}}){e->setSize(sz.x,sz.y);for(int i=0;i<8;++i){p.setCurrentProgram(i);pump(2);GlyphArrangement g;g.addLineOfText(vocalis::visual::Theme::font(vocalis::visual::Theme::toolbar),p.getProgramName(i),0,0);test(g.getBoundingBox(0,-1,true).getWidth()+12<=display->getWidth(),String("preset text fits ")+String(i)+" at "+String(sz.x));}test(e->getLocalBounds().contains(e->getLocalArea(display,display->getLocalBounds())),"preset display contained");}
e->setSize(760,520);p.setCurrentProgram(5);pump();MemoryBlock saved;p.getStateInformation(saved);p.setCurrentProgram(1);p.setStateInformation(saved.getData(),int(saved.getSize()));pump();test(p.getCurrentProgram()==5&&display->getText()==p.getProgramName(5),"state restore updates displayed name");snapshot("preset-restored.png");
e->setSize(760,520);p.set("automation",2);pump();for(auto id:{"target","spill","vocal","music","idle","output"}){auto* s=dynamic_cast<Slider*>(find(*e,id));auto* param=p.state.getParameter(id);if(!s||!param){test(false,String(id)+" slider exists");continue;}float mid=float((s->getMinimum()+s->getMaximum())/2);auto origin=s->getLocalBounds().toFloat().getCentre();auto run=[&](bool fine){p.set(id,mid);pump();Watch w;param->addListener(&w);s->mouseDown(ev(*s,origin,origin,fine));s->mouseDrag(ev(*s,origin.translated(0,-20),origin,fine));s->mouseUp(ev(*s,origin.translated(0,-20),origin,fine));float delta=std::abs(p.value(id)-mid);param->removeListener(&w);test(w.begin==1&&w.end==1,String(id)+(fine?" fine":" normal")+" balanced gestures");return delta;};auto normal=run(false),fine=run(true);std::cout<<id<<" normal="<<normal<<" fine="<<fine<<std::endl;test(normal>0&&fine>0&&fine<normal,String(id)+" fine adjustment smaller nonzero");p.set(id,float(s->getMaximum())-.1f);pump();s->mouseDown(ev(*s,origin,origin,true));s->mouseDrag(ev(*s,origin.translated(0,-20),origin,true));s->mouseUp(ev(*s,origin.translated(0,-20),origin,true));test(p.value(id)<=s->getMaximum()&&p.value(id)>=s->getMinimum(),String(id)+" fine drag bounded at maximum");p.set(id,float(s->getMinimum())+.1f);pump();s->mouseDown(ev(*s,origin,origin,true));s->mouseDrag(ev(*s,origin.translated(0,20),origin,true));s->mouseUp(ev(*s,origin.translated(0,20),origin,true));test(p.value(id)<=s->getMaximum()&&p.value(id)>=s->getMinimum(),String(id)+" fine drag bounded at minimum");}
if (auto* range = find(*e, "range")) {
    const float track = float(range->getHeight() - 57);
    for (const bool upper : {false, true}) {
        p.set("rangeMin", -6);
        p.set("rangeMax", 6);
        const char* id = upper ? "rangeMax" : "rangeMin";
        const Point<float> origin{float(range->getWidth()) * .5f, 15 + track * (upper ? .25f : .75f)};
        const float dy = upper ? -18.f : 18.f;
        Watch watch;
        auto* param = p.state.getParameter(id);
        param->addListener(&watch);
        range->mouseDown(ev(*range, origin, origin));
        range->mouseDrag(ev(*range, origin.translated(0,dy), origin));
        const float normal = p.value(id);
        range->mouseDrag(ev(*range, origin.translated(0,2*dy), origin,true));
        const float fine = p.value(id);
        const auto released = origin.translated(0,3*dy);
        range->mouseDrag(ev(*range, released, origin));
        const float restored = p.value(id);
        range->mouseUp(ev(*range, released, origin));
        param->removeListener(&watch);
        const float sign = upper ? 1.f : -1.f;
        test(sign*(fine-normal) > 0 && sign*(restored-fine) > sign*(fine-normal),
             String(id) + " held Shift changes only incremental movement");
        test(watch.begin==1 && watch.end==1, String(id) + " held Shift drag is one gesture");
    }
} else test(false,"range control exists");
std::cout<<"FAILURES "<<failures<<std::endl;return failures?1:0;}
