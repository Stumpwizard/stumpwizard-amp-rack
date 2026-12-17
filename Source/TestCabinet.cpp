// Compile this test by itself with STUMPWIZARD_STANDALONE.
#include "Plugin.cpp"
#define VERIFY(x) do {if(!(x)){std::printf("Failed line %d\n",__LINE__);return 1;}}while(0)
int main(){
    Controller ctl;
    constexpr int expected[]={1,0,2,2,3,5,0,2,6,7,2,8,9,10,2,2,3};
    auto selected=[&](){return rack::choice(ctl.getParamNormalized(rack::Cab),rack::cabOff);};
    VERIFY(selected()==1 && rack::cabOff==11);
    ctl.edit(rack::slot(13),1);
    for(int n=0;n<rack::ampCount;++n){
        ctl.edit(rack::Mic,.71);
        ctl.edit(rack::Level,.37);
        for(int c=0;c<=rack::cabOff;++c){
            ctl.selectModel(n);
            VERIFY(selected()==expected[n]);
            ctl.edit(rack::Cab,rack::cabValue(c));
            VERIFY(selected()==c);
            ctl.selectModel(n,true);
            VERIFY(selected()==c);
            VERIFY(ctl.getParamNormalized(rack::Mic)==.71 && ctl.getParamNormalized(rack::Level)==.37);
            VERIFY(ctl.getParamNormalized(rack::slot(13))==1);
        }
        ctl.recall(n);
        VERIFY(selected()==(n==rack::acoustic ? rack::cabOff : expected[n]));
    }
    rack::Engine engine;
    for(int sr:{44100,48000,96000}){
        engine.prepare(sr);
        double energies[rack::cabOff+1]{};
        for(int c=0;c<=rack::cabOff;++c){
            auto p=rack::factory[rack::acoustic];
            p[rack::Cab]=rack::cabValue(c);
            engine.reset();engine.controls(p);
            for(int i=0;i<10000;++i){
                float v=.1f*std::sin(.021f*i)+.04f*std::sin(1.1f*i);
                float* mono[]={&v};
                engine.frame(mono,mono,1,0);
                VERIFY(std::isfinite(v));
                energies[c]+=v*v;
            }
            VERIFY(energies[c]>.001);
            for(int j=0;j<c;++j) VERIFY(std::abs(energies[c]-energies[j])>.0001);
        }
    }
    std::puts("17 amp matches, 204 overrides, reset, presets and 12 distinct audio paths passed.");
}


