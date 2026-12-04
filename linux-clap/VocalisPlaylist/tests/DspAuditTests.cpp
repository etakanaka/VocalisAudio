/* Copyright (C) 2026 Enos Takanaka; AI-assisted using OpenAI Codex. AGPL-3.0-or-later. */
#include "Engine.h"
#include <chrono>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>
#include <sys/resource.h>
void check(bool b,const char* m) { if(!b) throw std::runtime_error(m); }
playlist::Reading run(playlist::Engine& e, playlist::Controls p,double amp,double seconds,double rate=48000,int block=256) {
    const double initialGain = e.applied();
    std::vector<float> a(block),b(block); float* ptr[]={a.data(),b.data()}; playlist::Reading r;
    for(int n=0;n<int(seconds*rate);) {
        int size=std::min(block,int(seconds*rate)-n);
        for(int i=0;i<size;++i) { a[i]=float(amp*std::sin(2*3.141592653589793*997*(n+i)/rate)); b[i]=a[i]*.25f; }
        r=e.process(ptr,2,size,p);
        for(int i=0;i<size;++i) { check(std::isfinite(a[i]),"finite"); check(std::abs(b[i]-.25f*a[i])<1e-6,"unequal stereo linking"); }
        n+=size;
        const double travel = n * 24.0 / std::ceil(.040 * rate);
        check(e.applied() <= std::max(p.up, initialGain - travel) + 1e-5 &&
              e.applied() >= std::min(-p.down, initialGain + travel) - 1e-5,
              "bounded passage to the configured range");
    } return r;
}
int main() {
 try {
    playlist::Engine e; playlist::Controls p; e.prepare(48000);
    auto r=run(e,p,.08,30);
    check(std::abs(r.gain-(p.target-r.level))<.31,"settled correction accuracy");
    run(e,p,0,30);
    check(std::abs(e.applied())<.001,"silence retains positive gain due to deadband");
    e.prepare(48000);p={};run(e,p,.08,30);p.bypass=true;
    r=run(e,p,.08,2);check(std::abs(r.gain)<.001 && e.applied()>1,"bypass applied-gain readout");
    for(double rate:{8000.,44100.,48000.,88200.,96000.,176400.,192000.,384000.}) {
        e.prepare(rate); p={}; r=run(e,p,.1,8,rate,8192);
        // Two channels at amplitude ratio 1:.25: sum energy is 1.0625 times mono.
        double expected=-23.01+10*std::log10(1.0625);
        std::cout<<"rate="<<rate<<" detector="<<r.level<<" calibration_error="<<r.level-expected<<"\n";
        check(std::abs(r.level-expected)<.5,"multi-rate K calibration");
        p.up=0; p.down=0; p.fast=true; run(e,p,.5,.1,rate,1);
        p.up=18;p.down=24;p.target=-24;run(e,p,.7,.1,rate,64);
        p.target=-14;run(e,p,.02,.1,rate,8192);
    }
    e.prepare(48000); p={};p.threshold=-24;
    r=run(e,p,.03,5); check(!r.active && r.gain==0,"threshold suppresses quiet material");
    p.threshold=-72;r=run(e,p,.03,20);check(r.active&&r.gain>5,"threshold opens quiet material");
    // Response/target changes retain continuous per-sample smoothing.
    e.prepare(48000);p={};run(e,p,.08,15);
    double last=e.applied(),maxGainStep=0;
    for(int n=0;n<96000;++n) {
        p.fast=(n/2400)%2; p.target=(n/4800)%2 ? -24 : -14;
        float sample=float(.1*std::sin(n*.13));float other=sample*.25f;float* data[]={&sample,&other};
        e.process(data,2,1,p);maxGainStep=std::max(maxGainStep,std::abs(e.applied()-last));last=e.applied();
    }
    check(maxGainStep<.002,"response/target switch gain discontinuity");
    // Both trim polarities and bypass: compare output to a separately known sine amplitude.
    for(double trim:{-12.,0.,6.}) {
        e.prepare(48000);p={};p.up=p.down=0;p.output=trim;
        r=run(e,p,.1,2);check(std::abs(r.output[0]-.1*playlist::amplitude(trim))<.0001,"output trim accuracy");
        p.bypass=true;r=run(e,p,.1,2);check(std::abs(r.output[0]-.1)<.0001,"bypass excludes trim");
    }
    e.prepare(48000);p={};run(e,p,.08,30);const double beforeClamp=e.applied();p.up=0;
    run(e,p,.08,1./48000,48000,1);
    check(beforeClamp > 1 && std::abs(e.applied() - (beforeClamp - .0125)) < 1e-9,
          "one-frame narrowing slew");
    run(e,p,.08,.040);
    check(e.applied()==0,"settled range compliance after narrowing");
    std::cout<<"response/target maximum per-sample gain step="<<maxGainStep
             <<" dB; total narrowing travel="<<beforeClamp-e.applied()<<" dB\n";
    // Timing uses preallocated arrays and separate cases; no I/O in measured callbacks.
    float a[256]{},b[256]{};float* ptr[]={a,b};
    double total=0,maxDuration=0;long before=0,after=0; rusage usage{};
    getrusage(RUSAGE_SELF,&usage);before=usage.ru_maxrss;
    for(int n=0;n<100000;++n) {
        for(int i=0;i<256;++i) a[i]=b[i]=float(.1*std::sin((n*256.0+i)*.13));
        auto start=std::chrono::steady_clock::now(); e.process(ptr,2,256,p);
        double duration=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        total+=duration;maxDuration=std::max(maxDuration,duration);
    }
    getrusage(RUSAGE_SELF,&usage);after=usage.ru_maxrss;
    std::cout<<"100000 stereo callbacks / 533.333 audio seconds: CPU wall="<<total<<" s mean="<<total/100000*1e6<<" us max="<<maxDuration*1e6<<" us RSS high-water before/after="<<before<<"/"<<after<<" KiB\n";
    std::cout<<"PASS correction accuracy, silence unity recovery, unequal stereo linking, multi-rate K estimate, automated bounds, threshold and large/small blocks\n";
 } catch(const std::exception& e) { std::cerr<<"FAIL "<<e.what()<<'\n';return 1; }
}
