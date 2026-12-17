#pragma once
#include "Rack.h"
#include "Mac/Tuner.h"

// The standalone has one editor and one WASAPI stream. The audio thread
// only consumes complete routes at buffer boundaries, without waiting.
namespace winlive {
struct Routing {
    std::atomic<unsigned> sequence{0};
    std::atomic<int> nodes[20]{};
    Routing(){ publish(rack::defaultPatch); }
    void publish(const rack::PatchOrder& order){
        if (!rack::validPatch(order)) return;
        ++sequence;
        for (unsigned i=0;i<order.size();++i) nodes[i]=order[i];
        ++sequence;
    }
    bool read(rack::PatchOrder& result) const {
        unsigned s=sequence.load();
        if (s&1) return false;
        rack::PatchOrder snapshot;
        for (unsigned i=0;i<snapshot.size();++i) snapshot[i]=nodes[i];
        if (s!=sequence.load()) return false;
        result=snapshot;
        return true;
    }
};
inline Routing routing;
struct Meter {
    tuner::Feed feed;
    std::atomic<bool> live{false};
    unsigned phase=0;
    float previous=0;
    void clear(){ live=false; feed.clear(); phase=0; previous=0; }
    // Interpolate the dry selected channel to the Mac detector's 48 kHz input.
    void push(float x,unsigned rate){
        phase+=48000;
        while(phase>=rate){
            phase-=rate;
            feed.push48k(x+(previous-x)*(float(phase)/48000.f));
        }
        previous=x;
    }
};
inline Meter meter;
inline void move(rack::PatchOrder& order,int from,int to){
    if(from<0 || to<0 || from>=20 || to>=20 || from==to) return;
    auto start=order.begin();
    if(from<to) std::rotate(start+from,start+from+1,start+to+1);
    else std::rotate(start+to,start+from,start+from+1);
}
}
