#pragma once

#include "LiveAudioCore.h"
#include "WindowsLive.h"
#include "Rack.h"
#include <audioclient.h>
#include <avrt.h>
#include <mmdeviceapi.h>
#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <xmmintrin.h>

namespace live {
template<class T>
class Com {
public:
    Com() = default;
    ~Com() { reset(); }
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    void reset() { if (pointer) pointer->Release(); pointer = nullptr; }
    T* operator->() const { return pointer; }
    T** put() { reset(); return &pointer; }
    void** untyped() { return reinterpret_cast<void**>(put()); }
private:
    T* pointer{};
};
struct TaskFree {
    void operator()(void* p) const { CoTaskMemFree(p); }
};
struct Event {
    HANDLE handle{};
    ~Event() { if (handle) CloseHandle(handle); }
};

inline HRESULT enumerator(Com<IMMDeviceEnumerator>& e) {
    return CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                            __uuidof(IMMDeviceEnumerator), e.untyped());
}
struct Endpoint { std::wstring id, name; };
inline constexpr PROPERTYKEY friendlyName = {
    {0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14
};

inline std::vector<Endpoint> endpoints(EDataFlow flow) {
    std::vector<Endpoint> list;
    Com<IMMDeviceEnumerator> devices;
    if (FAILED(enumerator(devices))) return list;
    Com<IMMDeviceCollection> entries;
    if (FAILED(devices->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, entries.put()))) return list;
    std::wstring defaultId;
    Com<IMMDevice> defaultDevice;
    if (SUCCEEDED(devices->GetDefaultAudioEndpoint(flow, eConsole, defaultDevice.put()))) {
        LPWSTR id{};
        if (SUCCEEDED(defaultDevice->GetId(&id))) {
            std::unique_ptr<wchar_t, TaskFree> memory(id);
            defaultId = id;
        }
    }
    UINT count{};
    entries->GetCount(&count);
    for (UINT i = 0; i < count; ++i) {
        Com<IMMDevice> device;
        LPWSTR id{};
        if (FAILED(entries->Item(i, device.put())) || FAILED(device->GetId(&id))) continue;
        std::unique_ptr<wchar_t, TaskFree> memory(id);
        Endpoint option{id, L"Audio device " + std::to_wstring(i + 1)};
        Com<IPropertyStore> properties;
        if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, properties.put()))) {
            PROPVARIANT name{};
            if (SUCCEEDED(properties->GetValue(friendlyName, &name)) && name.vt == VT_LPWSTR && name.pwszVal)
                option.name = name.pwszVal;
            PropVariantClear(&name);
        }
        if (option.id == defaultId) list.insert(list.begin(), std::move(option));
        else list.push_back(std::move(option));
    }
    return list;
}

struct Format {
    Encoding type{};
    WORD channels{}, stride{}, bytes{};
    DWORD sampleRate{};
};
inline bool parseFormat(const WAVEFORMATEX& source, Format& result) {
    DWORD code = source.wFormatTag;
    if (code == WAVE_FORMAT_EXTENSIBLE) {
        if (source.cbSize < sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)) return false;
        const GUID& subtype = reinterpret_cast<const WAVEFORMATEXTENSIBLE&>(source).SubFormat;
        const GUID canonical{subtype.Data1, 0, 0x10, {0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71}};
        if (!IsEqualGUID(subtype, canonical)) return false;
        code = subtype.Data1;
    }
    result.channels = source.nChannels;
    result.stride = source.nBlockAlign;
    result.sampleRate = source.nSamplesPerSec;
    result.bytes = source.wBitsPerSample / 8;
    if (!result.channels || result.sampleRate < 8000 || result.sampleRate > 384000 ||
        result.stride != result.channels * result.bytes) return false;
    if (code == WAVE_FORMAT_IEEE_FLOAT && source.wBitsPerSample == 32) {
        result.type = Encoding::float32;
        return true;
    }
    if (code != WAVE_FORMAT_PCM) return false;
    switch (source.wBitsPerSample) {
        case 8: result.type = Encoding::unsigned8; return true;
        case 16: result.type = Encoding::pcm16; return true;
        case 24: result.type = Encoding::pcm24; return true;
        case 32: result.type = Encoding::pcm32; return true;
        default: return false;
    }
}
inline HRESULT activate(IMMDevice* device, Com<IAudioClient>& client) {
    return device->Activate(__uuidof(IAudioClient), CLSCTX_INPROC_SERVER, nullptr, client.untyped());
}
inline unsigned inputChannels(const std::wstring& id) {
    Com<IMMDeviceEnumerator> devices;
    Com<IMMDevice> device;
    Com<IAudioClient> client;
    WAVEFORMATEX* raw{};
    if (FAILED(enumerator(devices)) || FAILED(devices->GetDevice(id.c_str(), device.put())) ||
        FAILED(activate(device.operator->(), client)) || FAILED(client->GetMixFormat(&raw))) return 0;
    std::unique_ptr<WAVEFORMATEX, TaskFree> memory(raw);
    Format format;
    return parseFormat(*raw, format) ? format.channels : 0;
}

struct Stream {
    HRESULT open(IMMDeviceEnumerator& devices, const std::wstring& id) {
        Com<IMMDevice> device;
        auto hr = devices.GetDevice(id.c_str(), device.put());
        if (FAILED(hr)) return hr;
        hr = activate(device.operator->(), client);
        if (FAILED(hr)) return hr;
        WAVEFORMATEX* raw{};
        hr = client->GetMixFormat(&raw);
        if (FAILED(hr)) return hr;
        std::unique_ptr<WAVEFORMATEX, TaskFree> memory(raw);
        if (!parseFormat(*raw, format)) return AUDCLNT_E_UNSUPPORTED_FORMAT;
        event.handle = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event.handle) return HRESULT_FROM_WIN32(GetLastError());
        constexpr auto flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK;
        Com<IAudioClient3> lowLatency;
        hr = client->QueryInterface(__uuidof(IAudioClient3), lowLatency.untyped());
        if (SUCCEEDED(hr)) {
            UINT32 normal{}, quantum{}, low{}, high{};
            hr = lowLatency->GetSharedModeEnginePeriod(raw, &normal, &quantum, &low, &high);
            if (SUCCEEDED(hr) && quantum && low && high >= low) {
                const UINT32 threeMs = format.sampleRate * 3 / 1000;
                const UINT32 request = std::clamp((threeMs + quantum - 1) / quantum * quantum, low, high);
                hr = lowLatency->InitializeSharedAudioStream(flags, request, raw, nullptr);
            } else {
                hr = E_FAIL;
            }
            if (FAILED(hr)) {
                lowLatency.reset();
                hr = activate(device.operator->(), client);
                if (FAILED(hr)) return hr;
                hr = E_FAIL;
            }
        }
        if (FAILED(hr)) hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, 0, 0, raw, nullptr);
        if (FAILED(hr)) return hr;
        hr = client->SetEventHandle(event.handle);
        if (FAILED(hr)) return hr;
        return client->GetBufferSize(&buffer);
    }
    ~Stream() { if (started) client->Stop(); }
    HRESULT start() {
        auto hr = client->Start();
        started = SUCCEEDED(hr);
        return hr;
    }
    Stream() = default;
    Stream(const Stream&) = delete;
    Stream& operator=(const Stream&) = delete;
    Event event;
    Com<IAudioClient> client;
    Format format;
    UINT32 buffer{};
    bool started{};
};

class Audio {
public:
    static constexpr UINT statusMessage = WM_APP + 1;
    std::atomic<float> peak{};
    Audio() { shutdown.handle = CreateEventW(nullptr, TRUE, FALSE, nullptr); }
    ~Audio() { stop(); }

    HRESULT start(HWND owner, const std::wstring& input, const std::wstring& output, unsigned channel) {
        if (!shutdown.handle) return E_FAIL;
        stop();
        ResetEvent(shutdown.handle);
        try {
            worker = std::thread([this, owner, input, output, channel] {
                const auto com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
                if (FAILED(com)) {
                    PostMessageW(owner, statusMessage, 0, com);
                    return;
                }
                const auto result = audioLoop(owner, input, output, channel);
                CoUninitialize();
                if (FAILED(result)) PostMessageW(owner, statusMessage, 0, result);
            });
        } catch (...) {
            return E_OUTOFMEMORY;
        }
        return S_OK;
    }
    void stop() {
        if (worker.joinable()) {
            SetEvent(shutdown.handle);
            worker.join();
        }
        winlive::meter.clear();
        peak.store(0, std::memory_order_relaxed);
    }
    void parameter(unsigned id, double value) {
        if (id < rack::Count) controls[id].store(rack::clamp(value), std::memory_order_relaxed);
    }

private:
    HRESULT audioLoop(HWND owner, const std::wstring& in, const std::wstring& out, unsigned selected) {
        Com<IMMDeviceEnumerator> devices;
        auto hr = enumerator(devices);
        if (FAILED(hr)) return hr;
        Stream capture, render;
        if (FAILED(hr = capture.open(*devices.operator->(), in))) return hr;
        if (FAILED(hr = render.open(*devices.operator->(), out))) return hr;
        if (selected >= capture.format.channels) return E_INVALIDARG;

        Com<IAudioCaptureClient> input;
        Com<IAudioRenderClient> output;
        if (FAILED(hr = capture.client->GetService(__uuidof(IAudioCaptureClient), input.untyped()))) return hr;
        if (FAILED(hr = render.client->GetService(__uuidof(IAudioRenderClient), output.untyped()))) return hr;
        BYTE* bytes{};
        if (FAILED(hr = output->GetBuffer(render.buffer, &bytes))) return hr;
        if (FAILED(hr = output->ReleaseBuffer(render.buffer, AUDCLNT_BUFFERFLAGS_SILENT))) return hr;

        InputQueue queue;
        queue.configure(capture.format.sampleRate, render.format.sampleRate, capture.buffer);
        rack::Engine engine;
        try { engine.prepare(render.format.sampleRate); }
        catch (const std::bad_alloc&) { return E_OUTOFMEMORY; }
        if (FAILED(hr = capture.start())) return hr;
        if (FAILED(hr = render.start())) return hr;

        DWORD task{};
        const HANDLE priority = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
        const auto previous = _mm_getcsr();
        _mm_setcsr(previous | 0x8040);
        winlive::meter.live=true;
        PostMessageW(owner, statusMessage, render.format.sampleRate, S_OK);
        const HANDLE events[] = {shutdown.handle, capture.event.handle, render.event.handle};
        for (;;) {
            const auto signal = WaitForMultipleObjects(3, events, FALSE, INFINITE);
            if (signal == WAIT_OBJECT_0) break;
            if (signal != WAIT_OBJECT_0 + 1 && signal != WAIT_OBJECT_0 + 2) {
                hr = HRESULT_FROM_WIN32(GetLastError());
                break;
            }
            hr = receive(*input.operator->(), capture.format, selected, queue);
            if (FAILED(hr)) break;
            if (signal == WAIT_OBJECT_0 + 2) {
                hr = play(render, *output.operator->(), queue, engine);
                if (FAILED(hr)) break;
            }
        }
        _mm_setcsr(previous);
        if (priority) AvRevertMmThreadCharacteristics(priority);
        return hr;
    }
    HRESULT receive(IAudioCaptureClient& input, const Format& f, unsigned channel, InputQueue& queue) {
        UINT32 size{};
        float highest = 0;
        bool gotInput = false;
        for (;;) {
            auto hr = input.GetNextPacketSize(&size);
            if (FAILED(hr)) return hr;
            if (!size) break;
            BYTE* data{};
            DWORD flags{};
            auto frames = size;
            hr = input.GetBuffer(&data, &frames, &flags, nullptr, nullptr);
            if (hr == AUDCLNT_S_BUFFER_EMPTY) break;
            if (FAILED(hr)) return hr;
            const bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0 || !data;
            const auto offset = channel * f.bytes;
            for (UINT32 i = 0; i < frames; ++i) {
                const float value = silent ? 0.f : decode(data + i * f.stride + offset, f.type);
                winlive::meter.push(value,f.sampleRate);
                queue.push(value);
                highest = std::max(highest, std::abs(value));
            }
            gotInput = true;
            hr = input.ReleaseBuffer(frames);
            if (FAILED(hr)) return hr;
        }
        if (gotInput) peak.store(std::max(highest, .94f * peak.load(std::memory_order_relaxed)), std::memory_order_relaxed);
        return S_OK;
    }
    HRESULT play(Stream& stream, IAudioRenderClient& output, InputQueue& queue, rack::Engine& engine) {
        UINT32 padding{};
        auto hr = stream.client->GetCurrentPadding(&padding);
        if (FAILED(hr)) return hr;
        if (padding >= stream.buffer) return S_OK;
        const auto frames = stream.buffer - padding;
        BYTE* data{};
        hr = output.GetBuffer(frames, &data);
        if (FAILED(hr)) return hr;
        if (!data) return output.ReleaseBuffer(frames, AUDCLNT_BUFFERFLAGS_SILENT);
        rack::Values values;
        for (unsigned i = 0; i < rack::Count; ++i) values[i] = controls[i].load(std::memory_order_relaxed);
        rack::PatchOrder order;
        if(winlive::routing.read(order)) engine.setPatch(order);
        engine.controls(values);
        queue.begin(frames);
        const auto& f = stream.format;
        for (UINT32 i = 0; i < frames; ++i) {
            renderFrame(engine,queue.pop(),data+i*f.stride,f.channels,f.bytes,f.type);
        }
        return output.ReleaseBuffer(frames, 0);
    }
    std::array<std::atomic<double>, rack::Count> controls{};
    Event shutdown;
    std::thread worker;
};
} // namespace live
