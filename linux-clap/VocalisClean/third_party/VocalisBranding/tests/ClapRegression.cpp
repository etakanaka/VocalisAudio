// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
// Compare two native CLAP modules, or repeat one module for deterministic regression.
#include <clap/clap.h>
#include <dlfcn.h>
#include <vector>
#include <string>
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <cstring>
#include <algorithm>
void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
const void* extension(const clap_host_t*,const char*){return nullptr;}
void request(const clap_host_t*){}
struct Stream{std::vector<char> bytes;size_t position=0;};
int64_t write(const clap_ostream_t* s,const void* data,uint64_t n){auto& v=static_cast<Stream*>(s->ctx)->bytes;auto* p=static_cast<const char*>(data);v.insert(v.end(),p,p+n);return int64_t(n);}
int64_t read(const clap_istream_t* s,void* data,uint64_t n){auto& v=*static_cast<Stream*>(s->ctx);n=std::min(n,uint64_t(v.bytes.size()-v.position));std::memcpy(data,v.bytes.data()+v.position,n);v.position+=n;return int64_t(n);}
struct Result{std::string signature;std::vector<float> audio;std::vector<Stream> states;};
Result render(const char* path,const std::vector<Stream>* previous=nullptr){
 Result result;void* lib=dlopen(path,RTLD_NOW|RTLD_LOCAL);require(lib,"module load");auto* entry=static_cast<const clap_plugin_entry_t*>(dlsym(lib,"clap_entry"));require(entry&&entry->init(path),"entry init");auto* factory=static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));require(factory&&factory->get_plugin_count(factory)==1,"one descriptor");auto* desc=factory->get_plugin_descriptor(factory,0);result.signature=desc->id;
 clap_host_t host{CLAP_VERSION,nullptr,"Vocalis CLAP regression","Vocalis Audio","","1",extension,request,request,request};
 for(double rate:{44100.,48000.,96000.})for(uint32_t size:{1,64,128,511}){
 auto* p=factory->create_plugin(factory,&host,desc->id);require(p&&p->init(p),"instance init");auto* params=static_cast<const clap_plugin_params_t*>(p->get_extension(p,CLAP_EXT_PARAMS));auto* state=static_cast<const clap_plugin_state_t*>(p->get_extension(p,CLAP_EXT_STATE));require(params&&state,"params/state");
 clap_id automated=CLAP_INVALID_ID;double minimum=0,maximum=1;
 for(uint32_t i=0;i<params->count(p);++i){clap_param_info_t info{};require(params->get_info(p,i,&info),"parameter enumeration");double value=0;require(params->get_value(p,info.id,&value),"parameter value");result.signature+='|'+std::to_string(info.id)+':'+info.name+':'+std::to_string(info.min_value)+':'+std::to_string(info.max_value)+':'+std::to_string(info.default_value);if(i==0){automated=info.id;minimum=info.min_value;maximum=info.max_value;}}
 Stream saved;clap_ostream_t os{&saved,write};clap_istream_t is{&saved,read};require(state->save(p,&os),"state save");if(previous){saved=previous->at(result.states.size());saved.position=0;}require(state->load(p,&is),"state restore from baseline");result.states.push_back(saved);
 require(p->activate(p,rate,1,512)&&p->start_processing(p),"activate");
 float input[2][512]{},side[2][512]{},out[2][512]{};float* ip[]={input[0],input[1]};float* sp[]={side[0],side[1]};float* op[]={out[0],out[1]};clap_audio_buffer_t ins[2]{},outs{};ins[0].data32=ip;ins[0].channel_count=2;ins[1].data32=sp;ins[1].channel_count=2;outs.data32=op;outs.channel_count=2;
 clap_event_param_value_t event{};event.header={sizeof(event),0,CLAP_CORE_EVENT_SPACE_ID,CLAP_EVENT_PARAM_VALUE,0};event.param_id=automated;event.note_id=-1;event.port_index=-1;event.channel=-1;event.key=-1;
 clap_input_events_t events{&event,[](const clap_input_events_t*)->uint32_t{return 1;},[](const clap_input_events_t* e,uint32_t)->const clap_event_header_t*{return &static_cast<clap_event_param_value_t*>(e->ctx)->header;}};clap_output_events_t output{nullptr,[](const clap_output_events_t*,const clap_event_header_t*){return true;}};
 clap_process_t process{};process.frames_count=size;process.audio_inputs=ins;process.audio_outputs=&outs;process.audio_inputs_count=1;process.audio_outputs_count=1;process.in_events=&events;process.out_events=&output;
 for(int block=0;block<240;++block){event.value=minimum+(maximum-minimum)*(block>=180?.75:.5);for(int c=0;c<2;++c)for(uint32_t i=0;i<size;++i){double t=(block*size+i)/rate;input[c][i]=block<30?0.f:float((block<90?.03:block<150?.9:.06)*(.6+.4*std::sin(t*13))*std::sin(t*(1173+c*177)));side[c][i]=float(.02*std::sin(t*2300));}require(p->process(p,&process)!=CLAP_PROCESS_ERROR,"process");for(auto& channel:out)for(uint32_t i=0;i<size;++i){require(std::isfinite(channel[i]),"finite output");result.audio.push_back(channel[i]);}}
 p->stop_processing(p);p->deactivate(p);p->destroy(p);
 }
 entry->deinit();dlclose(lib);return result;
}
int main(int argc,char** argv){try{require(argc==3,"usage: clap_regression module-before module-after");auto before=render(argv[1]);auto after=render(argv[2],&before.states);require(before.signature==after.signature,"identity/parameter signature unchanged");require(before.audio.size()==after.audio.size(),"sample count");double error=0;for(size_t i=0;i<before.audio.size();++i)error=std::max(error,double(std::abs(before.audio[i]-after.audio[i])));std::cout<<"Compared "<<before.audio.size()<<" samples; max difference "<<error<<'\n';require(error==0,"deterministic CLAP output");return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
