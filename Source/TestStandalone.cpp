// Offline test of the standalone render path. No audio devices are opened.
#include "LiveAudioCore.h"
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::printf("Failed line %d\n",__LINE__); return 1; } } while(0)
int main() {
    using namespace live;
    rack::Engine engine;
    for (int sr : {44100,48000,96000}) {
        engine.prepare(sr);
        for (int n=0;n<rack::ampCount;++n) {
            auto p=rack::defaults;
            std::copy_n(rack::factory[n].begin(),rack::Bypass,p.begin());
            CHECK(rack::choice(p[rack::Amp],rack::ampCount-1)==n);
            for (int mode=0;mode<4;++mode) {
                const int channels=mode==0 ? 1 : mode==3 ? 6 : 2;
                p[rack::slot(8)]=p[rack::slot(15)]=mode>=2;
                p[rack::slot(16)]=mode==3;
                p[rack::slot(16)+1]=0;
                p[rack::slot(16)+3]=1;
                engine.reset();
                engine.controls(p);
                float peak=0, spread=0;
                for (int i=0;i<sr/4;++i) {
                    float x=.12f*std::sin(2*rack::pi*221*i/sr);
                    float out[7]={0,0,1,1,1,1,1};
                    renderFrame(engine,x,reinterpret_cast<std::uint8_t*>(out),channels,4,Encoding::float32);
                    peak=std::max(peak,std::abs(out[0]));
                    spread=std::max(spread,std::abs(out[0]-out[1]));
                    CHECK(out[6]==1);
                    if (channels==6) CHECK(!out[2]&&!out[3]&&!out[4]&&!out[5]);
                }
                CHECK(peak>.001);
                if (mode==2) CHECK(spread>.001);
                if (mode==1 || mode==3) CHECK(spread<.00001);
            }
        }
        std::printf("%d Hz passed all eight presets, mono, stereo, width and extra channel silence\n",sr);
    }
}
