// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include <clap/clap.h>
#include <dlfcn.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <set>
#ifndef VOCALIS_CLAP_TEST_CHANNELS
#define VOCALIS_CLAP_TEST_CHANNELS 2
#endif
#include <thread>
#include <vector>
#include <cstdlib>
static void check(bool v,const char* m){std::cout<<(v?"PASS ":"FAIL ")<<m<<std::endl;if(!v)std::exit(1);}
static std::atomic<bool> callback{false};
static const void* ext(const clap_host_t*, const char*){return nullptr;}
static void nothing(const clap_host_t*){}
static void request(const clap_host_t*){callback=true;}
struct Stream{std::vector<unsigned char> bytes;size_t pos=0;};
static int64_t writeState(const clap_ostream_t* s,const void* data,uint64_t n){auto& b=static_cast<Stream*>(s->ctx)->bytes;auto* p=static_cast<const unsigned char*>(data);b.insert(b.end(),p,p+n);return int64_t(n);}
static int64_t readState(const clap_istream_t* s,void* data,uint64_t n){auto& b=*static_cast<Stream*>(s->ctx);n=std::min<uint64_t>(n,b.bytes.size()-b.pos);std::memcpy(data,b.bytes.data()+b.pos,n);b.pos+=n;return int64_t(n);}
static uint32_t emptySize(const clap_input_events_t*){return 0;}
static const clap_event_header_t* emptyGet(const clap_input_events_t*,uint32_t){return nullptr;}
static clap_event_param_value_t change{};
static uint32_t oneSize(const clap_input_events_t*){return 1;}
static const clap_event_header_t* oneGet(const clap_input_events_t*,uint32_t){return &change.header;}
static bool push(const clap_output_events_t*,const clap_event_header_t*){return true;}
int main(int argc,char** argv){
 check(argc>=2,"module path supplied");const bool gui=argc>2&&std::strcmp(argv[2],"--gui")==0;
 for(int cycle=0;cycle<5;++cycle){
 void* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!lib)std::cerr<<dlerror()<<'\n';check(lib,"CLAP module loads");
 auto* entry=static_cast<const clap_plugin_entry_t*>(dlsym(lib,"clap_entry"));check(entry&&entry->init(argv[1]),"CLAP entry initializes");
 auto* factory=static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));check(factory&&factory->get_plugin_count(factory)==1,"one plugin descriptor");
 auto* desc=factory->get_plugin_descriptor(factory,0);check(desc&&std::strcmp(desc->id,VOCALIS_CLAP_ID)==0,"stable CLAP ID");
 check(std::strcmp(desc->name,VOCALIS_CLAP_TEST_NAME)==0,"distinctive CLAP mixer display name");
 check(std::strcmp(desc->vendor,"Vocalis Audio")==0,"Vocalis Audio vendor metadata");
 check(std::strcmp(desc->description,VOCALIS_CLAP_TEST_DESCRIPTION)==0,"full product name retained in descriptor description");
 clap_host_t host{CLAP_VERSION,nullptr,"Vocalis smoke host","Vocalis Audio","","1",ext,nothing,nothing,request};
 auto* p=factory->create_plugin(factory,&host,desc->id);check(p&&p->init(p),"instance initializes");
 auto* ports=static_cast<const clap_plugin_audio_ports_t*>(p->get_extension(p,CLAP_EXT_AUDIO_PORTS));check(ports&&ports->count(p,true)==1&&ports->count(p,false)==1,"one main input and output port");
 clap_audio_port_info_t inputPort{},outputPort{};check(ports->get(p,0,true,&inputPort)&&ports->get(p,0,false,&outputPort)&&inputPort.channel_count==VOCALIS_CLAP_TEST_CHANNELS&&outputPort.channel_count==VOCALIS_CLAP_TEST_CHANNELS,"declared channel count matches audio buffers");
 auto* params=static_cast<const clap_plugin_params_t*>(p->get_extension(p,CLAP_EXT_PARAMS));check(params&&params->count(p)==VOCALIS_PARAM_COUNT,"existing parameter count");std::set<clap_id> ids;
 for(uint32_t i=0;i<VOCALIS_PARAM_COUNT;++i){clap_param_info_t info{};check(params->get_info(p,i,&info)&&ids.insert(info.id).second,"unique parameter ID");std::cout<<"PARAM "<<info.id<<' '<<info.name<<' '<<info.min_value<<' '<<info.max_value<<' '<<info.default_value<<'\n';}
 clap_id outputId=CLAP_INVALID_ID;
 for(uint32_t i=0;i<VOCALIS_PARAM_COUNT;++i){clap_param_info_t info{};params->get_info(p,i,&info);if(std::strcmp(info.name,VOCALIS_OUTPUT_NAME)==0)outputId=info.id;}
 double before=0;check(outputId!=CLAP_INVALID_ID&&params->get_value(p,outputId,&before),"output value available");
 auto* state=static_cast<const clap_plugin_state_t*>(p->get_extension(p,CLAP_EXT_STATE));Stream saved;clap_ostream_t os{&saved,writeState};clap_istream_t is{&saved,readState};check(state&&state->save(p,&os)&&!saved.bytes.empty(),"state saves");
 change.header={sizeof(change),0,CLAP_CORE_EVENT_SPACE_ID,CLAP_EVENT_PARAM_VALUE,0};change.param_id=outputId;change.value=.75;change.note_id=-1;change.port_index=-1;change.channel=-1;change.key=-1;
 clap_input_events_t edits{nullptr,oneSize,oneGet};clap_output_events_t discarded{nullptr,push};params->flush(p,&edits,&discarded);
 double changed=0;check(params->get_value(p,outputId,&changed)&&changed!=before,"parameter flush changes value");
 check(state->load(p,&is)&&params->get_value(p,outputId,&changed)&&changed==before,"state restores previous parameter value");
 auto* g=static_cast<const clap_plugin_gui_t*>(p->get_extension(p,CLAP_EXT_GUI));check(g&&g->is_api_supported(p,"x11",true)&&g->is_api_supported(p,"x11",false)&&!g->is_api_supported(p,"wayland",true),"X11 floating/embedded supported; Wayland rejected");
 const char* api=nullptr;bool floating=false;check(g->get_preferred_api(p,&api,&floating)&&floating&&std::strcmp(api,"x11")==0,"prefers floating X11");
 for(double rate:{44100.,48000.,96000.}){
 check(p->activate(p,rate,1,512)&&p->start_processing(p),"activate/start processing");
 float in[2][512]{},sc[2][512]{},out[2][512]{};float* ip[]={in[0],in[1]};float* sp[]={sc[0],sc[1]};float* op[]={out[0],out[1]};
 clap_audio_buffer_t ins[2]{};clap_audio_buffer_t outs{};ins[0].data32=ip;ins[0].channel_count=VOCALIS_CLAP_TEST_CHANNELS;ins[1].data32=sp;ins[1].channel_count=VOCALIS_CLAP_TEST_CHANNELS;outs.data32=op;outs.channel_count=VOCALIS_CLAP_TEST_CHANNELS;
 clap_input_events_t events{nullptr,emptySize,emptyGet};clap_output_events_t output{nullptr,push};clap_process_t data{};data.audio_inputs=ins;data.audio_outputs=&outs;data.audio_inputs_count=1;data.audio_outputs_count=1;data.in_events=&events;data.out_events=&output;
 for(int size:{1,64,128,511})for(int signal=0;signal<4;++signal){data.frames_count=uint32_t(size);double energy=0;
 for(int block=0;block<30;++block){for(int c=0;c<VOCALIS_CLAP_TEST_CHANNELS;++c)for(int i=0;i<size;++i)in[c][i]=signal==0?0.f:float((signal==2?.8:.03)*std::sin((block*size+i)*(.03+c*.007)));if(p->process(p,&data)==CLAP_PROCESS_ERROR)check(false,"audio block");for(int c=0;c<VOCALIS_CLAP_TEST_CHANNELS;++c)for(int i=0;i<size;++i){if(!std::isfinite(out[c][i]))check(false,"finite output");energy+=out[c][i]*out[c][i];}}
 check(signal==0?(size==1?energy==0:std::isfinite(energy)):energy>0,"silence/finite tails/signal processing");}
 p->stop_processing(p);p->deactivate(p);
 }
 if(gui){for(int i=0;i<3;++i){check(g->create(p,"x11",true),"create floating editor");uint32_t w=0,h=0;check(g->get_size(p,&w,&h)&&w==VOCALIS_GUI_WIDTH&&h==VOCALIS_GUI_HEIGHT,"preserved default editor dimensions");check(g->show(p),"show editor");
 clap_gui_resize_hints_t hints{};check(g->can_resize(p)&&g->get_resize_hints(p,&hints)&&hints.preserve_aspect_ratio,"resize capabilities");
 check(!g->set_scale(p,0)&&g->set_scale(p,1.25)&&g->set_scale(p,1.0),"GUI scale roundtrip");
 uint32_t rw=1200,rh=uint32_t(1200.*VOCALIS_GUI_HEIGHT/VOCALIS_GUI_WIDTH);check(g->adjust_size(p,&rw,&rh)&&g->set_size(p,rw,rh),"resize to constrained dimensions");for(int j=0;j<50;++j){if(callback.exchange(false))p->on_main_thread(p);std::this_thread::sleep_for(std::chrono::milliseconds(20));}check(g->hide(p)&&g->show(p),"hide/reopen");g->destroy(p);}}
 p->destroy(p);entry->deinit();dlclose(lib);check(true,"complete unload cycle");
 }
}
