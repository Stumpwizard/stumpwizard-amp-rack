#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "Resources.h"
#include "Wasapi.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"

using namespace Steinberg;
using namespace Steinberg::Vst;
IEditController* createStandaloneRackController();

namespace {
constexpr int contentWidth = 708;
constexpr int contentHeight = 615;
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
        return kResultOk;
    }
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
        for (unsigned i = 0; i < rack::Count; ++i) audio.parameter(i, controller->getParamNormalized(i));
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
                    RECT meter{px(576), px(586), px(680), px(592)};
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
            case WM_TIMER:
                updateMeter();
                return 0;
            case WM_DESTROY:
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
        label(L"INPUT DEVICE", 28, 502, 215);
        label(L"CH.", 250, 502, 51);
        label(L"OUTPUT DEVICE", 307, 502, 210);
        input = combo(inputId, 28, 525, 215);
        channel = combo(channelId, 250, 525, 50);
        output = combo(outputId, 307, 525, 211);
        start = child(L"BUTTON", L"Start", WS_TABSTOP | BS_PUSHBUTTON, startId, 528, 524, 70, 25);
        refreshButton = child(L"BUTTON", L"Refresh", WS_TABSTOP | BS_PUSHBUTTON, refreshId, 606, 524, 74, 25);
        status = label(L"", 28, 576, 435);
        label(L"INPUT SIGNAL", 483, 576, 92);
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
    void refresh() {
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
        audio.stop();
        enableDeviceControls(true);
        SetWindowTextW(start, L"Start");
        updateMeter();
    }
    void enableDeviceControls(bool enabled) const {
        const HWND handles[] = {input, output, channel, refreshButton};
        for (HWND handle : handles) EnableWindow(handle, enabled);
    }
    void updateMeter() {
        const auto sample = audio.peak.load(std::memory_order_relaxed);
        const auto display = sample > .001f ? std::clamp((20.f * std::log10(sample) + 55.f) / 55.f, 0.f, 1.f) : 0.f;
        if (display == meterValue) return;
        meterValue = display;
        RECT meter{px(576), px(586), px(680), px(592)};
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
