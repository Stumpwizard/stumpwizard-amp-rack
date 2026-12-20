#pragma once
#include "LiveAudioCore.h"
namespace live {
struct AsioFormat {
    Encoding encoding{};
    unsigned bytes{}, rightAlignedBits{};
    bool doubleFloat{};
};
inline float decodeAsio(const std::uint8_t* data, AsioFormat format) {
    if (format.doubleFloat) {
        const double x=read<double>(data);
        return std::isfinite(x)?static_cast<float>(std::clamp(x,-4.,4.)):0.f;
    }
    if (!format.rightAlignedBits) return decode(data,format.encoding);
    const auto range=1u<<(format.rightAlignedBits-1);
    const auto bits=read<std::uint32_t>(data)&(2*range-1);
    const auto signedValue=static_cast<int>(bits)-(bits&range?static_cast<int>(2*range):0);
    return static_cast<float>(signedValue)/range;
}
inline void encodeAsio(std::uint8_t* data, AsioFormat format, float x) {
    if (!format.doubleFloat && !format.rightAlignedBits) {
        encode(data,format.encoding,x); return;
    }
    const double v=std::isfinite(x)?std::clamp<double>(x,-1.,1.):0.;
    if (format.doubleFloat) {write(data,v);return;}
    const auto range=1l<<(format.rightAlignedBits-1);
    write(data,static_cast<std::int32_t>(std::clamp(std::lround(v*range),-range,range-1)));
}
}
