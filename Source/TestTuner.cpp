#include "Mac/Tuner.h"
#include <cstdio>
#ifdef NDEBUG
#undef NDEBUG
#endif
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
    for(unsigned tick:{50u,80u}){
        tuner::Tracker intermittent;
        int locks=0;
        tuner::Reading last{};
        for(int i=0;i<40;++i){
            auto sample=i%5==4?tuner::Pitch{}:tuner::Pitch{110.,double(i%3-1)*3.,45};
            auto next=intermittent.update(sample,tick);
            if(next.tuned && !last.tuned) ++locks;
            last=next;
        }
        if(locks!=1 || !last.tuned){
            std::printf("FAILED intermittent A: %s, %d locks at %u ms\n",last.guidance(true),locks,tick);
            return 1;
        }
        tuner::Tracker sweep;
        for(int cents:{-24,-12,0,12,24}){
            auto r=sweep.update({110.,double(cents),45},tick);
            assert(!r.tuned && (r.midi<0 || r.step!=0));
        }
        tuner::Tracker tracker;
        auto play=[&](int note,double cents){
            return tracker.update({440.*std::pow(2.,(note-69+cents/100.)/12.),cents,note},tick);
        };
        assert(play(40,-22).midi==-1);
        assert(play(40,-20).midi==-1);
        auto reading=play(40,-21);
        assert(reading.midi==40 && reading.step==-2 && !reading.tuned);
        for(unsigned ms=0;ms<8000;ms+=tick){
            reading=tracker.update({},tick);
            assert(reading.midi==40 && reading.step==-2 && !reading.tuned);
        }
        assert(play(52,0).midi==40 && play(52,0).midi==40);
        for(int i=0;i<2;++i) assert(!play(40,1).tuned);
        int confirmations=0;
        for(int i=0;i<80;++i){
            auto next=play(40,i%2?-3.:3.);
            if(next.tuned && !reading.tuned) ++confirmations;
            reading=next;
        }
        assert(confirmations==1 && reading.tuned && reading.step==0);
        assert(tracker.update({},tick).tuned);
        assert(play(45,-20).midi==40 && play(45,-19).midi==40);
        reading=play(45,-20);
        assert(reading.midi==45 && reading.step==-2 && !reading.tuned);
        for(int i=0;i<18;++i) reading=play(45,20);
        assert(reading.step==2 && !reading.tuned);
        for(int i=0;i<30;++i) reading=play(45,0);
        assert(reading.tuned && reading.step==0);
        for(int i=0;i<8;++i) assert(play(i%2?46:45,i%2?-49:49).midi==45);
        assert(!tracker.poll(tuner::Feed{},false,tick).tuned);
        tuner::Feed feed;
        for(int note:{40,45,50,55,59,64}){
            const double hz=440.*std::pow(2.,(note-69)/12.);
            for(unsigned frame=0;frame<20;++frame){
                for(unsigned i=0;i<48*tick;++i){
                    double t=(frame*48*tick+i)/48000.;
                    double phase=6.28318530718*hz*t;
                    rng=rng*1664525u+1013904223u;
                    feed.push48k(float(.25*std::exp(-2*t)*(std::sin(phase)+.65*std::sin(2*phase))+
                                       (int(rng>>16)-32768)*.00000012));
                }
                reading=tracker.poll(feed,true,tick);
                if(frame>=6) assert(reading.midi==note && reading.step==0 && reading.tuned);
                if(frame==19) assert(reading.tuned);
            }
        }
        for(unsigned elapsed=0;elapsed<1800;elapsed+=tick) reading=tracker.poll(feed,true,tick);
        assert(reading.midi==-1);
        assert(tracker.poll(feed,false,tick).midi==-1);
    }
    puts("Intermittent pitch, held pitch and three-reading lock passed.");
    puts("Both display rates passed jitter, octave glitches, boundary drift, dropout, string changes and noisy decays.");
    puts("Tuner passed: 24 guitar/reference pitches within 2.5 cents, silence, noise, buffer wrap and reset.");
}
