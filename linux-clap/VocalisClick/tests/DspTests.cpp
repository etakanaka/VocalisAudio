#include "DSP/ClickEngine.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace vocalis::click;
static std::vector<float> run(std::vector<float> x, Parameters p, Telemetry &t, double sr=48000)
{
 ClickEngine e;e.prepare(sr);e.process(x.data(),nullptr,int(x.size()),1,p,&t);return x;
}
static int eventTypeCount(const Telemetry&t,uint8_t type){int n=0;auto w=t.writeIndex.load();for(uint32_t i=0;i<std::min<uint32_t>(w,Telemetry::capacity);++i)n+=t.eventTypes[(w-1-i)%Telemetry::capacity].load()==type;return n;}
int main()
{
 constexpr int n=48000;std::vector<float> clean(n);for(int i=0;i<n;++i)clean[i]=.16f*std::sin(2*3.141592653589793*220*i/48000.0);
 auto damaged=clean;damaged[12000]+=0.9f;Parameters p;p.threshold=65;p.shape=50;p.clickEnabled=true;Telemetry clicks;
 auto repaired=run(damaged,p,clicks);const double before=std::abs(damaged[12000]-clean[12000]);const double after=std::abs(repaired[12001]-clean[12000]);
 std::cout<<"click_error_before="<<before<<" click_error_after_aligned="<<after<<" click_events="<<clicks.eventCounter.load()<<" latency_samples=1\n";
 Parameters off;off.clickEnabled=false;off.plosiveEnabled=false;Telemetry silence;auto untouched=run(clean,off,silence);double maxDelta=0;for(int i=1;i<n;++i)maxDelta=std::max(maxDelta,double(std::abs(untouched[i]-clean[i-1])));
 std::cout<<"clean_aligned_max_delta="<<maxDelta<<" clean_events="<<silence.eventCounter.load()<<"\n";
 std::vector<float> plosive(n);for(int i=0;i<n;++i){double t=double(i)/48000;double env=(t>0.45&&t<0.72)?std::sin(3.141592653589793*(t-.45)/.27):0.0;plosive[i]=float(.025*std::sin(2*3.141592653589793*210*t)+env*.48*std::sin(2*3.141592653589793*72*t));}
 Parameters pp;pp.clickEnabled=false;pp.plosiveEnabled=true;pp.sensitivity=90;pp.strength=55;pp.frequencyLimit=150;Telemetry pt;auto pout=run(plosive,pp,pt);double dryLF=0,wetLF=0;for(int i=22000;i<34000;++i){dryLF+=double(plosive[i])*plosive[i];wetLF+=double(pout[i+1])*pout[i+1];}
 std::cout<<"plosive_event_count="<<pt.eventCounter.load()<<" event_local_energy_reduction_db="<<10*std::log10(std::max(wetLF,1e-30)/std::max(dryLF,1e-30))<<" meter_dbfs="<<pt.plosiveReductionDb.load()<<"\n";
 std::vector<float> combo(n);for(int i=0;i<n;++i){double t=double(i)/48000;double env=(t>.45&&t<.72)?std::sin(3.141592653589793*(t-.45)/.27):0;combo[i]=float(.025*std::sin(2*3.141592653589793*210*t)+env*.48*std::sin(2*3.141592653589793*72*t));}combo[12000]+=.9f;
 int statesOk=0;for(int mask=0;mask<4;++mask){Parameters cp;cp.threshold=62;cp.shape=50;cp.sensitivity=90;cp.strength=55;cp.clickEnabled=(mask&1)!=0;cp.plosiveEnabled=(mask&2)!=0;Telemetry ct;auto co=run(combo,cp,ct);const bool c=eventTypeCount(ct,0)>0,p=eventTypeCount(ct,1)>0;if(c==cp.clickEnabled&&p==cp.plosiveEnabled)++statesOk;(void)co;}
 std::cout<<"engine_enable_matrix_off_off_on_off_off_on_on_on="<<statesOk<<"/4\n";
 std::vector<float> bass(n);for(int i=0;i<n;++i)bass[i]=.22f*std::sin(2*3.141592653589793*82*i/48000.0);Parameters bp;bp.clickEnabled=false;bp.plosiveEnabled=true;bp.sensitivity=90;bp.strength=60;Telemetry bassT;auto bassOut=run(bass,bp,bassT);double bassErr=0;for(int i=6000;i<n;++i)bassErr+=std::abs(double(bassOut[i+1]-bass[i]));
 std::cout<<"sustained_82hz_false_events="<<bassT.eventCounter.load()<<" sustained_bass_abs_residual_mean="<<bassErr/(n-6000)<<"\n";
 Parameters bypass; bypass.bypass=true;bypass.clickEnabled=true;Telemetry bt;auto bout=run(damaged,bypass,bt);double bypassError=0;for(int i=1;i<n;++i)bypassError=std::max(bypassError,double(std::abs(bout[i]-damaged[i-1])));
 std::cout<<"bypass_latency_aligned_error="<<bypassError<<"\n";
 bool matrixOk=true;for(const double rate:{44100.0,48000.0,96000.0}){ClickEngine e;e.prepare(rate);Telemetry mt;Parameters mp;mp.clickEnabled=false;mp.plosiveEnabled=false;constexpr int total=8193;std::vector<float> l(total),r(total);for(int i=0;i<total;++i){float x=.1f*std::sin(2*3.141592653589793*330*i/rate);l[i]=x;r[i]=-.7f*x;}l[2047]=std::numeric_limits<float>::quiet_NaN();int at=0;for(int block:{1,7,64,3,511,128,1024,99,641}){int len=std::min(block,total-at);if(len<=0)continue;e.process(l.data()+at,r.data()+at,len,2,mp,&mt);at+=len;}while(at<total){int len=std::min(173,total-at);e.process(l.data()+at,r.data()+at,len,2,mp,&mt);at+=len;}for(int i=0;i<total;++i)matrixOk=matrixOk&&std::isfinite(l[i])&&std::isfinite(r[i]);}
 std::cout<<"sample_rates_44100_48000_96000_stereo_variable_blocks_nonfinite="<<(matrixOk?"PASS":"FAIL")<<"\n";
 return after<before && maxDelta<1e-6 && pt.eventCounter.load()>0 && wetLF<dryLF && bassT.eventCounter.load()==0 && bassErr/(n-6000)<1e-5 && bypassError<1e-6 && matrixOk && statesOk==4 ? 0:1;
}
