#pragma once
#include "LiveAudioCore.h"
#include <atomic>
#include "Tuner.h"

// AudioQueue converts the default devices to 48 kHz Float32. Separate
// callbacks exchange samples through a single-producer/single-consumer FIFO.
struct MacAudio {
    static constexpr unsigned frames=256, mask=8191;
    AudioQueueRef input{},output{};
    std::atomic<bool> running{false};
    std::atomic<unsigned> head{0},tail{0};
    std::atomic<float> peak{0};
    std::atomic<double> params[rack::Count]{};
    float fifo[mask+1]{};
    live::InputQueue queue;
    tuner::Feed tuningInput;
    rack::Engine engine;
    std::atomic<unsigned> patchSequence{0};
    std::atomic<int> patchSlots[20]{};
    MacAudio(){ publishPatch(rack::defaultPatch); }
    void publishPatch(const rack::PatchOrder& order) {
        if(!rack::validPatch(order)) return;
        ++patchSequence;
        for(unsigned i=0;i<order.size();++i) patchSlots[i]=order[i];
        ++patchSequence;
    }
    void readPatch() {
        const unsigned before=patchSequence.load();
        if(before&1u) return;
        rack::PatchOrder snapshot{};
        for(unsigned i=0;i<snapshot.size();++i) snapshot[i]=patchSlots[i].load();
        if(before==patchSequence.load()) engine.setPatch(snapshot);
    }
    ~MacAudio(){ stop(); }
    void stop(){
        running=false;
        if(input) AudioQueueDispose(input,true);
        if(output) AudioQueueDispose(output,true);
        input=output=nullptr;
        head=tail=0; tuningInput.clear();
        peak=0;
    }
    static void capture(void* ctx,AudioQueueRef q,AudioQueueBufferRef buf,
                        const AudioTimeStamp*,uint32_t,const AudioStreamPacketDescription*){
        auto& self=*static_cast<MacAudio*>(ctx);
        if(!self.running) return;
        unsigned w=self.head.load(),r=self.tail.load();
        auto data=static_cast<float*>(buf->mAudioData);
        float level=0;
        for(unsigned i=0;i<buf->mAudioDataByteSize/sizeof(float);++i){
            float x=std::isfinite(data[i]) ? data[i] : 0;
            self.tuningInput.push48k(x);
            if(w-r<=mask) self.fifo[w++ & mask]=x;
            level=std::max(level,std::abs(x));
        }
        self.head=w;
        self.peak=std::max(level,self.peak.load()*.93f);
        if(self.running && AudioQueueEnqueueBuffer(q,buf,0,nullptr)) self.running=false;
    }
    static void render(void* ctx,AudioQueueRef q,AudioQueueBufferRef buf){
        auto& self=*static_cast<MacAudio*>(ctx);
        if(!self.running) return;
        unsigned r=self.tail.load(),w=self.head.load();
        while(r!=w) self.queue.push(self.fifo[r++ & mask]);
        self.tail=r;
        rack::Values values;
        for(int i=0;i<rack::Count;++i) values[i]=self.params[i].load(std::memory_order_relaxed);
        self.readPatch();
        self.engine.controls(values);
        self.queue.begin(frames);
        auto data=static_cast<uint8_t*>(buf->mAudioData);
        for(unsigned i=0;i<frames;++i)
            live::renderFrame(self.engine,self.queue.pop(),data+8*i,2,4,live::Encoding::float32);
        buf->mAudioDataByteSize=frames*8;
        if(self.running && AudioQueueEnqueueBuffer(q,buf,0,nullptr)) self.running=false;
    }
    int start(){
        stop();
        queue.configure(48000,48000,frames);
        try { engine.prepare(48000); } catch (...) { return -108; }
        // Linear PCM, native float + packed, one frame per packet.
        AudioStreamBasicDescription in{48000,0x6c70636d,9,4,1,4,1,32,0};
        AudioStreamBasicDescription out{48000,0x6c70636d,9,8,1,8,2,32,0};
        int err=AudioQueueNewInput(&in,capture,this,nullptr,nullptr,0,&input);
        if(!err) err=AudioQueueNewOutput(&out,render,this,nullptr,nullptr,0,&output);
        for(int i=0;!err && i<3;++i){
            AudioQueueBufferRef b{};
            err=AudioQueueAllocateBuffer(input,frames*4,&b);
            if(!err) err=AudioQueueEnqueueBuffer(input,b,0,nullptr);
            if(!err) err=AudioQueueAllocateBuffer(output,frames*8,&b);
            if(!err){
                std::memset(b->mAudioData,0,frames*8);
                b->mAudioDataByteSize=frames*8;
                err=AudioQueueEnqueueBuffer(output,b,0,nullptr);
            }
        }
        running=!err;
        if(!err) err=AudioQueueStart(input,nullptr);
        if(!err) err=AudioQueueStart(output,nullptr);
        if(err) stop();
        return err;
    }
};
