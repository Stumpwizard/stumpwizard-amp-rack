#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tuner {
constexpr unsigned sampleRate=12000, sampleCount=1320, capacity=4096;
using Samples=std::array<float,sampleCount>;
struct Pitch { double hz=0., cents=0.; int midi=-1; };

class Feed {
    std::array<std::atomic<float>,capacity> ring{};
    std::atomic<unsigned> written{0};
    unsigned phase=0;
    float sum=0.f;
public:
    void clear(){ written.store(0); phase=0; sum=0.f; }
    // Single producer: the 48 kHz input callback. No allocations or pitch work here.
    void push48k(float x){
        sum+=x;
        if(++phase==4) {
            const unsigned i=written.load(std::memory_order_relaxed);
            ring[i&(capacity-1)].store(sum*.25f,std::memory_order_relaxed);
            written.store(i+1,std::memory_order_release);
            phase=0; sum=0.f;
        }
    }
    bool read(Samples& result,unsigned* position=nullptr) const {
        const unsigned end=written.load(std::memory_order_acquire);
        if(end<sampleCount) return false;
        if(position) *position=end;
        const unsigned start=end-sampleCount;
        for(unsigned i=0;i<sampleCount;++i)
            result[i]=ring[(start+i)&(capacity-1)].load(std::memory_order_relaxed);
        return written.load(std::memory_order_acquire)-start<=capacity;
    }
};

inline Pitch estimate(const Samples& x) {
    constexpr int maxLag=240,minLag=11,span=sampleCount-maxLag-1;
    double sum=0, square=0;
    for(float v:x){sum+=v;square+=v*v;}
    if(square/sampleCount-std::pow(sum/sampleCount,2)<.000016) return {};
    std::array<double,maxLag+1> normalized{}, differences{};
    normalized[0]=1.;
    double running=0;
    for(int lag=1;lag<=maxLag;++lag){
        double mse=0.;
        for(int i=0;i<span;++i){
            const double d=x[i]-x[i+lag]; mse+=d*d;
        }
        differences[lag]=mse;
        running+=mse;
        normalized[lag]=running>1e-15?mse*lag/running:1.;
    }
    int lag=minLag;
    for(;lag<maxLag-1;++lag){
        if(normalized[lag]<.19){
            while(lag<maxLag-1 && normalized[lag+1]<normalized[lag]) ++lag;
            break;
        }
    }
    if(lag>=maxLag-1 || normalized[lag]>.19) return {};
    if(differences[lag-1]<differences[lag]) --lag;
    else if(differences[lag+1]<differences[lag]) ++lag;
    const double a=differences[lag-1], b=differences[lag], c=differences[lag+1], curvature=a-2*b+c;
    const double exact=lag+(std::abs(curvature)>1e-12?std::clamp(.5*(a-c)/curvature,-.5,.5):0);
    const double hz=sampleRate/exact, midi=69+12*std::log2(hz/440.);
    const int note=int(std::lround(midi));
    return {hz,100*(midi-note),note};
}
// UI thread only. Keep the detector precise and stabilize just the display.
struct Reading {
    int midi=-1, step=0;
    bool tuned=false;
    const char* guidance(bool live) const {
        if(midi<0) return live?"Play one string":"Start audio to tune";
        return tuned?"In tune":step<0?"Tune up":"Tune down";
    }
};
class Tracker {
    Reading shown{};
    double previous=0, older=0, filtered=0;
    unsigned streak=0, silence=0, position=0, drift=0, missing=0;
    Reading hold(unsigned ms){
        drift=0;
        silence=std::min(2000u,silence+ms);
        if(shown.tuned && silence>=1600) shown={};
        return shown;
    }
public:
    Reading update(Pitch raw,unsigned elapsedMs){
        if(raw.midi<0){
            missing=std::min(500u,missing+elapsedMs);
            if(missing>=150) streak=0;
            return hold(elapsedMs);
        }
        missing=0;
        const double now=100.*raw.midi+raw.cents;
        // Use the same three fresh estimates for the center dot and confirmation.
        const double center=(older+previous+now)/3.;
        const double spread=std::max({older,previous,now})-std::min({older,previous,now});
        streak=std::abs(now-previous)<28.?std::min(3u,streak+1):1;
        older=previous;
        previous=now;
        if(streak<3) return hold(elapsedMs);
        const bool changed=shown.midi<0 || std::abs(center-shown.midi*100.)>60.;
        if(changed){
            shown={int(std::lround(center/100.)),0,false};
            drift=0;
        }
        if(changed || silence>=350) filtered=center;
        else filtered+=std::min(1.,elapsedMs/280.)*(center-filtered);
        silence=0;
        const double error=filtered-100.*shown.midi;
        const double distance=std::abs(error);
        // Keep a confirmed note green through small pitch fluctuations.
        if(shown.tuned){
            drift=distance>7.?drift+elapsedMs:0;
            if(drift<200) return shown;
            shown.tuned=false;
            drift=0;
        }
        const double recent=center-100.*shown.midi;
        if(std::abs(recent)<=4. && spread<=12.){
            filtered=center;
            shown.tuned=true;
            shown.step=0;
            return shown;
        }
        const int old=std::abs(shown.step);
        const int band=distance>(old==3?26.:34.)?3:
                       distance>(old>=2?11.:18.)?2:1;
        // Never leave the center lit for an unconfirmed or passing pitch.
        const double direction=distance>4.?error:std::abs(recent)>4.?recent:now-100.*shown.midi;
        shown.step=direction<0?-band:band;
        return shown;
    }
    Reading poll(const Feed& feed,bool live,unsigned elapsedMs){
        if(!live){*this=Tracker{};return shown;}
        Samples samples;
        unsigned end=0;
        if(!feed.read(samples,&end) || end==position) return update({},elapsedMs);
        position=end;
        return update(estimate(samples),elapsedMs);
    }
};

inline const char* noteName(int midi){
    static constexpr const char* notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    return notes[(midi%12+12)%12];
}
} // namespace tuner
