#include "Rack.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
int main(int argc,char** argv) {
    auto p=rack::factory[2]; p[rack::Level]=.44;
    for(int n=0;n<18;++n) p[rack::slot(n)]=1;
    rack::Engine engine; engine.prepare(48000);
#ifdef STUMPWIZARD_MAC_PATCH_BAY
    auto invalid=rack::defaultPatch; invalid[0]=invalid[1];
    assert(!engine.setPatch(invalid));
    if(argc>1) {
        auto order=rack::defaultPatch;
        std::reverse(order.begin(),order.end());
        assert(engine.setPatch(order));
    }
#endif
    engine.controls(p);
    uint64_t digest=14695981039346656037ull;
    double energy=0;
    for(int k=0;k<48000;++k) {
        float l=.13f*std::sin(k*.017f)+.11f*std::sin(k*.119f);
        float r=.06f*std::sin(k*.018f);
        float x=0,y=0; float* in[]{&l,&r}; float* out[]{&x,&y};
        engine.frame(in,out,2,0);
        assert(std::isfinite(x) && std::isfinite(y));
        assert(std::abs(x)<5 && std::abs(y)<5);
        uint32_t v; std::memcpy(&v,&x,4); digest=(digest^v)*1099511628211ull;
        std::memcpy(&v,&y,4); digest=(digest^v)*1099511628211ull;
        energy+=x*x+y*y;
#ifdef STUMPWIZARD_MAC_PATCH_BAY
        if(argc>1 && k==24000) assert(engine.setPatch(rack::defaultPatch));
#endif
    }
    assert(energy>0.001);
    std::printf("%llu\n",(unsigned long long)digest);
}


