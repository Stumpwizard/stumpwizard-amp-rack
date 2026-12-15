// Windows smoke test. Pass the path to the inner VST3 binary.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include "Rack.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
using namespace Steinberg;
using namespace Steinberg::Vst;
#define CHECK(x) if (!(x)) { std::printf("Failed line %d\n", __LINE__); return 1; }
int main(int argc,char** argv) {
    CHECK(argc==2)
    auto module=LoadLibraryA(argv[1]);
    CHECK(module)
    auto factoryFn=reinterpret_cast<IPluginFactory*(PLUGIN_API*)()>(GetProcAddress(module,"GetPluginFactory"));
    CHECK(factoryFn)
    auto factory=factoryFn();
    PClassInfo info{};
    CHECK(factory->getClassInfo(1,&info)==kResultOk)
    void* ptr=nullptr;
    CHECK(factory->createInstance(info.cid,IEditController_iid,&ptr)==kResultOk)
    auto ctl=static_cast<IEditController*>(ptr);
    ctl->initialize(nullptr);
    auto view=ctl->createView(ViewType::kEditor);
    HWND parent=CreateWindowW(L"STATIC",L"Test",WS_POPUP,0,0,708,410,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    CHECK(view && view->attached(parent,kPlatformTypeHWND)==kResultOk)
    HWND child=GetWindow(parent,GW_CHILD);
    CHECK(child)
    auto click=[&](int x,int y){
        SendMessageW(child,WM_LBUTTONDOWN,0,MAKELPARAM(x,y));
        SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(x,y));
    };
    click(495,42);
    for(int n=0;n<18;++n) {
        click(41+109*(n%6),103+45*(n/6));
        CHECK(ctl->getParamNormalized(rack::slot(n))==1)
        for(int i=0;i<rack::panels[n].count;++i) {
            int id=rack::panels[n].controls[i].id;
            int x=rack::effectX(n,i);
            for(double test : {0.,.3,.75,1.}) {
                double plain=ctl->normalizedParamToPlain(id,test);
                CHECK(std::abs(ctl->plainParamToNormalized(id,plain)-test)<.00001)
            }
            SendMessageW(child,WM_LBUTTONDOWN,0,MAKELPARAM(x,266));
            SendMessageW(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x,rack::defaults[id]>.5 ? 280 : 250));
            SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(x,266));
            CHECK(ctl->getParamNormalized(id)!=rack::defaults[id])
            SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(x,266));
            CHECK(ctl->getParamNormalized(id)==rack::defaults[id])
        }
        click(100,290);
        CHECK(ctl->getParamNormalized(rack::slot(n))==0)
    }
    click(590,384);
    CHECK(ctl->getParamNormalized(rack::FxBypass)==1)
    click(495,42);
    CHECK(ctl->getParameterCount()==rack::Count)
    ParameterInfo amp{};
    CHECK(ctl->getParameterInfo(rack::Amp,amp)==kResultOk && amp.stepCount==7)
    for(int i=0;i<rack::ampCount;++i) {
        ctl->setParamNormalized(rack::Amp,rack::modelValue(i));
        String128 name{};
        CHECK(ctl->getParamStringByValue(rack::Amp,rack::modelValue(i),name)==kResultOk)
        ParamValue value{};
        CHECK(ctl->getParamValueByString(rack::Amp,name,value)==kResultOk && value==rack::modelValue(i))
        SendMessageW(child,WM_LBUTTONDOWN,0,MAKELPARAM(540,384));
        SendMessageW(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(540,360));
        SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(540,360));
        CHECK((ctl->getParamNormalized(rack::Spring)>.22)==(i==rack::deluxe))
        SendMessageW(child,WM_LBUTTONDBLCLK,0,MAKELPARAM(540,384));
        CHECK(ctl->getParamNormalized(rack::Spring)==.22)
    }
    click(600,45);
    CHECK(ctl->getParamNormalized(rack::Bypass)==1)
    view->removed();
    view->release();
    DestroyWindow(parent);
    ctl->terminate();
    ctl->release();
    factory->release();
    FreeLibrary(module);
    std::puts("Passed amp names, Spring control, navigation, 18 switches, 82 knob drags and resets, both bypasses.");
}


