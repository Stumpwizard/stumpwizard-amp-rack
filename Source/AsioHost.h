#pragma once
// Glue for a locally supplied Steinberg ASIO SDK. No SDK or driver is bundled.
#include "Wasapi.h"
#include "AsioSamples.h"
#ifdef _MSC_VER
#include <iasiodrv.h>
#else
// The Windows SDK ABI uses four-byte struct packing.
#pragma pack(push,4)
#include <iasiodrv.h>
#pragma pack(pop)
#endif
#include <cwchar>

namespace live {
struct AsioDriver { CLSID id; std::wstring name; };
struct RegKey {
    HKEY key{};
    ~RegKey() { if (key) RegCloseKey(key); }
    RegKey()=default;
    RegKey(const RegKey&)=delete;
};
inline std::vector<AsioDriver> asioDrivers() {
    RegKey root;
    std::vector<AsioDriver> result;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\ASIO",0,KEY_READ | KEY_WOW64_64KEY,&root.key)
        != ERROR_SUCCESS) return result;
    for (DWORD i=0;;++i) {
        wchar_t name[256]{};
        DWORD size=256;
        const auto status=RegEnumKeyExW(root.key,i,name,&size,nullptr,nullptr,nullptr,nullptr);
        if (status==ERROR_NO_MORE_ITEMS) break;
        if (status!=ERROR_SUCCESS) continue;
        wchar_t id[64]{};
        DWORD bytes=sizeof(id);
        if (RegGetValueW(root.key,name,L"CLSID",RRF_RT_REG_SZ,nullptr,id,&bytes)!=ERROR_SUCCESS) continue;
        CLSID parsed{};
        if (FAILED(CLSIDFromString(id,&parsed))) continue;
        // Prefer the name used in the driver control panel.
        wchar_t description[256]{};
        bytes=sizeof(description);
        if (RegGetValueW(root.key,name,L"Description",RRF_RT_REG_SZ,nullptr,description,&bytes)==ERROR_SUCCESS
            && description[0]) result.push_back({parsed,description});
        else result.push_back({parsed,name});
    }
    return result;
}
inline std::wstring asioName(const char* data,int length) {
    const int count=MultiByteToWideChar(CP_ACP,0,data,length,nullptr,0);
    if (count<=0) return {};
    std::wstring result(count,L' ');
    MultiByteToWideChar(CP_ACP,0,data,length,result.data(),count);
    return result;
}
inline AsioFormat asioFormat(ASIOSampleType type) {
    switch(type) {
        case ASIOSTInt16LSB: return {Encoding::pcm16,2};
        case ASIOSTInt24LSB: return {Encoding::pcm24,3};
        case ASIOSTInt32LSB: return {Encoding::pcm32,4};
        case ASIOSTFloat32LSB: return {Encoding::float32,4};
        case ASIOSTFloat64LSB: return {Encoding::float32,8,0,true};
        case ASIOSTInt32LSB16: return {Encoding::pcm32,4,16};
        case ASIOSTInt32LSB18: return {Encoding::pcm32,4,18};
        case ASIOSTInt32LSB20: return {Encoding::pcm32,4,20};
        case ASIOSTInt32LSB24: return {Encoding::pcm32,4,24};
        default: return {};
    }
}
struct AsioChannel { long number; std::wstring name; AsioFormat format; };
class AsioHost {
public:
    static constexpr UINT changedMessage=WM_APP+4;
    ~AsioHost() { close(); }
    std::wstring problem;
    std::atomic<float> peak{};
    std::vector<AsioChannel> inputs,outputs;
    void parameter(unsigned id,double value) {
        if (id<rack::Count) controls[id].store(rack::clamp(value),std::memory_order_relaxed);
    }
    bool open(HWND hwnd,const AsioDriver& device) {
        close();
        owner=hwnd;
        if (FAILED(CoCreateInstance(device.id,nullptr,CLSCTX_INPROC_SERVER,device.id,driver.untyped())))
            return fail(L"Could not load this 64-bit ASIO driver.");
        if (!driver->init(hwnd)) {
            char error[128]{};
            driver->getErrorMessage(error);
            driver.reset();
            const auto detail=ascii(error,sizeof(error));
            return fail(detail.empty()?L"ASIO driver could not open. Close other audio apps and try again.":detail);
        }
        loaded=true;
        return refresh();
    }
    bool refresh() {
        inputs.clear(); outputs.clear();
        if (!loaded) return false;
        long in{},out{};
        if (driver->getChannels(&in,&out)!=ASE_OK || in<0 || out<0 || in>4096 || out>4096)
            return fail(L"Could not read the ASIO channel list.");
        for (long i=0;i<in;++i) addChannel(inputs,true,i);
        for (long i=0;i<out;++i) addChannel(outputs,false,i);
        return true;
    }
    bool panel() {
        if (!loaded) return fail(L"No ASIO driver is open.");
        if (driver->controlPanel()!=ASE_OK) return fail(L"Could not open the driver control panel.");
        return true;
    }
    unsigned start(size_t input,size_t left,int right) {
        stop();
        if (!loaded || input>=inputs.size() || left>=outputs.size() ||
            (right>=0 && (size_t(right)>=outputs.size() || size_t(right)==left)))
            return fail(L"Choose an ASIO input and output."),0;
        n=right<0?2:3;
        buffers={};
        buffers[0].isInput=ASIOTrue;
        buffers[0].channelNum=inputs[input].number;
        buffers[1].channelNum=outputs[left].number;
        formats[0]=inputs[input].format;
        formats[1]=outputs[left].format;
        if (right>=0) { buffers[2].channelNum=outputs[right].number; formats[2]=outputs[right].format; }
        for (long i=0;i<n;++i)
            if (!formats[i].bytes) return fail(L"That ASIO channel uses a sample format this preview cannot play."),0;
        long lo{},hi{},granularity{};
        ASIOSampleRate rate{};
        if (driver->getSampleRate(&rate)!=ASE_OK || !std::isfinite(rate) || rate<8000 || rate>384000 ||
            driver->getBufferSize(&lo,&hi,&frames,&granularity)!=ASE_OK ||
            frames<1 || frames<lo || frames>hi || frames>32768)
            return fail(L"Unsupported ASIO sample rate or buffer size. Check the driver panel."),0;
        hz=static_cast<unsigned>(std::lround(rate));
        try {
            engine=std::make_unique<rack::Engine>();
            engine->prepare(hz);
        } catch (...) { engine.reset(); return fail(L"Not enough memory to initialize audio."),0; }
        first=true;
        callbacks={switchBuffers,rateChanged,message,switchTimed};
        AsioHost* expected=nullptr;
        if (!active.compare_exchange_strong(expected,this,std::memory_order_acq_rel)) {
            engine.reset();
            return fail(L"Another ASIO stream is active."),0;
        }
        if (driver->createBuffers(buffers.data(),n,frames,&callbacks)!=ASE_OK) {
            stop(); return fail(L"ASIO could not open these channels. Check the driver panel and close other audio apps."),0;
        }
        allocated=true;
        for (long i=1;i<n;++i) for(auto* b:buffers[i].buffers) {
            if (!b) { stop(); return fail(L"ASIO did not supply an output buffer."),0; }
            std::memset(b,0,size_t(frames)*formats[i].bytes);
        }
        postOutput=driver->outputReady()==ASE_OK;
        run.store(true,std::memory_order_release);
        winlive::meter.live=true;
        if (driver->start()!=ASE_OK) {
            stop(); return fail(L"ASIO driver would not start. Check for a device in use."),0;
        }
        started=true;
        return hz;
    }
    void stop() {
        run.store(false,std::memory_order_release);
        if (started) { driver->stop(); started=false; }
        auto* self=this;
        active.compare_exchange_strong(self,nullptr,std::memory_order_acq_rel);
        if (allocated) { driver->disposeBuffers(); allocated=false; }
        engine.reset();
        winlive::meter.clear();
        peak.store(0,std::memory_order_relaxed);
    }
    void close() {
        stop(); driver.reset(); loaded=false; inputs.clear(); outputs.clear();
    }
    bool ready() const {return loaded;}
private:
    bool fail(const std::wstring& text) {problem=text; return false;}
    static std::wstring ascii(const char* s,size_t max) {
        size_t n=0; while(n<max && s[n]) ++n;
        return asioName(s,static_cast<int>(n));
    }
    void addChannel(std::vector<AsioChannel>& list,bool input,long number) {
        ASIOChannelInfo info{};
        info.channel=number; info.isInput=input?ASIOTrue:ASIOFalse;
        const bool ok=driver->getChannelInfo(&info)==ASE_OK;
        const auto name=ok?ascii(info.name,sizeof(info.name)):L"";
        auto label=std::to_wstring(number+1);
        if (!name.empty()) label+=L"  "+name;
        const auto format=ok?asioFormat(info.type):AsioFormat{};
        if (!format.bytes) label+=L" (unsupported format)";
        list.push_back({number,label,format});
    }
    static void switchBuffers(long index,ASIOBool) {
        if (auto* host=active.load(std::memory_order_acquire))
            if (host->run.load(std::memory_order_acquire) && (index==0 || index==1))
                host->render(index);
    }
    static ASIOTime* switchTimed(ASIOTime* info,long index,ASIOBool now) {
        switchBuffers(index,now); return info;
    }
    static void rateChanged(ASIOSampleRate) { notifyChange(); }
    static long message(long selector,long value,void*,double*) {
        if (selector==kAsioSelectorSupported)
            return value==kAsioResetRequest || value==kAsioResyncRequest || value==kAsioEngineVersion;
        if (selector==kAsioEngineVersion) return 2;
        if (selector==kAsioResetRequest || selector==kAsioResyncRequest) {notifyChange(); return 1;}
        return 0;
    }
    static void notifyChange() {
        if (auto* host=active.load(std::memory_order_acquire))
            if (host->run.load(std::memory_order_acquire))
                PostMessageW(host->owner,changedMessage,0,0);
    }
    void render(long index) {
        auto* in=static_cast<const std::uint8_t*>(buffers[0].buffers[index]);
        auto* left=static_cast<std::uint8_t*>(buffers[1].buffers[index]);
        auto* right=n==3?static_cast<std::uint8_t*>(buffers[2].buffers[index]):nullptr;
        if (!left || (n==3 && !right)) return;
        rack::Values values;
        for (unsigned i=0;i<rack::Count;++i) values[i]=controls[i].load(std::memory_order_relaxed);
        rack::PatchOrder order;
        if (winlive::routing.read(order)) engine->setPatch(order);
        engine->controls(values);
        const auto previous=_mm_getcsr();
        _mm_setcsr(previous | 0x8040);
        float highest=0;
        for (long i=0;i<frames;++i) {
            const float dry=(first || !in)?0.f:decodeAsio(in+i*formats[0].bytes,formats[0]);
            winlive::meter.push(dry,hz);
            highest=std::max(highest,std::abs(dry));
            float samples[2]{dry,dry};
            float* channels[]{samples,samples+1};
            engine->frame(channels,channels,right?2:1,0);
            encodeAsio(left+i*formats[1].bytes,formats[1],samples[0]);
            if (right) encodeAsio(right+i*formats[2].bytes,formats[2],samples[1]);
        }
        first=false;
        peak.store(std::max(highest,.94f*peak.load(std::memory_order_relaxed)),std::memory_order_relaxed);
        _mm_setcsr(previous);
        if (postOutput) driver->outputReady();
    }
    Com<IASIO> driver;
    HWND owner{};
    bool loaded{},started{},allocated{},postOutput{},first{};
    unsigned hz{};
    long n{},frames{};
    ASIOCallbacks callbacks{};
    std::array<ASIOBufferInfo,3> buffers{};
    std::array<AsioFormat,3> formats{};
    std::array<std::atomic<double>,rack::Count> controls{};
    std::unique_ptr<rack::Engine> engine;
    std::atomic<bool> run{};
    inline static std::atomic<AsioHost*> active{};
};
}
