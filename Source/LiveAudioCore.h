#pragma once
#include "Rack.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace live {
enum class Encoding { float32, unsigned8, pcm16, pcm24, pcm32 };

template<class T>
T read(const std::uint8_t* p) {
    T value;
    std::memcpy(&value, p, sizeof(T));
    return value;
}
template<class T>
void write(std::uint8_t* p, T value) {
    std::memcpy(p, &value, sizeof(T));
}
inline float decode(const std::uint8_t* p, Encoding format) {
    switch (format) {
        case Encoding::float32: {
            const auto value = read<float>(p);
            return std::isfinite(value) ? std::clamp(value, -4.f, 4.f) : 0.f;
        }
        case Encoding::unsigned8: return (static_cast<int>(p[0]) - 128) / 128.f;
        case Encoding::pcm16: return read<std::int16_t>(p) / 32768.f;
        case Encoding::pcm24: {
            const std::int32_t bits = p[0] | (p[1] << 8) | (p[2] << 16);
            const std::int32_t signedValue = bits >= 0x800000 ? bits - 0x1000000 : bits;
            return signedValue / 8388608.f;
        }
        case Encoding::pcm32: return static_cast<float>(read<std::int32_t>(p) / 2147483648.);
    }
    return 0;
}
inline void encode(std::uint8_t* p, Encoding format, float value) {
    const double x = std::isfinite(value) ? std::clamp<double>(value, -1., 1.) : 0.;
    switch (format) {
        case Encoding::float32: write(p, static_cast<float>(x)); break;
        case Encoding::unsigned8: *p = static_cast<std::uint8_t>(std::clamp(std::lround(x * 128) + 128, 0L, 255L)); break;
        case Encoding::pcm16: write(p, static_cast<std::int16_t>(std::clamp(std::lround(x * 32768), -32768L, 32767L))); break;
        case Encoding::pcm24: {
            const auto packed = static_cast<std::uint32_t>(std::clamp(std::lround(x * 8388608), -8388608L, 8388607L));
            for (int i = 0; i < 3; ++i) p[i] = static_cast<std::uint8_t>(packed >> (8 * i));
            break;
        }
        case Encoding::pcm32:
            write(p, static_cast<std::int32_t>(std::clamp(std::llround(x * 2147483648.), -2147483648LL, 2147483647LL)));
            break;
    }
}

// A single instrument input feeds both sides of the stereo rack.
inline void renderFrame(rack::Engine& engine, float input, std::uint8_t* target,
                        unsigned channels, unsigned bytes, Encoding type) {
    float samples[2]={input,input};
    float* pointers[]={samples,samples+1};
    engine.frame(pointers,pointers,channels>1 ? 2 : 1,0);
    for (unsigned c=0;c<channels;++c)
        encode(target+c*bytes,type,c<2 ? samples[c] : 0.f);
}

class InputQueue {
    static constexpr unsigned capacity = 65536;
    static constexpr unsigned mask = capacity - 1;
public:
    void configure(unsigned inputHz, unsigned outputHz, unsigned captureBuffer) {
        nominal = double(inputHz) / outputHz;
        capturePacket = std::clamp(captureBuffer, 4u, capacity / 4);
        desired = std::max(inputHz / 110, capturePacket);
        readIndex = writeIndex = queued = 0;
        phase = 0;
        ratio = nominal;
        average = desired;
        primed = false;
    }
    void push(float sample) {
        if (queued == capacity) discard(1);
        frames[writeIndex] = sample;
        writeIndex = (writeIndex + 1) & mask;
        ++queued;
    }
    void begin(unsigned outputFrames) {
        const auto needed = static_cast<unsigned>(outputFrames * nominal + 3);
        const auto preferred = std::min(capacity / 2, std::max(desired, needed + capturePacket));
        if (queued > preferred * 3) {
            discard(queued - preferred);
            phase = 0;
        }
        if (!primed && queued >= preferred) {
            primed = true;
            average = queued;
        }
        if (primed) {
            average += .02 * (queued - average);
            ratio = nominal * (1. + std::clamp((average - preferred) / (preferred * 140.), -.007, .007));
        }
    }
    float pop() {
        if (!primed) return 0;
        if (queued < 2 || queued <= static_cast<unsigned>(phase + ratio)) {
            discard(queued);
            primed = false;
            phase = 0;
            return 0;
        }
        const float a = frames[readIndex], b = frames[(readIndex + 1) & mask];
        const float result = a + static_cast<float>(phase) * (b - a);
        phase += ratio;
        const auto used = static_cast<unsigned>(phase);
        discard(used);
        phase -= used;
        return result;
    }
private:
    void discard(unsigned count) {
        readIndex = (readIndex + count) & mask;
        queued -= count;
    }
    std::array<float, capacity> frames{};
    unsigned desired{}, capturePacket{}, readIndex{}, writeIndex{}, queued{};
    double phase{}, nominal{1}, ratio{1}, average{};
    bool primed{};
};
} // namespace live

