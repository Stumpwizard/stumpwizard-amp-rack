class Editor final : public IPlugView, public IPlugViewContentScaleSupport {
#ifdef STUMPWIZARD_STANDALONE
    static constexpr int width = 708, height = 490;
#else
    static constexpr int width = 708, height = 410;
#endif
    static constexpr const wchar_t* windowClass = L"StumpwizardAmpRackWindow_7B3EE9FA";
    static constexpr int knobIds[] = {rack::Input, rack::Drive, rack::Bass, rack::Middle,
                                      rack::Treble, rack::Presence, rack::Mic, rack::Level};
    static constexpr COLORREF ink = RGB(240, 232, 213), muted = RGB(173, 164, 146);
    static constexpr COLORREF orange = RGB(245, 158, 88), dark = RGB(22, 23, 24);
    static constexpr COLORREF panel = RGB(34, 35, 36), rim = RGB(68, 66, 61);

public:
    explicit Editor(Controller& config) : control(config) { control.addRef(); }
    ~Editor() {
        removed();
        setFrame(nullptr);
        control.release();
    }

    tresult PLUGIN_API queryInterface(const TUID iid, void** object) override {
        if (!object) return kInvalidArgument;
        *object = nullptr;
        if (matches(iid, IPlugView_iid) || matches(iid, FUnknown_iid))
            return offer(static_cast<IPlugView*>(this), object);
        if (matches(iid, IPlugViewContentScaleSupport_iid))
            return offer(static_cast<IPlugViewContentScaleSupport*>(this), object);
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return refs.retain(); }
    uint32 PLUGIN_API release() override { return refs.drop(this); }

    tresult PLUGIN_API setContentScaleFactor(ScaleFactor factor) override {
        if (!std::isfinite(factor) || factor < .5f || factor > 4.f) return kInvalidArgument;
        if (factor == scale) return kResultOk;
        scale = factor;
        if (logo) {
            DestroyIcon(logo);
            logo = nullptr;
        }
        if (frame && hwnd) {
            ViewRect requested;
            getSize(&requested);
            frame->resizeView(this, &requested);
        }
        return kResultOk;
    }
    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) override {
        return type && std::strcmp(type, kPlatformTypeHWND) == 0 ? kResultOk : kResultFalse;
    }
    tresult PLUGIN_API attached(void* parent, FIDString type) override {
        if (!parent || hwnd || isPlatformTypeSupported(type) != kResultOk) return kResultFalse;
        HMODULE module{};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                windowClass, &module)) return kResultFalse;
        resources = module;
        WNDCLASSW cls{};
        cls.style = CS_DBLCLKS;
        cls.lpfnWndProc = wndProc;
        cls.hInstance = module;
        cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        cls.lpszClassName = windowClass;
        if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return kResultFalse;
        hwnd = CreateWindowExW(0, windowClass, L"Stumpwizards Guitar Toy Box", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                               0, 0, scaled(width), scaled(height), static_cast<HWND>(parent),
                               nullptr, module, this);
        if (!hwnd) return kResultFalse;
        SetTimer(hwnd, 1, 50, nullptr);
        return kResultOk;
    }
    tresult PLUGIN_API removed() override {
        if (hwnd) {
            finishDrag();
            DestroyWindow(hwnd);
        }
        if (logo) {
            DestroyIcon(logo);
            logo = nullptr;
        }
        return kResultOk;
    }
    tresult PLUGIN_API onWheel(float distance) override {
        if (focused < 0 || !hwnd) return kResultFalse;
        nudge(distance * .025);
        return kResultOk;
    }
    tresult PLUGIN_API onKeyDown(char16, int16, int16) override { return kResultFalse; }
    tresult PLUGIN_API onKeyUp(char16, int16, int16) override { return kResultFalse; }
    tresult PLUGIN_API onFocus(TBool) override { return kResultOk; }
    tresult PLUGIN_API getSize(ViewRect* rect) override {
        if (!rect) return kInvalidArgument;
        *rect = ViewRect(0, 0, scaled(width), scaled(height));
        return kResultOk;
    }
    tresult PLUGIN_API onSize(ViewRect* rect) override {
        if (!rect) return kInvalidArgument;
        if (hwnd) SetWindowPos(hwnd, nullptr, 0, 0, rect->getWidth(), rect->getHeight(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        return kResultOk;
    }
    tresult PLUGIN_API setFrame(IPlugFrame* next) override {
        if (next) next->addRef();
        if (frame) frame->release();
        frame = next;
        return kResultOk;
    }
    tresult PLUGIN_API canResize() override { return kResultFalse; }
    tresult PLUGIN_API checkSizeConstraint(ViewRect* rect) override { return getSize(rect); }

private:
    static LRESULT CALLBACK wndProc(HWND window, UINT message, WPARAM w, LPARAM l) {
        if (message == WM_NCCREATE) {
            auto* create = reinterpret_cast<CREATESTRUCTW*>(l);
            auto* self = static_cast<Editor*>(create->lpCreateParams);
            self->hwnd = window;
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        auto* self = reinterpret_cast<Editor*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (self) return self->message(window, message, w, l);
        return DefWindowProcW(window, message, w, l);
    }
    LRESULT message(HWND window, UINT msg, WPARAM w, LPARAM l) {
        switch (msg) {
            case WM_PAINT: paint(); return 0;
#ifdef STUMPWIZARD_STANDALONE
            case WM_PRINTCLIENT: paint(reinterpret_cast<HDC>(w)); return 0;
#endif
            case WM_ERASEBKGND: return 1;
            case WM_TIMER:
#ifdef STUMPWIZARD_STANDALONE
                refreshTuner();
#endif
                for (unsigned i = 0; i < rack::Count; ++i) {
                    if (lastPaint[i] != control.getParamNormalized(i)) {
                        InvalidateRect(window, nullptr, FALSE);
                        break;
                    }
                }
                return 0;
#ifdef STUMPWIZARD_STANDALONE
            case WM_MENUSELECT:
                if(ampMenu){
                    int item=LOWORD(w)-1;
                    setHint(reinterpret_cast<HMENU>(l)==ampMenu && item>=0 && item<rack::ampCount ? item : -1);
                    UpdateWindow(window);
                }
                return 0;
            case WM_MOUSEHOVER:
                if(!ampMenu && overAmp(logical(signedLow(l)),logical(signedHigh(l)))) setHint(ampNow());
                return 0;
            case WM_MOUSELEAVE:
                if(!ampMenu) setHint(-1);
                return 0;
#endif
            case WM_LBUTTONDOWN:
#ifdef STUMPWIZARD_STANDALONE
                setHint(-1);
#endif
                SetFocus(window);
                click(logical(signedLow(l)), logical(signedHigh(l)));
                return 0;
            case WM_LBUTTONDBLCLK: {
#ifdef STUMPWIZARD_STANDALONE
                if(board){
                    int x=logical(signedLow(l)),y=logical(signedHigh(l)),i=tileAt(x,y);
                    if(i>=0 && !(route[i]<18 && (x-26)%131>=84 && (y-101)%55<=26)) openTile(i);
                    return 0;
                }
#endif
                const int id = hitKnob(logical(signedLow(l)), logical(signedHigh(l)));
                if (id >= 0) {
                    finishDrag();
#ifdef SW_STANDALONE_AMPS
                    control.edit(id,effectsPage?rack::defaults[id]:rack::factory[ampNow()][id]);
#else
                    control.edit(id, rack::defaults[id]);
#endif
                    InvalidateRect(window, nullptr, FALSE);
                }
                return 0;
            }
            case WM_MOUSEMOVE:
#ifdef STUMPWIZARD_STANDALONE
                if(!ampMenu){
                    if(overAmp(logical(signedLow(l)),logical(signedHigh(l)))){
                        TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT),TME_HOVER|TME_LEAVE,window,350};
                        TrackMouseEvent(&tracking);
                    }else setHint(-1);
                }
                if(held>=0){
                    int i=tileAt(logical(signedLow(l)),logical(signedHigh(l)));
                    if(i!=hover){hover=i;InvalidateRect(window,nullptr,FALSE);}
                    return 0;
                }
#endif
                if (drag >= 0) {
                    const double sensitivity = (w & MK_SHIFT) ? 650. : 140.;
                    control.change(drag, dragStart + (dragY - logical(signedHigh(l))) / sensitivity);
                    InvalidateRect(window, nullptr, FALSE);
                }
                return 0;
            case WM_LBUTTONUP:
            case WM_CAPTURECHANGED:
#ifdef STUMPWIZARD_STANDALONE
                if(held>=0){
                    if(msg==WM_LBUTTONUP) moveTile(held,tileAt(logical(signedLow(l)),logical(signedHigh(l))));
                    held=hover=-1;
                    if(GetCapture()==window) ReleaseCapture();
                    InvalidateRect(window,nullptr,FALSE);
                }
#endif
                finishDrag();
                return 0;
            case WM_MOUSEWHEEL: {
                POINT p{signedLow(l), signedHigh(l)};
                ScreenToClient(window, &p);
                const int id = hitKnob(logical(p.x), logical(p.y));
                if (id >= 0) {
                    focused = id;
                    nudge(signedHigh(w) / 120. * ((LOWORD(w) & MK_SHIFT) ? .005 : .025));
                    return 0;
                }
                break;
            }
            case WM_KEYDOWN:
                if (focused >= 0 && (w == VK_UP || w == VK_DOWN || w == VK_LEFT || w == VK_RIGHT)) {
                    nudge((w == VK_UP || w == VK_RIGHT) ? .02 : -.02);
                    return 0;
                }
                break;
            case WM_NCDESTROY:
                SetWindowLongPtrW(window, GWLP_USERDATA, 0);
                hwnd = nullptr;
                break;
        }
        return DefWindowProcW(window, msg, w, l);
    }

    void finishDrag() {
        if (drag < 0) return;
        const auto id = drag;
        drag = -1;
        control.end(id);
        if (GetCapture() == hwnd) ReleaseCapture();
    }
    void nudge(double amount) {
        control.edit(focused, control.getParamNormalized(focused) + amount);
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    bool effectsPage{};
    int selected{};
#ifdef STUMPWIZARD_STANDALONE
#include "WindowsBoard.inc"
#endif
    void click(int x, int y) {
#ifdef STUMPWIZARD_STANDALONE
        if(y>=25 && y<=63 && x>=252 && x<=559){
            showPage(x<351?0:x<453?1:2);return;
        }
        if(board && y>=70){boardClick(x,y);return;}
        if(!board && !effectsPage && y>=168 && y<=207){
            const auto& face=rack::faces[ampNow()];
            if(x>=549 && x<=672) control.selectModel(ampNow(),true);
            else if(x>=456 && x<=540 && y>=172 && y<=205) applyPreset(rack::CustomBank::saveCommand);
            else if(x>=296 && x<=447 && face.toggle>=0)
                control.edit(face.toggle,control.getParamNormalized(face.toggle)<.5);
            focused=-1;
            InvalidateRect(hwnd,nullptr,FALSE);return;
        }
        if(effectsPage && y>=364 && y<=402 && x>=28 && x<=163){
            auto& info=rack::panels[selected];
            for(int i=0;i<info.count;++i){
                int id=info.controls[i].id;
                control.edit(id,rack::defaults[id]);
            }
            InvalidateRect(hwnd,nullptr,FALSE);return;
        }
#else
        if (x>=425 && x<=555 && y>=26 && y<=63) {
            finishDrag();
            effectsPage=!effectsPage;
            focused=-1;
        } else
#endif
        if (effectsPage && y>=83 && y<218 && x>=27 && x<681) {
            selected=(y-83)/45*6+(x-27)/109;
            focused=-1;
            if ((x-27)%109<28) {
                int id=rack::slot(selected);
                control.edit(id, control.getParamNormalized(id)<.5);
            }
        } else if (effectsPage && x>=28 && x<=172 && y>=270 && y<=310) {
            int id=rack::slot(selected);
            control.edit(id,control.getParamNormalized(id)<.5);
        } else if (effectsPage && x>=527 && x<=680 && y>=364 && y<=402) {
            control.edit(rack::FxBypass,control.getParamNormalized(rack::FxBypass)<.5);
        } else
        if (!effectsPage && y >= 103 && y <= 145) {
            if (x >= 28 && x <= 235) {
#ifdef SW_STANDALONE_AMPS
                presetList.rebuild(control.custom.available);
                const char* items[2*rack::ampCount+1]{};
                for(int i=0;i<presetList.count;++i) items[i]=presetList.titles[i];
                int row=menu(items,presetList.count-1,28,145,presetList.row(control.presetSelection()));
                if(row>=0 && row<presetList.count-1){
                    focused=-1;
                    applyPreset(presetList.commands[row]);
                }
#else
                const int choice = menu(rack::presets, rack::ampCount, 28, 145, matchedPreset());
                if (choice >= 0) {focused=-1;control.recall(choice);}
#endif
            } else if (x >= 250 && x <= 462) {
                const int choice = menu(rack::amps, rack::ampCount, 250, 145, rack::choice(control.getParamNormalized(rack::Amp), rack::ampCount-1));
#ifdef SW_STANDALONE_AMPS
                if(choice>=0){focused=-1;control.selectModel(choice);}
#else
                if (choice >= 0) control.edit(rack::Amp, rack::modelValue(choice));
#endif
            } else if (x >= 477 && x <= 680) {
                const int choice = menu(rack::cabs, rack::cabOff+1, 477, 145, rack::choice(control.getParamNormalized(rack::Cab), rack::cabOff));
                if (choice >= 0) control.edit(rack::Cab, rack::cabValue(choice));
            }
        } else if (x >= 571 && x <= 680 && y >= 26 && y <= 63) {
            control.edit(rack::Bypass, control.getParamNormalized(rack::Bypass) >= .5 ? 0 : 1);
        } else {
            const int id = hitKnob(x, y);
            if (id >= 0) {
                focused = drag = id;
                dragY = y;
                dragStart = control.getParamNormalized(id);
                control.begin(id);
                SetCapture(hwnd);
            }
        }
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    int menu(const char* const* choices, int count, int x, int y, int checked) {
        HMENU popup = CreatePopupMenu();
        if (!popup) return -1;
        for (int i = 0; i < count; ++i)
            AppendMenuA(popup, MF_STRING | (i == checked ? MF_CHECKED : 0), i + 1, choices[i]);
        POINT point{scaled(x), scaled(y)};
        ClientToScreen(hwnd, &point);
        UINT flags=TPM_RETURNCMD|TPM_LEFTALIGN|TPM_TOPALIGN;
#ifdef STUMPWIZARD_STANDALONE
        if(choices==rack::amps) ampMenu=popup;
        else
#endif
            flags|=TPM_NONOTIFY;
        const int result = TrackPopupMenu(popup, flags,
                                          point.x, point.y, 0, hwnd, nullptr);
#ifdef STUMPWIZARD_STANDALONE
        ampMenu=nullptr;
        setHint(-1);
#endif
        DestroyMenu(popup);
        return result - 1;
    }
#ifdef SW_STANDALONE_AMPS
    rack::PresetList presetList;
#else
    int matchedPreset() const {
        for (int p = 0; p < rack::ampCount; ++p) {
            bool same = true;
            for (unsigned i = 0; i < rack::Count; ++i)
                if ((i < rack::Bypass
#ifdef SW_STANDALONE_AMPS
                     || rack::ampControl(i)
#endif
                    ) && std::abs(control.getParamNormalized(i) - rack::factory[p][i]) > .0005)
                    same = false;
            if (same) return p;
        }
        return -1;
    }
#endif
    static int signedLow(LPARAM v) { return static_cast<short>(LOWORD(v)); }
    static int signedHigh(LPARAM v) { return static_cast<short>(HIWORD(v)); }
    int scaled(int v) const { return static_cast<int>(std::lround(v * scale)); }
    int logical(int v) const { return static_cast<int>(std::lround(v / scale)); }
    static int knobX(int i) { return 66 + i * 82; }
    int hitKnob(int x, int y) const {
#ifdef STUMPWIZARD_STANDALONE
        if(board) return -1;
#endif
        if (effectsPage) {
            const auto& panelInfo=rack::panels[selected];
            for(int i=0;i<panelInfo.count;++i)
                if (y>=229 && y<=350 && std::abs(x-rack::effectX(selected,i))<=40)
                    return panelInfo.controls[i].id;
            return -1;
        }
#ifdef SW_STANDALONE_AMPS
        int n=ampNow();
        if(y>=220 && y<350){
            for(int i=0;i<rack::faces[n].count;++i)
                if(std::abs(x-rack::faceX(n,i))<=41) return rack::faces[n].knobs[i].id;
        }
        if(y>=364 && y<=405 && x>=28 && x<682){
            int id=utilityIds[(x-28)/218];
            if(id==rack::Mic && rack::choice(control.getParamNormalized(rack::Cab),rack::cabOff)==rack::cabOff) return -1;
            return id;
        }
#else
        if (y>=366 && y<=403 && x>=405 && x<=680 &&
            rack::choice(control.getParamNormalized(rack::Amp),rack::ampCount-1)==rack::deluxe)
            return rack::Spring;
        if (y < 220 || y > 332) return -1;
        for (int i = 0; i < 8; ++i) if (std::abs(x - knobX(i)) <= 34) return knobIds[i];
#endif
        return -1;
    }

    void fill(HDC dc, int x, int y, int right, int bottom, COLORREF shade) const {
        RECT rect{scaled(x), scaled(y), scaled(right), scaled(bottom)};
        HBRUSH brush = CreateSolidBrush(shade);
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    }
    void box(HDC dc, int x, int y, int right, int bottom, COLORREF shade, COLORREF border, int radius = 8) const {
        HBRUSH brush = CreateSolidBrush(shade);
        HPEN pen = CreatePen(PS_SOLID, std::max(1, scaled(1)), border);
        HGDIOBJ savedPen = SelectObject(dc, pen), savedBrush = SelectObject(dc, brush);
        RoundRect(dc, scaled(x), scaled(y), scaled(right), scaled(bottom), scaled(radius), scaled(radius));
        SelectObject(dc, savedPen);
        SelectObject(dc, savedBrush);
        DeleteObject(pen);
        DeleteObject(brush);
    }
    void text(HDC dc, const char* str, int x, int y, int right, int bottom, int size, COLORREF shade,
              bool bold = false, bool centered = false) const {
        HFONT font = CreateFontA(-scaled(size), 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
        HGDIOBJ last = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, shade);
        RECT rect{scaled(x), scaled(y), scaled(right), scaled(bottom)};
        DrawTextA(dc, str, -1, &rect, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | (centered ? DT_CENTER : DT_LEFT));
        SelectObject(dc, last);
        DeleteObject(font);
    }
    void stroke(HDC dc, int x1, int y1, int x2, int y2, COLORREF shade, int weight = 1) const {
        HPEN pen = CreatePen(PS_SOLID, std::max(1, scaled(weight)), shade);
        HGDIOBJ last = SelectObject(dc, pen);
        MoveToEx(dc, scaled(x1), scaled(y1), nullptr);
        LineTo(dc, scaled(x2), scaled(y2));
        SelectObject(dc, last);
        DeleteObject(pen);
    }
    void circle(HDC dc, int cx, int cy, int r, COLORREF shade, COLORREF border) const {
        HBRUSH brush = CreateSolidBrush(shade);
        HPEN pen = CreatePen(PS_SOLID, std::max(1, scaled(1)), border);
        HGDIOBJ lastPen = SelectObject(dc, pen), lastBrush = SelectObject(dc, brush);
        Ellipse(dc, scaled(cx - r), scaled(cy - r), scaled(cx + r), scaled(cy + r));
        SelectObject(dc, lastPen);
        SelectObject(dc, lastBrush);
        DeleteObject(pen);
        DeleteObject(brush);
    }
    void select(HDC dc, const char* label, const char* value, int x, int right) const {
        text(dc, label, x, 82, right, 100, 11, muted, true);
        box(dc, x, 103, right, 145, RGB(42, 42, 42), rim);
        text(dc, value, x + 13, 103, right - 26, 145, std::strlen(value)>19?12:15, ink, true);
        stroke(dc, right - 22, 121, right - 17, 126, orange);
        stroke(dc, right - 17, 126, right - 12, 121, orange);
    }
    void knob(HDC dc, int i) const {
#ifdef SW_STANDALONE_AMPS
        const auto& knobInfo=effectsPage?rack::panels[selected].controls[i]:rack::faces[ampNow()].knobs[i];
        const int id=knobInfo.id;
        const int x=effectsPage?rack::effectX(selected,i):rack::faceX(ampNow(),i),y=266;
#else
        const int id = effectsPage ? rack::panels[selected].controls[i].id : knobIds[i];
        const int x = effectsPage ? rack::effectX(selected,i) : knobX(i), y = 266;
#endif
        const bool on = id != rack::Mic || rack::choice(lastPaint[rack::Cab], rack::cabOff) != rack::cabOff;
        const double value = lastPaint[id];
        COLORREF ticks=orange, inactive=rim, valueInk=muted;
#ifdef SW_STANDALONE_AMPS
        if(!effectsPage){
            const bool light=rack::ampStyles[ampNow()].light;
            ticks=light?RGB(20,20,20):RGB(255,205,116);
            inactive=light?RGB(130,90,52):RGB(126,123,117);
            valueInk=light?RGB(20,20,20):RGB(255,247,232);
        }
#endif
        for (int step = 0; step <= 20; ++step) {
            const float a = rack::pi * (135.f + 13.5f * step) / 180.f;
            const auto c = std::cos(a), s = std::sin(a);
            stroke(dc, x + int(c * 29), y + int(s * 29), x + int(c * 34), y + int(s * 34),
                   on && step <= value * 20. ? ticks : inactive, 2);
        }
        circle(dc, x, y + 2, 24, RGB(18, 19, 20), RGB(18, 19, 20));
        circle(dc, x, y, 23, RGB(51, 52, 53), focused == id ? orange : RGB(97, 94, 85));
        circle(dc, x, y, 16, RGB(56, 56, 56), RGB(65, 64, 61));
        const double a = rack::pi * (135. + 270. * value) / 180.;
        stroke(dc, x + int(std::cos(a) * 9), y + int(std::sin(a) * 9),
               x + int(std::cos(a) * 19), y + int(std::sin(a) * 19), on ? orange : muted, 2);
        char buffer[64];
        control.format(id, value, buffer, sizeof(buffer));
#ifdef SW_STANDALONE_AMPS
        if(!effectsPage){
            if(id==rack::Speed) std::snprintf(buffer,sizeof(buffer),"%.1f Hz",2+8*value);
            else if(id==rack::Notch){
                if(value==0) std::snprintf(buffer,sizeof(buffer),"Off");
                else std::snprintf(buffer,sizeof(buffer),"%.0f Hz",60+740*value);
            } else std::snprintf(buffer,sizeof(buffer),"%.1f",10*value);
        }
        text(dc,knobInfo.label,x-41,301,x+41,323,12,effectsPage?ink:valueInk,true,true);
#else
        text(dc, effectsPage ? rack::panels[selected].controls[i].label : rack::names[id], x - 41, 301, x + 41, 323, 12, on ? ink : muted, true, true);
#endif
        text(dc, buffer, x - 41, 325, x + 41, 342, 11, valueInk, false, true);
    }
    void paint(HDC printTarget=nullptr) {
        PAINTSTRUCT ps{};
        HDC target = printTarget ? printTarget : BeginPaint(hwnd, &ps);
        if (!target) return;
        HDC buffer = CreateCompatibleDC(target);
        RECT client{};
        GetClientRect(hwnd, &client);
        HBITMAP bitmap = CreateCompatibleBitmap(target, client.right, client.bottom);
        HGDIOBJ old = buffer && bitmap ? SelectObject(buffer, bitmap) : nullptr;
        HDC dc = old ? buffer : target;
        for (unsigned i = 0; i < rack::Count; ++i) lastPaint[i] = control.getParamNormalized(i);
        fill(dc, 0, 0, width, height, dark);
        fill(dc, 0, 0, width, 3, orange);
        if (!logo && resources)
            logo = static_cast<HICON>(LoadImageW(resources, MAKEINTRESOURCEW(IDI_STUMPWIZARD), IMAGE_ICON,
                                                scaled(46), scaled(46), LR_DEFAULTCOLOR));
        if (logo) DrawIconEx(dc, scaled(28), scaled(22), logo, scaled(46), scaled(46), 0, nullptr, DI_NORMAL);
#ifdef STUMPWIZARD_STANDALONE
        paintTabs(dc);
        paintTuner(dc);
#else
        text(dc, product, 87, 18, 422, 55, 21, ink, true);
        text(dc, vendor, 88, 53, 537, 70, 12, orange, true);
#endif
        const bool bypassed = lastPaint[rack::Bypass] >= .5;
        box(dc, 571, 26, 680, 63, panel, bypassed ? orange : rim);
        circle(dc, 588, 44, 4, bypassed ? orange : rim, bypassed ? orange : rim);
        text(dc, "Bypass", 602, 26, 672, 63, 14, bypassed ? orange : ink, true);
#ifdef STUMPWIZARD_STANDALONE
        if(board) paintBoard(dc);
        else
#else
        box(dc,425,26,555,63,panel,effectsPage ? orange : rim);
        text(dc,effectsPage ? "Amp / Cab" : "FX Rack",425,26,555,63,15,orange,true,true);
#endif
        if (effectsPage) {
            for(int i=0;i<18;++i) {
                int x=27+109*(i%6), y=83+45*(i/6);
                bool active=lastPaint[rack::slot(i)]>=.5;
                box(dc,x,y,x+105,y+39,panel,selected==i ? orange : rim);
#ifdef STUMPWIZARD_STANDALONE
                switchAt(dc,x+3,y+13,active,tint(pedals[i]));
                text(dc,rack::modules[i],x+31,y,x+104,y+39,11,active ? ink : muted,true);
#else
                circle(dc,x+14,y+20,5,active ? orange : dark,active ? orange : muted);
                text(dc,rack::modules[i],x+25,y,x+104,y+39,12,active ? ink : muted,true);
#endif
            }
            box(dc,27,222,681,356,panel,rim);
            bool active=lastPaint[rack::slot(selected)]>=.5, mutedFX=lastPaint[rack::FxBypass]>=.5;
            text(dc,rack::modules[selected],30,230,176,264,17,ink,true,true);
#ifdef STUMPWIZARD_STANDALONE
            text(dc,stageName(),30,312,176,341,11,tint(pedals[selected]),true,true);
#else
            text(dc,selected<4 ? "PRE AMP" : selected<16 ? "POST CAB" : "OUTPUT",30,312,176,341,11,muted,true,true);
#endif
            box(dc,38,270,170,310,dark,active ? orange : rim);
            text(dc,active ? "Effect on" : "Effect off",38,270,170,310,14,active ? orange : muted,true,true);
            stroke(dc,179,236,179,342,rim);
            for (int i=0;i<rack::panels[selected].count;++i) knob(dc,i);
            box(dc,527,364,680,402,dark,mutedFX ? orange : rim);
            text(dc,mutedFX ? "FX bypassed" : "Bypass FX",527,364,680,402,14,mutedFX ? orange : ink,true,true);
#ifdef STUMPWIZARD_STANDALONE
            button(dc,28,366,135,"Reset effect");
            text(dc,"Select a pedal to edit. Flip its switch to enable.",177,369,518,397,12,muted);
#else
            text(dc,"Select an effect. Click its light to toggle. Double-click a knob to reset.",28,369,518,397,12,muted);
#endif
        } else {
#ifdef SW_STANDALONE_AMPS
        presetList.rebuild(control.custom.available);
        const char* title=presetList.titles[presetList.row(control.presetSelection())];
        select(dc,"PRESET / CUSTOM",title,28,235);
#else
        const int preset = matchedPreset();
        select(dc, "PRESET", preset < 0 ? "Custom" : rack::presets[preset], 28, 235);
#endif
        select(dc, "AMP MODEL", rack::amps[rack::choice(lastPaint[rack::Amp], rack::ampCount-1)], 250, 462);
        const int cabinetIndex=rack::choice(lastPaint[rack::Cab],rack::cabOff);
#ifdef SW_STANDALONE_AMPS
        const char* cabCaption=cabinetIndex==rack::pairedCab[ampNow()]?"CABINET  /  MATCHED":"CABINET  /  CUSTOM";
#else
        const char* cabCaption="CABINET";
#endif
        select(dc,cabCaption,rack::cabs[cabinetIndex],477,680);
        box(dc, 28, 165, 680, 360, panel, rim, 12);
#ifdef SW_STANDALONE_AMPS
        paintAmp(dc);
#else
        text(dc, "GAIN", 46, 181, 151, 210, 11, orange, true);
        text(dc, "AMP EQ", 223, 181, 471, 210, 11, orange, true, true);
        text(dc, "CAB / OUT", 533, 181, 658, 210, 11, orange, true);
        stroke(dc, 45, 213, 663, 213, rim);
        stroke(dc, 188, 222, 188, 341, rim);
        stroke(dc, 516, 222, 516, 341, rim);
        for (int i = 0; i < 8; ++i) knob(dc, i);
        text(dc, "Drag or scroll to adjust. Double-click to reset.", 29, 369, 400, 397, 12, muted);
        if (rack::choice(lastPaint[rack::Amp],rack::ampCount-1)==rack::deluxe) {
            char amount[32];
            control.format(rack::Spring,lastPaint[rack::Spring],amount,sizeof(amount));
            box(dc,405,366,680,403,panel,focused==rack::Spring ? orange : rim);
            text(dc,"SPRING",418,366,482,403,12,ink,true);
            stroke(dc,485,384,612,384,rim,3);
            const int end=485+int(127*lastPaint[rack::Spring]);
            stroke(dc,485,384,end,384,orange,3);
            circle(dc,end,384,5,orange,orange);
            text(dc,amount,620,366,675,403,12,ink,true,true);
        }
#endif
        }
#ifdef STUMPWIZARD_STANDALONE
        drawHint(dc);
#endif
        if (old) {
            BitBlt(target, 0, 0, client.right, client.bottom, buffer, 0, 0, SRCCOPY);
            SelectObject(buffer, old);
        }
        if (bitmap) DeleteObject(bitmap);
        if (buffer) DeleteDC(buffer);
        if(!printTarget) EndPaint(hwnd, &ps);
    }

    Counted<Editor> refs;
    Controller& control;
    IPlugFrame* frame{};
    HWND hwnd{};
    HMODULE resources{};
    HICON logo{};
    float scale{1};
    rack::Values lastPaint{};
    int focused{-1}, drag{-1}, dragY{};
    double dragStart{};
};
