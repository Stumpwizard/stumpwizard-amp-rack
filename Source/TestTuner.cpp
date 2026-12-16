#include "Mac/Tuner.h"
#include <cstdio>
#include <cassert>
int main(){
    tuner::Samples output{};
    assert(tuner::estimate(output).midi==-1);
    unsigned rng=42211;
    for(auto& n:output){ rng=rng*1664525u+1013904223u; n=float(int(rng>>16)-32768)/400000.f; }
    assert(tuner::estimate(output).midi==-1);
    for(int midi:{40,45,50,55,59,64,69,76}) for(double cents:{-19.,0.,17.}){
        tuner::Feed feed;
        assert(!feed.read(output));
        const double target=440.*std::pow(2.,(midi-69+cents/100.)/12.);
        for(unsigned i=0;i<22000;++i){
            const double x=6.28318530718*i*target/48000.;
            feed.push48k(float(.17*std::sin(x)+.20*std::sin(2*x+.2)+.09*std::sin(3*x-.3)));
        }
        assert(feed.read(output));
        const auto a=tuner::estimate(output);
        if(a.midi!=midi || std::abs(a.cents-cents)>=2.5) std::printf("FAIL: %d %.1f => %d %.2f (%.3f Hz)\n",midi,cents,a.midi,a.cents,a.hz);
        assert(a.midi==midi && std::abs(a.cents-cents)<2.5);
        feed.clear(); assert(!feed.read(output));
    }
    puts("Tuner passed: 24 guitar/reference pitches within 2.5 cents, silence, noise, buffer wrap and reset.");
}
