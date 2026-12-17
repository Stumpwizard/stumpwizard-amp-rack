#include "Rack.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "Resources.h"
#ifdef STUMPWIZARD_STANDALONE
#include "WindowsLive.h"
#endif
#endif
#ifdef SW_STANDALONE_AMPS
#include "CustomPresets.h"
#endif
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

using namespace Steinberg;
using namespace Steinberg::Vst;
#ifdef __APPLE__
IPlugView* makeMacEditor(IEditController*);
#endif

namespace {
DECLARE_UID(processorId, 0x7B3EE9FA, 0xAD064D6E, 0xBD1FCE11, 0xA5E20D3B)
DECLARE_UID(controllerId, 0xA27D17F3, 0xC8F340DE, 0x8F6D192A, 0x1149E643)
constexpr char product[] = "Stumpwizards Guitar Toy Box";
constexpr char vendor[] = "Stumpwizard Studios";
constexpr char version[] = "1.4.0";

bool matches(const char* a, const char* b) { return a && b && std::memcmp(a, b, 16) == 0; }

template<class T>
tresult offer(T* self, void** object) {
    *object = self;
    self->addRef();
    return kResultOk;
}

template<class T>
struct Counted {
    uint32 retain() { return ++refs; }
    uint32 drop(T* self) {
        const auto left = --refs;
        if (!left) delete self;
        return left;
    }
    std::atomic<uint32> refs{1};
};

template<size_t N>
void utf16(TChar (&out)[N], const char* text) {
    std::fill_n(out, N, 0);
    for (size_t i = 0; i + 1 < N && text[i]; ++i) out[i] = static_cast<TChar>(text[i]);
}

struct Scale {
    double start, span;
    const char* unit;
    bool squared=false, timeConstant=false;
};
Scale scaleFor(int id) {
    using rack::slot;
    switch(id) {
    case rack::GateAttack: return {0.1,49.9, "ms"};
    case rack::GateHold: return {0,300, "ms"};
    case rack::CompAttack: return {0.1,99.9, "ms"};
    case rack::CompRelease: return {5,995, "ms"};
    case rack::CompMix: return {0,100, "%"};
    case rack::DriveLevel: return {-18,36, "dB"};
    case rack::WahBase: return {100,900, "Hz"};
    case rack::WahRes: return {0,100, "%"};
    case rack::EqLow: return {50,450, "Hz"};
    case rack::EqHigh: return {1000,8000, "Hz"};
    case rack::EssAttack: return {0.1,19.9, "ms"};
    case rack::EssRelease: return {5,295, "ms"};
    case rack::PitchWindow: return {20,60, "ms"};
    case rack::ChorusDelay: return {9,26, "ms"};
    case rack::ChorusSpread: return {0,180, "deg"};
    case rack::FlangeDepth: return {0,100, "%"};
    case rack::FlangeDelay: return {0.5,9.5, "ms"};
    case rack::PhaseDepth: return {0,100, "%"};
    case rack::PhaseCenter: return {200,2800, "Hz"};
    case rack::VibShape: return {0,100, "%"};
    case rack::TremSpread: return {0,180, "deg"};
    case rack::DelayLow: return {0,800, "Hz"};
    case rack::DelayHigh: return {1000,19000, "Hz"};
    case rack::TapeTone: return {600,7000, "Hz"};
    case rack::TapeWow: return {0,100, "%"};
    case rack::TapeSat: return {0,100, "%"};
    case rack::VerbPre: return {0,200, "ms"};
    case rack::VerbLow: return {0,800, "Hz"};
    case slot(0)+2: return {12,-11.5,"ms",false,true};
    case slot(3)+1: return {0,32,"dB"};
    case slot(3)+2: return {9,-8.5,"ms",false,true};
    case slot(8)+2: return {0,8,"ms"};
    case slot(9)+2: return {0,84,"%"};
    case slot(10)+2: return {0,72,"%"};
    case slot(11)+2: return {0,5,"ms"};
    case slot(15)+1: return {.45,.49,"s"};
    case slot(17)+2: return {10,-9.6,"ms",false,true};
    case slot(0)+1: return {-80,65,"dB"};
    case slot(1)+1: return {-48,48,"dB"};
    case slot(1)+2: return {1,19,":1"};
    case slot(1)+3: case slot(17)+3: return {0,18,"dB"};
    case slot(2)+1: return {0,36,"dB"};
    case slot(2)+2: return {500,10500,"Hz"};
    case slot(4)+1: case slot(4)+2: case slot(4)+3: return {-12,24,"dB"};
    case slot(5)+1: return {-54,48,"dB"};
    case slot(5)+2: return {2500,6500,"Hz"};
    case slot(6)+1: return {800,6400,"Hz"};
    case slot(6)+2: return {0,30,"dB"};
    case slot(7)+1: return {-12,24,"st"};
    case slot(7)+2: return {-50,100,"ct"};
    case slot(8)+1: case slot(9)+1: case slot(10)+1: return {.05,5,"Hz",true};
    case slot(11)+1: case slot(12)+1: return {.05,14,"Hz",true};
    case slot(13)+1: case slot(14)+1: return {20,980,"ms"};
    case slot(13)+2: case slot(14)+2: return {0,80,"%"};
    case slot(16)+1: return {0,200,"%"};
    case slot(16)+2: return {20,380,"Hz"};
    case slot(17)+1: return {-18,18,"dB"};
    default: return {0,100,"%"};
    }
}

struct State {
    uint32 magic{0x31415246};
    uint32 revision{4};
    rack::Values values{};
};
static_assert(sizeof(State) == 8 + sizeof(rack::Values));

tresult readState(IBStream* stream, rack::Values& values) {
    State state;
    int32 done{};
    if (!stream || stream->read(&state, 8, &done) != kResultOk ||
        done != 8 || state.magic != State{}.magic || (state.revision < 1 || state.revision > 4)) return kResultFalse;
    state.values = rack::defaults;
    const int32 bytes = (state.revision == 1 ? 11 : state.revision == 2 ? 84 : state.revision == 3 ? 85 : rack::Count)*sizeof(double);
    if (stream->read(state.values.data(), bytes, &done) != kResultOk || done != bytes) return kResultFalse;
    for (size_t i = 0; i < values.size(); ++i) values[i] = rack::clamp(state.values[i]);
    if (state.revision < 3)
        values[rack::Amp]=rack::modelValue(rack::choice(values[rack::Amp],4));
    return kResultOk;
}

tresult writeState(IBStream* stream, const rack::Values& values) {
    if (!stream) return kInvalidArgument;
    State state;
    state.values = values;
    int32 done{};
    return stream->write(&state, sizeof(state), &done) == kResultOk && done == sizeof(state)
        ? kResultOk : kResultFalse;
}

struct Automation {
    IParamValueQueue* queue{};
    int32 next{}, offset{}, previousOffset{-1};
    double value{}, previousValue{};
    bool discrete{};

    void advance() {
        if (next >= queue->getPointCount() || queue->getPoint(next++, offset, value) != kResultOk)
            offset = std::numeric_limits<int32>::max();
    }
    double at(int32 sample) {
        while (offset <= sample) {
            previousOffset = offset;
            previousValue = rack::clamp(value);
            advance();
        }
        if (discrete || offset == std::numeric_limits<int32>::max()) return previousValue;
        const double fraction = double(sample - previousOffset) / double(offset - previousOffset);
        return previousValue + fraction * (rack::clamp(value) - previousValue);
    }
};

class Processor final : public IComponent, public IAudioProcessor, public IProcessContextRequirements {
public:
    tresult PLUGIN_API queryInterface(const TUID iid, void** object) override {
        if (!object) return kInvalidArgument;
        *object = nullptr;
        if (matches(iid, IComponent_iid) || matches(iid, IPluginBase_iid) || matches(iid, FUnknown_iid))
            return offer(static_cast<IComponent*>(this), object);
        if (matches(iid, IAudioProcessor_iid)) return offer(static_cast<IAudioProcessor*>(this), object);
        if (matches(iid, IProcessContextRequirements_iid))
            return offer(static_cast<IProcessContextRequirements*>(this), object);
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return refs.retain(); }
    uint32 PLUGIN_API release() override { return refs.drop(this); }
    tresult PLUGIN_API initialize(FUnknown*) override { return kResultOk; }
    tresult PLUGIN_API terminate() override { return kResultOk; }
    tresult PLUGIN_API getControllerClassId(TUID out) override {
        std::memcpy(out, controllerId, sizeof(TUID));
        return kResultOk;
    }
    tresult PLUGIN_API setIoMode(IoMode) override { return kResultOk; }
    int32 PLUGIN_API getBusCount(MediaType media, BusDirection direction) override {
        return media == kAudio && (direction == kInput || direction == kOutput) ? 1 : 0;
    }
    tresult PLUGIN_API getBusInfo(MediaType media, BusDirection direction, int32 index, BusInfo& bus) override {
        if (index != 0 || getBusCount(media, direction) == 0) return kInvalidArgument;
        bus = {};
        bus.mediaType = media;
        bus.direction = direction;
        bus.channelCount = channelCount();
        utf16(bus.name, direction == kInput ? "Guitar In" : "Amp Out");
        bus.busType = kMain;
        bus.flags = BusInfo::kDefaultActive;
        return kResultOk;
    }
    tresult PLUGIN_API getRoutingInfo(RoutingInfo& in, RoutingInfo& out) override {
        if (in.mediaType != kAudio || in.busIndex != 0 || in.channel < -1 || in.channel >= channelCount())
            return kResultFalse;
        out = in;
        return kResultOk;
    }
    tresult PLUGIN_API activateBus(MediaType media, BusDirection dir, int32 index, TBool) override {
        return index == 0 && getBusCount(media, dir) ? kResultOk : kInvalidArgument;
    }
    tresult PLUGIN_API setActive(TBool state) override {
        if (state) engine.reset();
        return kResultOk;
    }
    tresult PLUGIN_API setState(IBStream* stream) override {
        rack::Values values;
        const auto result = readState(stream, values);
        if (result == kResultOk) {
            for (size_t i = 0; i < values.size(); ++i) parameters[i].store(values[i], std::memory_order_relaxed);
            stateChanged.store(true, std::memory_order_release);
        }
        return result;
    }
    tresult PLUGIN_API getState(IBStream* stream) override {
        return writeState(stream, snapshot());
    }
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in, int32 nIn, SpeakerArrangement* out, int32 nOut) override {
        if (nIn != 1 || nOut != 1 || !in || !out || *in != *out) return kResultFalse;
        if (*in != SpeakerArr::kMono && *in != SpeakerArr::kStereo) return kResultFalse;
        arrangement = *in;
        return kResultOk;
    }
    tresult PLUGIN_API getBusArrangement(BusDirection dir, int32 index, SpeakerArrangement& out) override {
        if (index != 0 || getBusCount(kAudio, dir) == 0) return kInvalidArgument;
        out = arrangement;
        return kResultOk;
    }
    tresult PLUGIN_API canProcessSampleSize(int32 size) override {
        return size == kSample32 || size == kSample64 ? kResultOk : kResultFalse;
    }
    uint32 PLUGIN_API getLatencySamples() override { return rack::Engine::latency; }
    uint32 PLUGIN_API getTailSamples() override { return static_cast<uint32>(sampleRate * 48.0); }
    uint32 PLUGIN_API getProcessContextRequirements() override { return 0; }
    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) override {
        if (!std::isfinite(setup.sampleRate) || setup.sampleRate < 1000 || setup.sampleRate > 2000000)
            return kInvalidArgument;
        sampleRate = setup.sampleRate;
        engine.prepare(sampleRate);
        return canProcessSampleSize(setup.symbolicSampleSize);
    }
    tresult PLUGIN_API setProcessing(TBool state) override {
        if (state) engine.reset();
        return kResultOk;
    }
    tresult PLUGIN_API process(ProcessData& data) override {
        if (stateChanged.exchange(false, std::memory_order_acquire)) engine.reset();
        auto values = snapshot();
        std::array<Automation, rack::Count> automation{};
        auto* changes = data.inputParameterChanges;
        if (changes) {
            for (int32 i = 0; i < changes->getParameterCount(); ++i) {
                auto* queue = changes->getParameterData(i);
                if (!queue || queue->getParameterId() >= rack::Count) continue;
                const auto id = queue->getParameterId();
                auto& entry = automation[id];
                entry = {queue, 0, 0, -1, 0, values[id], rack::steps(id) != 0};
                entry.advance();
            }
        }
        if (data.numSamples <= 0 || data.numOutputs <= 0 || data.numInputs <= 0) {
            for (unsigned i = 0; i < rack::Count; ++i) {
                auto* queue = automation[i].queue;
                int32 offset{};
                ParamValue value{};
                if (queue && queue->getPointCount() > 0 &&
                    queue->getPoint(queue->getPointCount() - 1, offset, value) == kResultOk)
                    parameters[i].store(rack::clamp(value), std::memory_order_relaxed);
            }
            return kResultOk;
        }
        if (!data.inputs || !data.outputs || data.numInputs != 1 || data.numOutputs != 1 ||
            data.inputs[0].numChannels != channelCount() || data.outputs[0].numChannels != channelCount())
            return kInvalidArgument;
#if defined(__SSE__) || defined(_M_X64)
        const unsigned previous = _mm_getcsr();
        _mm_setcsr(previous | 0x8040);
#elif defined(__aarch64__)
        unsigned long previous;
        asm volatile("mrs %0, fpcr" : "=r"(previous));
        asm volatile("msr fpcr, %0" :: "r"(previous | (1ul<<24)));
#endif
        tresult result = kInvalidArgument;
        if (data.symbolicSampleSize == kSample32)
            result = render(data, data.inputs[0].channelBuffers32, data.outputs[0].channelBuffers32, values, automation);
        else if (data.symbolicSampleSize == kSample64)
            result = render(data, data.inputs[0].channelBuffers64, data.outputs[0].channelBuffers64, values, automation);
#if defined(__SSE__) || defined(_M_X64)
        _mm_setcsr(previous);
#elif defined(__aarch64__)
        asm volatile("msr fpcr, %0" :: "r"(previous));
#endif
        if (result == kResultOk) {
            for (unsigned i = 0; i < rack::Count; ++i)
                if (automation[i].queue) parameters[i].store(values[i], std::memory_order_relaxed);
        }
        return result;
    }
    Processor() {
        for (size_t i = 0; i < rack::defaults.size(); ++i) parameters[i].store(rack::defaults[i]);
        engine.prepare(sampleRate);
    }

private:
    int channelCount() const { return arrangement == SpeakerArr::kMono ? 1 : 2; }
    rack::Values snapshot() const {
        rack::Values values{};
        for (size_t i = 0; i < values.size(); ++i) values[i] = parameters[i].load(std::memory_order_relaxed);
        return values;
    }

    template<class T>
    tresult render(ProcessData& data, T** input, T** output, rack::Values& values,
                   std::array<Automation, rack::Count>& automation) {
        if (!input || !output) return kInvalidArgument;
        const int count = channelCount();
        for (int c = 0; c < count; ++c) if (!input[c] || !output[c]) return kInvalidArgument;
        const auto activeInputs = (uint64(1) << count) - 1;
        const auto silence = data.inputs[0].silenceFlags & activeInputs;
        std::array<Automation*, rack::Count> active{};
        std::array<unsigned, rack::Count> ids{};
        unsigned length = 0;
        for (unsigned i = 0; i < rack::Count; ++i) {
            if (automation[i].queue) {
                active[length] = &automation[i];
                ids[length++] = i;
            }
        }
        engine.controls(values);
        auto outputSilence = activeInputs;
        for (int32 s = 0; s < data.numSamples; ++s) {
            for (unsigned i = 0; i < length; ++i) values[ids[i]] = active[i]->at(s);
            if (length) engine.controls(values);
            T samples[2] = {};
            T* samplePtr[] = {&samples[0], &samples[1]};
            for (int c = 0; c < count; ++c) if ((silence & (uint64(1) << c)) == 0) samples[c] = input[c][s];
            engine.frame(samplePtr, samplePtr, count, 0);
            for (int c = 0; c < count; ++c) {
                output[c][s] = samples[c];
                if (samples[c] != T{}) outputSilence &= ~(uint64(1) << c);
            }
        }
        data.outputs[0].silenceFlags = outputSilence;
        return kResultOk;
    }
    Counted<Processor> refs;
    std::array<std::atomic<double>, rack::Count> parameters{};
    std::atomic<bool> stateChanged{false};
    SpeakerArrangement arrangement{SpeakerArr::kStereo};
    double sampleRate{44100.};
    rack::Engine engine;
};

class Controller final : public IEditController {
public:
    ~Controller() { setComponentHandler(nullptr); }
    tresult PLUGIN_API queryInterface(const TUID iid, void** object) override {
        if (!object) return kInvalidArgument;
        *object = nullptr;
        if (matches(iid, IEditController_iid) || matches(iid, IPluginBase_iid) || matches(iid, FUnknown_iid))
            return offer(static_cast<IEditController*>(this), object);
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return refs.retain(); }
    uint32 PLUGIN_API release() override { return refs.drop(this); }
    tresult PLUGIN_API initialize(FUnknown*) override { return kResultOk; }
    tresult PLUGIN_API terminate() override { return setComponentHandler(nullptr); }
    tresult PLUGIN_API setComponentState(IBStream* stream) override { return readState(stream, values); }
    tresult PLUGIN_API setState(IBStream*) override { return kNotImplemented; }
    tresult PLUGIN_API getState(IBStream*) override { return kNotImplemented; }
    int32 PLUGIN_API getParameterCount() override { return rack::Count; }
    tresult PLUGIN_API getParameterInfo(int32 index, ParameterInfo& info) override {
        if (index < 0 || index >= rack::Count) return kInvalidArgument;
        info = {};
        info.id = static_cast<ParamID>(index);
        utf16(info.title, rack::names[index]);
        utf16(info.shortTitle, rack::names[index]);
        if (index == rack::Input || index == rack::Level) utf16(info.units, "dB");
        else if (!rack::steps(index)) utf16(info.units, scaleFor(index).unit);
        info.stepCount = rack::steps(index);
        info.defaultNormalizedValue = rack::defaults[index];
        info.unitId = 0;
        info.flags = ParameterInfo::kCanAutomate;
        if (index == rack::Bypass) info.flags |= ParameterInfo::kIsBypass;
        if (index == rack::Amp || index == rack::Cab) info.flags |= ParameterInfo::kIsList;
        return kResultOk;
    }
    tresult PLUGIN_API getParamStringByValue(ParamID id, ParamValue value, String128 text) override {
        if (id >= rack::Count || !text) return kInvalidArgument;
        char buffer[64]{};
        format(id, value, buffer, sizeof(buffer));
        std::fill_n(text, 128, 0);
        for (size_t i = 0; buffer[i]; ++i) text[i] = static_cast<TChar>(buffer[i]);
        return kResultOk;
    }
    tresult PLUGIN_API getParamValueByString(ParamID id, TChar* text, ParamValue& value) override {
        if (id >= rack::Count || !text) return kInvalidArgument;
        char buffer[128]{};
        for (size_t i = 0; i + 1 < sizeof(buffer) && text[i]; ++i) {
            if (text[i] > 127) return kResultFalse;
            buffer[i] = static_cast<char>(text[i]);
        }
        if (rack::steps(id)) {
            char candidate[64];
            const int last = rack::steps(id);
            for (int i = 0; i <= last; ++i) {
                format(id, double(i) / last, candidate, sizeof(candidate));
                if (std::strcmp(candidate, buffer) == 0) {
                    value = double(i) / last;
                    return kResultOk;
                }
            }
            return kResultFalse;
        }
        char* end{};
        const auto plain = std::strtod(buffer, &end);
        if (end == buffer || !std::isfinite(plain)) return kResultFalse;
        while (*end == ' ') ++end;
        if (*end && std::strcmp(end, "dB") != 0 && std::strcmp(end, scaleFor(id).unit) != 0) return kResultFalse;
        value = plainParamToNormalized(id, plain);
        return kResultOk;
    }
    ParamValue PLUGIN_API normalizedParamToPlain(ParamID id, ParamValue value) override {
        value = rack::clamp(value);
        if (id == rack::Input || id == rack::Level) return (value - .5) * (id == rack::Input ? 36. : 48.);
        if (rack::steps(id)) return rack::choice(value, rack::steps(id));
        const auto scale=scaleFor(id);
        double plain=scale.start+scale.span*(scale.squared ? value*value : value);
        if (scale.timeConstant) return 1000/(2*rack::pi*plain);
        // Nominal RT60 at the mean reverb loop length.
        if (id==rack::slot(15)+1) return -.038*std::log(1000.)/std::log(plain);
        return plain;
    }
    ParamValue PLUGIN_API plainParamToNormalized(ParamID id, ParamValue value) override {
        if (id == rack::Input || id == rack::Level)
            return rack::clamp(value / (id == rack::Input ? 36. : 48.) + .5);
        if (rack::steps(id)) return rack::clamp(value / rack::steps(id));
        const auto scale=scaleFor(id);
        if (scale.timeConstant) value=1000/(2*rack::pi*std::max(.001,value));
        if (id==rack::slot(15)+1) value=std::exp(-.038*std::log(1000.)/std::max(.001,value));
        double n=rack::clamp((value-scale.start)/scale.span);
        return scale.squared ? std::sqrt(n) : n;
    }
    ParamValue PLUGIN_API getParamNormalized(ParamID id) override { return id < rack::Count ? values[id] : 0; }
    tresult PLUGIN_API setParamNormalized(ParamID id, ParamValue value) override {
        if (id >= rack::Count) return kInvalidArgument;
        values[id] = rack::steps(id) ? double(rack::choice(value, rack::steps(id))) / rack::steps(id) : rack::clamp(value);
        return kResultOk;
    }
    tresult PLUGIN_API setComponentHandler(IComponentHandler* next) override {
        if (next) next->addRef();
        if (handler) handler->release();
        handler = next;
        return kResultOk;
    }
    IPlugView* PLUGIN_API createView(FIDString name) override;

    void begin(ParamID id) { if (handler) handler->beginEdit(id); }
    void change(ParamID id, double value) {
        setParamNormalized(id, value);
        if (handler) handler->performEdit(id, values[id]);
    }
    void end(ParamID id) { if (handler) handler->endEdit(id); }
    void edit(ParamID id, double value) { begin(id); change(id, value); end(id); }
#ifdef SW_STANDALONE_AMPS
    rack::CustomBank custom;
    bool preferCustom=false;
    int presetSelection() const {
        const int n=rack::choice(values[rack::Amp],rack::ampCount-1);
        const bool saved=custom.has(n) && rack::CustomBank::matches(values,custom.slots[n]);
        if(saved && preferCustom) return n+rack::ampCount;
        if(rack::CustomBank::matches(values,rack::factory[n])) return n;
        return saved?n+rack::ampCount:rack::CustomBank::unsaved;
    }
    bool choosePreset(int command,rack::CustomBank::Confirm confirm=nullptr,void* context=nullptr){
        if(command==rack::CustomBank::saveCommand){
            int n=rack::choice(values[rack::Amp],rack::ampCount-1);
            rack::CustomBank::Record existing{};
            const bool replace=custom.has(n) || rack::CustomBank::transfer(n,existing,false);
            if(replace){
                if(!confirm) return false;
                if(!confirm(n,context)) return true; // Cancel leaves both the live edits and saved copy intact.
            }
            if(!custom.save(n,values,replace)) return false;
            preferCustom=true;
        }else if(command>=0 && command<rack::ampCount) recall(command);
        else if(command>=rack::ampCount && command<2*rack::ampCount){
            const int n=command-rack::ampCount;
            if(!custom.has(n)) return false;
            memory[rack::choice(values[rack::Amp],rack::ampCount-1)]=values;
            edit(rack::Amp,rack::modelValue(n));
            for(int key:rack::savedKeys) edit(key,custom.slots[n][key]);
            memory[n]=values;
            preferCustom=true;
        }
        return true;
    }
    std::array<rack::Values,rack::ampCount> memory=rack::factory;
    void selectModel(int n,bool reset=false){
        preferCustom=false;
        const int old=rack::choice(values[rack::Amp],rack::ampCount-1);
        memory[old]=values;
        if(reset) memory[n]=rack::factory[n];
        edit(rack::Amp,rack::modelValue(n));
        if(!reset) edit(rack::Cab,rack::cabValue(rack::pairedCab[n]));
        for(int i=0;i<rack::Count;++i)
            if(rack::ampControl(i)) edit(i,memory[n][i]);
    }
#endif
    void recall(int preset) {
        IComponentHandler2* group{};
        if (handler) handler->queryInterface(IComponentHandler2_iid, reinterpret_cast<void**>(&group));
        const bool grouped = group && group->startGroupEdit() == kResultOk;
#ifdef SW_STANDALONE_AMPS
        selectModel(preset,true);
        for(int id:{rack::Cab,rack::Input,rack::Mic,rack::Level}) edit(id,rack::factory[preset][id]);
#else
        for (unsigned id = 0; id < rack::Bypass; ++id) edit(id, rack::factory[preset][id]);
        if (preset==rack::deluxe) edit(rack::Spring,rack::defaults[rack::Spring]);
 #endif
        if (grouped) group->finishGroupEdit();
        if (group) group->release();
    }
    void format(ParamID id, ParamValue value, char* out, size_t size) {
        if (id == rack::Amp) std::snprintf(out, size, "%s", rack::amps[rack::choice(value, rack::ampCount-1)]);
        else if (id == rack::Cab) std::snprintf(out, size, "%s", rack::cabs[rack::choice(value, rack::cabOff)]);
        else if (rack::steps(id) == 1) std::snprintf(out, size, "%s", value >= .5 ? "On" : "Off");
        else if (id == rack::Input || id == rack::Level)
            std::snprintf(out, size, "%+.1f dB", normalizedParamToPlain(id, value));
        else {
            const auto scale=scaleFor(id);
            std::snprintf(out,size,(scale.squared || id==rack::slot(15)+1) ? "%.2f %s" : scale.span>=100 ? "%.0f %s" : "%.1f %s",
                          normalizedParamToPlain(id,value),scale.unit);
        }
    }
private:
    Counted<Controller> refs;
    rack::Values values{rack::defaults};
    IComponentHandler* handler{};
};

#ifdef _WIN32
#include "Editor.inc"
#endif

IPlugView* PLUGIN_API Controller::createView(FIDString name) {
#ifdef _WIN32
    if (name && std::strcmp(name, ViewType::kEditor) == 0) return new (std::nothrow) Editor(*this);
#elif defined(__APPLE__)
    if (name && std::strcmp(name, ViewType::kEditor)==0) return makeMacEditor(this);
#else
    (void)name;
#endif
    return nullptr;
}

class Factory final : public IPluginFactory2 {
public:
    tresult PLUGIN_API queryInterface(const TUID iid, void** object) override {
        if (!object) return kInvalidArgument;
        *object = nullptr;
        if (matches(iid, IPluginFactory2_iid) || matches(iid, IPluginFactory_iid) || matches(iid, FUnknown_iid))
            return offer(static_cast<IPluginFactory2*>(this), object);
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return refs.retain(); }
    uint32 PLUGIN_API release() override { return refs.drop(this); }
    tresult PLUGIN_API getFactoryInfo(PFactoryInfo* info) override {
        if (!info) return kInvalidArgument;
        *info = PFactoryInfo(vendor, "", "", PFactoryInfo::kUnicode);
        return kResultOk;
    }
    int32 PLUGIN_API countClasses() override { return 2; }
    tresult PLUGIN_API getClassInfo(int32 index, PClassInfo* info) override {
        if (index < 0 || index > 1 || !info) return kInvalidArgument;
        *info = PClassInfo(index == 0 ? processorId : controllerId, PClassInfo::kManyInstances,
                           index == 0 ? kVstAudioEffectClass : kVstComponentControllerClass, product);
        return kResultOk;
    }
    tresult PLUGIN_API getClassInfo2(int32 index, PClassInfo2* info) override {
        if (index < 0 || index > 1 || !info) return kInvalidArgument;
        *info = PClassInfo2(index == 0 ? processorId : controllerId, PClassInfo::kManyInstances,
                            index == 0 ? kVstAudioEffectClass : kVstComponentControllerClass, product,
                            index == 0 ? Vst::kDistributable : 0, index == 0 ? "Fx|Distortion" : "",
                            vendor, version, kVstVersionString);
        return kResultOk;
    }
    tresult PLUGIN_API createInstance(FIDString cid, FIDString iid, void** object) override {
        if (!object) return kInvalidArgument;
        *object = nullptr;
        FUnknown* instance{};
        if (matches(cid, processorId)) instance = static_cast<IComponent*>(new (std::nothrow) Processor);
        else if (matches(cid, controllerId)) instance = new (std::nothrow) Controller;
        else return kNoInterface;
        if (!instance) return kOutOfMemory;
        const auto result = instance->queryInterface(iid, object);
        instance->release();
        return result;
    }
private:
    Counted<Factory> refs;
};
} // namespace

#ifdef __APPLE__
void macRackEdit(IEditController* c,int key,double v){static_cast<Controller*>(c)->edit(key,v);}
#ifdef STUMPWIZARD_STANDALONE
unsigned macSavedMask(IEditController* c){return static_cast<Controller*>(c)->custom.available;}
int macPresetSelection(IEditController* c){return static_cast<Controller*>(c)->presetSelection();}
bool macChoosePreset(IEditController* c,int cmd,rack::CustomBank::Confirm confirm){
    return static_cast<Controller*>(c)->choosePreset(cmd,confirm);
}
void macRackModel(IEditController* c,int n,bool reset){static_cast<Controller*>(c)->selectModel(n,reset);}
#endif
void macRackPreset(IEditController* c,int n){static_cast<Controller*>(c)->recall(n);}
#endif
#ifdef STUMPWIZARD_STANDALONE
IEditController* createStandaloneRackController() {
    return new (std::nothrow) Controller;
}
#else
extern "C" SMTG_EXPORT_SYMBOL IPluginFactory* PLUGIN_API GetPluginFactory() { return new (std::nothrow) Factory; }

#ifdef _WIN32
extern "C" __declspec(dllexport) bool InitDll() { return true; }
extern "C" __declspec(dllexport) bool ExitDll() { return true; }
#elif defined(__APPLE__)
extern "C" SMTG_EXPORT_SYMBOL bool bundleEntry(void*) { return true; }
extern "C" SMTG_EXPORT_SYMBOL bool bundleExit() { return true; }
#else
extern "C" __attribute__((visibility("default"))) bool ModuleEntry(void*) { return true; }
extern "C" __attribute__((visibility("default"))) bool ModuleExit() { return true; }
#endif
#endif
