#include "AsioSamples.h"
#include <cassert>
#include <limits>
#include <cstdio>
int main() {
    using namespace live;
    std::uint8_t buf[16]{};
    const AsioFormat formats[]={{Encoding::pcm16,2},{Encoding::pcm24,3},{Encoding::pcm32,4},
        {Encoding::float32,4},{Encoding::float32,8,0,true},{Encoding::pcm32,4,16},
        {Encoding::pcm32,4,18},{Encoding::pcm32,4,20},{Encoding::pcm32,4,24}};
    for (auto f:formats) {
        buf[f.bytes]=0x9b;
        for (float x:{-1.f,-.75f,-.25f,0.f,.25f,.75f,1.f}) {
            encodeAsio(buf,f,x);
            assert(std::abs(decodeAsio(buf,f)-x)<=.00004f);
            assert(buf[f.bytes]==0x9b);
        }
        encodeAsio(buf,f,std::numeric_limits<float>::quiet_NaN());
        assert(decodeAsio(buf,f)==0.f);
    }
    write(buf,std::uint32_t(0x0000c000));
    assert(decodeAsio(buf,{Encoding::pcm32,4,16})==-0.5f);
    encodeAsio(buf,{Encoding::pcm32,4,16},-0.5f);
    assert(read<std::uint32_t>(buf)==0xffffc000u);
    std::puts("Nine ASIO PCM/float formats passed clipping, silence, sample bounds and round trips.");
}
