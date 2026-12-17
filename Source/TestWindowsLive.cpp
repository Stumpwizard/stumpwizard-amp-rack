// Build with Plugin.cpp and -DSTUMPWIZARD_STANDALONE.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include "WindowsLive.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
using namespace Steinberg;
using namespace Steinberg::Vst;
IEditController* createStandaloneRackController();
#define CHECK(x) do { if(!(x)){ std::printf("Failed line %d\n",__LINE__); return 1; } } while(0)
int main(){
    for(unsigned rate:{44100,48000,88200,96000,192000}){
        tuner::Samples samples;
        for(int note:{40,45,50,55,59,64,69,76}) for(int cents:{-19,0,17}){
            winlive::meter.clear();
            double hz=440*std::pow(2.,(note-69+cents*.01)/12);
            for(unsigned i=0;i<rate/2;++i){
                double x=6.28318530718*hz*i/rate;
                winlive::meter.push(float(.17*std::sin(x)+.2*std::sin(2*x+.2)+.09*std::sin(3*x-.3)),rate);
            }
            CHECK(winlive::meter.feed.read(samples));
            auto pitch=tuner::estimate(samples);
            CHECK(pitch.midi==note && std::abs(pitch.cents-cents)<2.5);
        }
    }
    std::puts("120 dry tuner fixtures passed");
    auto ctl=createStandaloneRackController();
    ctl->initialize(nullptr);
    auto view=ctl->createView(ViewType::kEditor);
    HWND parent=CreateWindowW(L"STATIC",L"Test",WS_POPUP,0,0,708,490,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    CHECK(view && view->attached(parent,kPlatformTypeHWND)==kResultOk);
    HWND child=GetWindow(parent,GW_CHILD);
    CHECK(child);
    auto send=[&](UINT msg,int x,int y){ SendMessageW(child,msg,msg==WM_MOUSEMOVE?MK_LBUTTON:0,MAKELPARAM(x,y)); };
    auto click=[&](int x,int y){send(WM_LBUTTONDOWN,x,y);send(WM_LBUTTONUP,x,y);};
    auto route=[](){ rack::PatchOrder order{}; winlive::routing.read(order); return order; };
    click(500,42);
    click(128,115);
    CHECK(ctl->getParamNormalized(rack::slot(0))==1);
    send(WM_LBUTTONDOWN,60,132);send(WM_MOUSEMOVE,580,132);
    CHECK(route()==rack::defaultPatch);
    send(WM_LBUTTONUP,580,132);
    CHECK(route()[4]==0 && route()[3]==rack::PatchAmp);
    auto moved=route();
    send(WM_LBUTTONDOWN,580,132);send(WM_LBUTTONUP,-10,-10);
    CHECK(route()==moved);
    click(60,342);CHECK(route()[3]==0);
    click(150,342);CHECK(route()==moved);
    click(550,342);CHECK(route()==rack::defaultPatch);
    CHECK(ctl->getParamNormalized(rack::slot(0))==1);
    click(128,115);
    for(int i=0;i<20;++i){
        int id=rack::defaultPatch[i], x=26+131*(i%5), y=101+55*(i/5);
        click(500,42);
        if(id>=18) continue;
        click(x+104,y+11);
        CHECK(ctl->getParamNormalized(rack::slot(id))==1);
        send(WM_LBUTTONDBLCLK,x+42,y+29);
        click(85,290);
        CHECK(ctl->getParamNormalized(rack::slot(id))==0);
        for(int j=0;j<rack::panels[id].count;++j){
            int key=rack::panels[id].controls[j].id;
            int kx=rack::effectX(id,j);
            send(WM_LBUTTONDOWN,kx,266);send(WM_MOUSEMOVE,kx,rack::defaults[key]>.5?285:245);send(WM_LBUTTONUP,kx,266);
            CHECK(ctl->getParamNormalized(key)!=rack::defaults[key]);
            click(80,382);
            CHECK(ctl->getParamNormalized(key)==rack::defaults[key]);
        }
    }
    click(300,42);
    HDC screen=GetDC(nullptr);
    HDC preview=CreateCompatibleDC(screen);
    HBITMAP surface=CreateCompatibleBitmap(screen,708,490);
    HGDIOBJ old=SelectObject(preview,surface);
    ReleaseDC(nullptr,screen);
    auto sample=[&](){
        SendMessageW(child,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(preview),PRF_CLIENT);
        return GetPixel(preview,42,230);
    };
    // Check visual confirmation with intermittent input.
    {
        winlive::meter.clear();
        winlive::meter.live=true;
        unsigned sampleIndex=0;
        for(int frame=0;frame<25;++frame){
            if(frame%5!=4) for(int i=0;i<2400;++i){
                double phase=6.28318530718*110.*sampleIndex++/48000.;
                winlive::meter.push(float(.2*std::sin(phase)),48000);
            }
            SendMessageW(child,WM_TIMER,1,0);
            sample();
            if(frame>=6) CHECK(GetPixel(preview,351,450)==RGB(104,220,167));
        }
        winlive::meter.clear();
        SendMessageW(child,WM_TIMER,1,0);
    }
    std::puts("Intermittent A: green center passed");
    int checked=0;
    rack::Engine engine;
    engine.prepare(48000);
    std::array<float,10000> result{};
    for(int n=0;n<rack::ampCount;++n){
        ctl->setParamNormalized(rack::Amp,rack::modelValue(n));
        click(599,186);
        const auto& style=rack::ampStyles[n];
        const auto rgb=style.background;
        CHECK(style.description[0] && sample()==RGB(rgb>>16,rgb>>8,rgb));
        send(WM_MOUSEHOVER,332,121);
        CHECK(sample()==RGB(19,20,22));
        send(WM_MOUSELEAVE,0,0);
        CHECK(sample()==RGB(rgb>>16,rgb>>8,rgb));
        send(WM_MOUSEHOVER,78,186);
        CHECK(sample()==RGB(19,20,22));
        send(WM_MOUSEMOVE,420,252);
        CHECK(sample()==RGB(rgb>>16,rgb>>8,rgb));
        const auto& face=rack::faces[n];
        for(int i=0;i<face.count+(face.toggle>=0);++i){
            int id=i==face.count?face.toggle:face.knobs[i].id;
            double init=rack::factory[n][id];
            CHECK(ctl->getParamNormalized(id)==init);
            if(i==face.count) click(408,187);
            else {
                int x=rack::faceX(n,i);
                send(WM_LBUTTONDOWN,x,266);
                send(WM_MOUSEMOVE,x,init>.5?290:240);
                send(WM_LBUTTONUP,x,266);
            }
            CHECK(ctl->getParamNormalized(id)!=init);
            click(600,186);
            CHECK(ctl->getParamNormalized(id)==init);
            auto p=rack::factory[n];
            if(id==rack::Speed) p[rack::Intensity]=.8;
            double diff=0;
            for(int pass=0;pass<2;++pass){
                p[id]=pass;
                engine.reset(); engine.controls(p);
                for(int t=0;t<int(result.size());++t){
                    float sample=.14f*std::sin(.014f*t)+.08f*std::sin(.105f*t)+.05f*std::sin(.67f*t);
                    float* ptr[]={&sample};
                    engine.frame(ptr,ptr,1,0);
                    CHECK(std::isfinite(sample));
                    if(!pass) result[t]=sample;
                    else diff+=std::abs(sample-result[t]);
                }
            }
            if(diff<.001) std::printf("No response %d %s\n",n,rack::names[id]);
            CHECK(diff>.001);
            ++checked;
        }
    }
    std::printf("%d model controls passed UI and audio checks\n",checked);
    SelectObject(preview,old); DeleteObject(surface); DeleteDC(preview);
    std::puts("All panel colors, amp hover targets and dismissal checks passed");
    view->removed(); view->release(); DestroyWindow(parent); ctl->terminate(); ctl->release();
    std::puts("Patch drag, cancellation, steps, restore, 18 switches and 82 effect controls passed");
}
