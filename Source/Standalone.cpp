#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "Resources.h"
#include "Wasapi.h"
#ifdef STUMPWIZARD_ASIO
#include "AsioHost.h"
#endif
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"

using namespace Steinberg;
using namespace Steinberg::Vst;
IEditController* createStandaloneRackController();

namespace {
constexpr int contentWidth = 708;
#ifdef STUMPWIZARD_ASIO
constexpr int contentHeight = 660, audioBarShift=45;
constexpr int backendId=206, driverId=207, panelId=208;
#else
constexpr int contentHeight = 615, audioBarShift=0;
#endif
constexpr int inputId = 201, outputId = 202, channelId = 203, startId = 204, refreshId = 205;
constexpr COLORREF background = RGB(22, 23, 24);
constexpr COLORREF foreground = RGB(240, 232, 213);
constexpr COLORREF muted = RGB(173, 164, 146);
constexpr COLORREF accent = RGB(245, 158, 88);

class Edits final : public IComponentHandler {
public:
    explicit Edits(live::Audio& destination) : audio(destination) {}
    tresult PLUGIN_API queryInterface(const TUID iid, void** object) override {
        if (!object) return kInvalidArgument;
        *object = nullptr;
        if (!iid || (std::memcmp(iid, FUnknown_iid, 16) && std::memcmp(iid, IComponentHandler_iid, 16)))
            return kNoInterface;
        *object = static_cast<IComponentHandler*>(this);
        addRef();
        return kResultOk;
    }
    uint32 PLUGIN_API addRef() override { return ++refs; }
    uint32 PLUGIN_API release() override { return --refs; }
    tresult PLUGIN_API beginEdit(ParamID) override { return kResultOk; }
    tresult PLUGIN_API endEdit(ParamID) override { return kResultOk; }
    tresult PLUGIN_API restartComponent(int32) override { return kResultOk; }
    tresult PLUGIN_API performEdit(ParamID id, ParamValue value) override {
        audio.parameter(id, value);
#ifdef STUMPWIZARD_ASIO
        if (asio) asio->parameter(id,value);
#endif
        return kResultOk;
    }
#ifdef STUMPWIZARD_ASIO
    live::AsioHost* asio{};
#endif
private:
    uint32 refs{1};
    live::Audio& audio;
};

class Application {
public:
    bool open(HINSTANCE module, int show) {
        instance = module;
        controller = createStandaloneRackController();
        if (!controller) return false;
        controller->initialize(nullptr);
        controller->setComponentHandler(&handler);
#ifdef STUMPWIZARD_ASIO
        handler.asio=&asio;
#endif
        for (unsigned i = 0; i < rack::Count; ++i) handler.performEdit(i,controller->getParamNormalized(i));
        view = controller->createView(ViewType::kEditor);
        if (!view) return false;

        HDC screen = GetDC(nullptr);
        if (screen) {
            scale = GetDeviceCaps(screen, LOGPIXELSX) / 96.f;
            ReleaseDC(nullptr, screen);
        }
        // Keep the audio controls accessible at high desktop scaling.
        RECT work{};
        if(SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0))
            scale=std::min({scale,(work.bottom-work.top-65)/float(contentHeight),
                            (work.right-work.left-30)/float(contentWidth)});
        IPlugViewContentScaleSupport* scaleSupport{};
        if (view->queryInterface(IPlugViewContentScaleSupport_iid, reinterpret_cast<void**>(&scaleSupport)) == kResultOk) {
            scaleSupport->setContentScaleFactor(scale);
            scaleSupport->release();
        }
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.hInstance = instance;
        wc.lpszClassName = L"StumpwizardStandalone_1";
        wc.lpfnWndProc = dispatch;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        bigIcon = loadIcon(SM_CXICON, SM_CYICON);
        smallIcon = loadIcon(SM_CXSMICON, SM_CYSMICON);
        wc.hIcon = bigIcon;
        wc.hIconSm = smallIcon;
        if (!RegisterClassExW(&wc)) return false;
        constexpr DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
        RECT rect{0, 0, px(contentWidth), px(contentHeight)};
        AdjustWindowRectEx(&rect, style, FALSE, 0);
        window = CreateWindowExW(0, wc.lpszClassName, L"Stumpwizards Guitar Toy Box", style, CW_USEDEFAULT, CW_USEDEFAULT,
                                 rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, instance, this);
        if (!window) return false;
        ShowWindow(window, show);
        UpdateWindow(window);
        return true;
    }
    ~Application() {
#ifdef STUMPWIZARD_ASIO
        asio.close();
#endif
        audio.stop();
        if (window) DestroyWindow(window);
        if (view) view->release();
        if (controller) {
            controller->terminate();
            controller->release();
        }
        if (font) DeleteObject(font);
        if (brush) DeleteObject(brush);
        if (bigIcon) DestroyIcon(bigIcon);
        if (smallIcon) DestroyIcon(smallIcon);
    }

private:
    HICON loadIcon(int widthMetric, int heightMetric) const {
        return static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_STUMPWIZARD), IMAGE_ICON,
                                            GetSystemMetrics(widthMetric), GetSystemMetrics(heightMetric), LR_DEFAULTCOLOR));
    }

    static LRESULT CALLBACK dispatch(HWND window, UINT msg, WPARAM w, LPARAM l) {
        if (msg == WM_NCCREATE) {
            auto* self = static_cast<Application*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            self->window = window;
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        auto* self = reinterpret_cast<Application*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        return self ? self->message(window, msg, w, l) : DefWindowProcW(window, msg, w, l);
    }
    LRESULT message(HWND target, UINT msg, WPARAM w, LPARAM l) {
        switch (msg) {
            case WM_CREATE: return createControls() ? 0 : -1;
            case WM_GETMINMAXINFO: {
                RECT minimum{0,0,531,462};
                AdjustWindowRectEx(&minimum,WS_OVERLAPPEDWINDOW,FALSE,0);
                reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize =
                    POINT{minimum.right-minimum.left,minimum.bottom-minimum.top};
                return 0;
            }
            case WM_SIZE:
                if (w != SIZE_MINIMIZED && status) layout(LOWORD(l), HIWORD(l));
                return 0;
            case WM_ERASEBKGND: return 1;
            case WM_PAINT: {
                PAINTSTRUCT paint{};
                const HDC dc = BeginPaint(target, &paint);
                if (dc) {
                    RECT area{};
                    GetClientRect(target, &area);
                    FillRect(dc, &area, brush);
                    SetViewportOrgEx(dc, left, top, nullptr);
                    HBRUSH line = CreateSolidBrush(RGB(68, 66, 61));
                    RECT separator{px(28), px(490), px(680), px(491)};
                    FillRect(dc, &separator, line);
                    DeleteObject(line);
                    RECT meter{px(576), px(586+audioBarShift), px(680), px(592+audioBarShift)};
                    line = CreateSolidBrush(RGB(68, 66, 61));
                    FillRect(dc, &meter, line);
                    DeleteObject(line);
                    if (meterValue > 0) {
                        meter.right = meter.left + px(static_cast<int>(104 * meterValue));
                        line = CreateSolidBrush(accent);
                        FillRect(dc, &meter, line);
                        DeleteObject(line);
                    }
                    EndPaint(target, &paint);
                }
                return 0;
            }
            case WM_CTLCOLORSTATIC: {
                HDC dc = reinterpret_cast<HDC>(w);
                SetTextColor(dc, reinterpret_cast<HWND>(l) == status ? foreground : muted);
                SetBkMode(dc, TRANSPARENT);
                return reinterpret_cast<LRESULT>(brush);
            }
            case WM_COMMAND:
#ifdef STUMPWIZARD_ASIO
                if (HIWORD(w)==CBN_SELCHANGE && LOWORD(w)==backendId) { refresh(); return 0; }
                if (HIWORD(w)==CBN_SELCHANGE && LOWORD(w)==driverId) { selectDriver(); return 0; }
                if (HIWORD(w)==CBN_SELCHANGE && usingAsio() && (LOWORD(w)==inputId || LOWORD(w)==outputId)) {
                    asioReady(); return 0;
                }
                if (LOWORD(w)==panelId) {
                    if (asio.panel()) setStatus(L"After changing device settings, close the ASIO panel and click Refresh.");
                    else setStatus(asio.problem);
                    return 0;
                }
#endif
                if (LOWORD(w) == inputId && HIWORD(w) == CBN_SELCHANGE) selectInput();
                if (LOWORD(w) == refreshId && HIWORD(w) == BN_CLICKED) refresh();
                if (LOWORD(w) == startId && HIWORD(w) == BN_CLICKED) toggle();
                return 0;
            case live::Audio::statusMessage:
                if (!running) return 0;
                if (FAILED(static_cast<HRESULT>(l))) {
                    stop();
                    setStatus(error(static_cast<HRESULT>(l)));
                } else {
                    setStatus(L"Live  /  " + std::to_wstring(static_cast<unsigned>(w)) + L" Hz");
                }
                return 0;
#ifdef STUMPWIZARD_ASIO
            case live::AsioHost::changedMessage:
                if (usingAsio() && running) {
                    stop();
                    selectDriver();
                    setStatus(L"ASIO device changed. Confirm the channels and click Start.");
                }
                return 0;
#endif
            case WM_TIMER:
                updateMeter();
                return 0;
            case WM_DESTROY:
#ifdef STUMPWIZARD_ASIO
                asio.close();
#endif
                audio.stop();
                if (view) view->removed();
                PostQuitMessage(0);
                return 0;
            case WM_NCDESTROY:
                SetWindowLongPtrW(target, GWLP_USERDATA, 0);
                window = nullptr;
                break;
        }
        return DefWindowProcW(target, msg, w, l);
    }
    struct Placement { HWND handle; int x, y, width, height, id; };
    std::vector<Placement> controls;
    int left{}, top{};
    void layout(int width,int height) {
        scale=std::clamp(std::min(width/float(contentWidth),height/float(contentHeight)),.5f,4.f);
        left=(width-px(contentWidth))/2;
        top=(height-px(contentHeight))/2;
        IPlugViewContentScaleSupport* support{};
        if(view->queryInterface(IPlugViewContentScaleSupport_iid,reinterpret_cast<void**>(&support))==kResultOk){
            support->setContentScaleFactor(scale);
            support->release();
        }
        HWND editor=FindWindowExW(window,nullptr,L"StumpwizardAmpRackWindow_7B3EE9FA",nullptr);
        MoveWindow(editor,left,top,px(contentWidth),px(490),FALSE);
        const HFONT previous=font;
        if(auto replacement=makeFont()) font=replacement;
        for(const auto& c:controls){
            SendMessageW(c.handle,WM_SETFONT,reinterpret_cast<WPARAM>(font),FALSE);
            MoveWindow(c.handle,left+px(c.x),top+px(c.y),px(c.width),px(c.height),FALSE);
            if(c.id==channelId || c.id==inputId || c.id==outputId)
                SendMessageW(c.handle,CB_SETDROPPEDWIDTH,px(c.id==channelId ? 65 : 350),0);
        }
        if(previous!=font) DeleteObject(previous);
        RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE | RDW_ALLCHILDREN);
    }
    HFONT makeFont() const {
        return CreateFontW(-px(13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    }
    bool createControls() {
        font=makeFont();
        brush = CreateSolidBrush(background);
        if (!font || !brush || view->attached(window, kPlatformTypeHWND) != kResultOk) return false;
#ifdef STUMPWIZARD_ASIO
        backend=combo(backendId,28,508,160);
        driver=combo(driverId,195,508,323);
        panel=child(L"BUTTON",L"ASIO Control Panel",WS_TABSTOP | BS_PUSHBUTTON,panelId,528,507,152,25);
        if (!backend || !driver || !panel) return false;
        append(backend,L"Windows audio (WASAPI)");
        append(backend,L"ASIO");
        SendMessageW(backend,CB_SETCURSEL,0,0);
#endif
        inputLabel=label(L"INPUT DEVICE", 28, 502+audioBarShift, 215);
        channelLabel=label(L"CH.", 250, 502+audioBarShift, 51);
        outputLabel=label(L"OUTPUT DEVICE", 307, 502+audioBarShift, 210);
        input = combo(inputId, 28, 525+audioBarShift, 215);
        channel = combo(channelId, 250, 525+audioBarShift, 50);
        output = combo(outputId, 307, 525+audioBarShift, 211);
        start = child(L"BUTTON", L"Start", WS_TABSTOP | BS_PUSHBUTTON, startId, 528, 524+audioBarShift, 70, 25);
        refreshButton = child(L"BUTTON", L"Refresh", WS_TABSTOP | BS_PUSHBUTTON, refreshId, 606, 524+audioBarShift, 74, 25);
        status = label(L"", 28, 576+audioBarShift, 435);
        label(L"INPUT SIGNAL", 483, 576+audioBarShift, 92);
        if (!input || !output || !channel || !start || !refreshButton || !status) return false;
        refresh();
        SetTimer(window, 1, 60, nullptr);
        return true;
    }
    HWND child(const wchar_t* cls, const wchar_t* text, DWORD flags, int id, int x, int y, int w, int h) {
        const auto handle = CreateWindowExW(0, cls, text, flags | WS_CHILD | WS_VISIBLE,
                                            px(x), px(y), px(w), px(h), window,
                                            id ? reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)) : nullptr,
                                            instance, nullptr);
        if (handle) {
            controls.push_back({handle,x,y,w,h,id});
            SendMessageW(handle, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        }
        return handle;
    }
    HWND label(const wchar_t* text, int x, int y, int w) {
        return child(L"STATIC", text, SS_LEFT | SS_CENTERIMAGE, 0, x, y, w, 23);
    }
    HWND combo(int id, int x, int y, int w) {
        const auto box = child(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, id, x, y, w, 210);
        SendMessageW(box, CB_SETDROPPEDWIDTH, px(id == channelId ? 65 : 350), 0);
        return box;
    }
    static int selection(HWND box) { return static_cast<int>(SendMessageW(box, CB_GETCURSEL, 0, 0)); }
    static std::wstring selectedId(HWND box, const std::vector<live::Endpoint>& choices) {
        const int index = selection(box);
        return index >= 0 && static_cast<size_t>(index) < choices.size() ? choices[index].id : L"";
    }
    static void fillDevices(HWND box, const std::vector<live::Endpoint>& choices, const std::wstring& selected) {
        SendMessageW(box, CB_RESETCONTENT, 0, 0);
        size_t index{};
        for (size_t i = 0; i < choices.size(); ++i) {
            SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(choices[i].name.c_str()));
            if (choices[i].id == selected) index = i;
        }
        if (!choices.empty()) SendMessageW(box, CB_SETCURSEL, index, 0);
    }
#ifdef STUMPWIZARD_ASIO
    bool usingAsio() const { return selection(backend)==1; }
    static void append(HWND combo,const std::wstring& value) {
        SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(value.c_str()));
    }
    void selectDriver() {
        asio.close();
        outputRoutes.clear();
        SendMessageW(input,CB_RESETCONTENT,0,0);
        SendMessageW(output,CB_RESETCONTENT,0,0);
        EnableWindow(start,FALSE); EnableWindow(panel,FALSE);
        const auto i=selection(driver);
        if (i<0 || size_t(i)>=drivers.size()) {
            setStatus(L"No 64-bit ASIO driver found. Install a driver and click Refresh.");
            return;
        }
        if (!asio.open(window,drivers[i])) {setStatus(asio.problem); return;}
        EnableWindow(panel,TRUE);
        for (const auto& ch:asio.inputs) append(input,ch.name);
        for (unsigned c=0;c+1<asio.outputs.size();++c) {
            append(output,L"Stereo: "+asio.outputs[c].name+L" / "+asio.outputs[c+1].name);
            outputRoutes.push_back({int(c),int(c+1)});
        }
        for (unsigned c=0;c<asio.outputs.size();++c) {
            append(output,L"Mono: "+asio.outputs[c].name);
            outputRoutes.push_back({int(c),-1});
        }
        SendMessageW(input,CB_SETCURSEL,asio.inputs.empty()?-1:0,0);
        SendMessageW(output,CB_SETCURSEL,outputRoutes.empty()?-1:0,0);
        asioReady();
    }
    void asioReady() {
        const int in=selection(input), out=selection(output);
        bool ready=in>=0 && size_t(in)<asio.inputs.size() && out>=0 && size_t(out)<outputRoutes.size();
        if (ready) {
            const auto route=outputRoutes[out];
            ready=asio.inputs[in].format.bytes && asio.outputs[route.first].format.bytes &&
                  (route.second<0 || asio.outputs[route.second].format.bytes);
        }
        EnableWindow(start,ready);
        setStatus(ready?L"Ready. Choose your ASIO channels and click Start.":
            L"Choose supported input and output channels. Check the ASIO panel.");
    }
#endif
    void refresh() {
#ifdef STUMPWIZARD_ASIO
        const bool useAsio=usingAsio();
        EnableWindow(driver,useAsio);
        EnableWindow(panel,FALSE);
        ShowWindow(channel,useAsio?SW_HIDE:SW_SHOW);
        ShowWindow(channelLabel,useAsio?SW_HIDE:SW_SHOW);
        SetWindowTextW(inputLabel,useAsio?L"INPUT CHANNEL":L"INPUT DEVICE");
        SetWindowTextW(outputLabel,useAsio?L"OUTPUT CHANNEL(S)":L"OUTPUT DEVICE");
        if (useAsio) {
            const int previous=selection(driver);
            const bool had=previous>=0 && size_t(previous)<drivers.size();
            CLSID old=had?drivers[previous].id:CLSID{};
            SendMessageW(driver,CB_RESETCONTENT,0,0);
            drivers=live::asioDrivers();
            int index=drivers.empty()?-1:0;
            for (unsigned i=0;i<drivers.size();++i) {
                append(driver,drivers[i].name);
                if (had && IsEqualGUID(drivers[i].id,old)) index=int(i);
            }
            SendMessageW(driver,CB_SETCURSEL,index,0);
            selectDriver();
            return;
        }
        asio.close();
#endif
        const auto in = selectedId(input, inputs), out = selectedId(output, outputs);
        inputs = live::endpoints(eCapture);
        outputs = live::endpoints(eRender);
        fillDevices(input, inputs, in);
        fillDevices(output, outputs, out);
        selectInput(in != selectedId(input, inputs));
    }
    void selectInput(bool resetChannel = true) {
        const auto previous = resetChannel ? 0 : std::max(0, selection(channel));
        SendMessageW(channel, CB_RESETCONTENT, 0, 0);
        const auto id = selectedId(input, inputs);
        const unsigned max = id.empty() ? 0 : live::inputChannels(id);
        for (unsigned i = 0; i < max; ++i) {
            const auto number = std::to_wstring(i + 1);
            SendMessageW(channel, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(number.c_str()));
        }
        if (max) SendMessageW(channel, CB_SETCURSEL, std::min<unsigned>(previous, max - 1), 0);
        const bool ready = max && !outputs.empty();
        EnableWindow(start, ready);
        setStatus(ready ? L"Ready. Select your interface, then click Start."
                        : L"Connect an audio interface and click Refresh.");
    }
    void toggle() {
        if (running) {
            stop();
            setStatus(L"Stopped.");
            return;
        }
#ifdef STUMPWIZARD_ASIO
        if (usingAsio()) {
            const int in=selection(input), out=selection(output);
            if (in<0 || out<0 || size_t(out)>=outputRoutes.size()) return;
            const auto route=outputRoutes[out];
            MSG stale{};
            while (PeekMessageW(&stale,window,live::AsioHost::changedMessage,live::AsioHost::changedMessage,PM_REMOVE)) {}
            const auto hz=asio.start(in,route.first,route.second);
            if (!hz) {setStatus(asio.problem);return;}
            running=true;
            enableDeviceControls(false);
            SetWindowTextW(start,L"Stop");
            setStatus(L"ASIO live / "+std::to_wstring(hz)+L" Hz");
            return;
        }
#endif
        const auto in = selectedId(input, inputs), out = selectedId(output, outputs);
        const auto source = selection(channel);
        if (in.empty() || out.empty() || source < 0) return;
        MSG old{};
        while (PeekMessageW(&old, window, live::Audio::statusMessage, live::Audio::statusMessage, PM_REMOVE)) {}
        const auto hr = audio.start(window, in, out, static_cast<unsigned>(source));
        if (FAILED(hr)) {
            setStatus(error(hr));
            return;
        }
        running = true;
        enableDeviceControls(false);
        SetWindowTextW(start, L"Stop");
        setStatus(L"Opening audio devices...");
    }
    void stop() {
        running = false;
#ifdef STUMPWIZARD_ASIO
        if (usingAsio()) asio.stop();
        else
#endif
        audio.stop();
        enableDeviceControls(true);
        SetWindowTextW(start, L"Start");
        updateMeter();
    }
    void enableDeviceControls(bool enabled) const {
        const HWND handles[] = {input, output, channel, refreshButton};
        for (HWND handle : handles) EnableWindow(handle, enabled);
#ifdef STUMPWIZARD_ASIO
        EnableWindow(backend,enabled);
        EnableWindow(driver,enabled && usingAsio());
        EnableWindow(panel,enabled && usingAsio() && asio.ready());
#endif
    }
    void updateMeter() {
        const auto sample =
#ifdef STUMPWIZARD_ASIO
            (usingAsio()?asio.peak:audio.peak).load(std::memory_order_relaxed);
#else
            audio.peak.load(std::memory_order_relaxed);
#endif
        const auto display = sample > .001f ? std::clamp((20.f * std::log10(sample) + 55.f) / 55.f, 0.f, 1.f) : 0.f;
        if (display == meterValue) return;
        meterValue = display;
        RECT meter{px(576), px(586+audioBarShift), px(680), px(592+audioBarShift)};
        OffsetRect(&meter,left,top);
        InvalidateRect(window, &meter, FALSE);
    }
    static std::wstring error(HRESULT hr) {
        if (hr == AUDCLNT_E_DEVICE_INVALIDATED) return L"Audio device disconnected. Refresh and try again.";
        if (hr == AUDCLNT_E_DEVICE_IN_USE) return L"Audio device is in use. Close other audio apps and retry.";
        if (hr == E_ACCESSDENIED) return L"Audio access denied. Check Windows microphone permissions.";
        if (hr == AUDCLNT_E_UNSUPPORTED_FORMAT) return L"Unsupported Windows device format. Try another device.";
        wchar_t code[16]{};
        std::swprintf(code, std::size(code), L"%08lX", static_cast<unsigned long>(hr));
        return std::wstring(L"Audio failed (0x") + code + L"). Check your devices.";
    }
    void setStatus(const std::wstring& text) const { SetWindowTextW(status, text.c_str()); }
    int px(int units) const { return static_cast<int>(std::lround(units * scale)); }

    HINSTANCE instance{};
    HWND window{}, input{}, channel{}, output{}, start{}, refreshButton{}, status{};
    HWND inputLabel{},channelLabel{},outputLabel{};
#ifdef STUMPWIZARD_ASIO
    HWND backend{},driver{},panel{};
    live::AsioHost asio;
    std::vector<live::AsioDriver> drivers;
    std::vector<std::pair<int,int>> outputRoutes;
#endif
    HICON bigIcon{}, smallIcon{};
    HFONT font{};
    HBRUSH brush{};
    float scale{1}, meterValue{};
    bool running{};
    live::Audio audio;
    Edits handler{audio};
    IEditController* controller{};
    IPlugView* view{};
    std::vector<live::Endpoint> inputs, outputs;
};
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    SetProcessDPIAware();
    const auto com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(com)) {
        MessageBoxW(nullptr, L"Windows audio initialization failed.", L"Stumpwizards Guitar Toy Box", MB_OK | MB_ICONERROR);
        return 1;
    }
    int exitCode = 0;
    {
        Application app;
        if (!app.open(instance, show)) {
            MessageBoxW(nullptr, L"Could not open Guitar Toy Box.", L"Stumpwizards Guitar Toy Box", MB_OK | MB_ICONERROR);
            exitCode = 1;
        } else {
            MSG message{};
            BOOL result;
            while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
                if (message.message == WM_KEYDOWN && message.wParam == VK_TAB) {
                    const HWND root = GetAncestor(message.hwnd, GA_ROOT);
                    const HWND next = GetNextDlgTabItem(root, message.hwnd, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
                    if (next) { SetFocus(next); continue; }
                }
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            exitCode = result == -1 ? 1 : static_cast<int>(message.wParam);
        }
    }
    CoUninitialize();
    return exitCode;
}
