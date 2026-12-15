#include "Frameworks.h"
#include <cstring>
#include "Rack.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
using namespace Steinberg;
using namespace Steinberg::Vst;
#ifdef STUMPWIZARD_STANDALONE
#include "MacAudio.h"
IEditController* createStandaloneRackController();
#endif
void macRackEdit(IEditController*,int,double);
void macRackPreset(IEditController*,int);
static NSString* str(const char* s){return [NSString stringWithUTF8String:s];}
static constexpr int W=850,H=488;

@interface SWRackPanel140 : NSView {
    IEditController* ctl;
    NSPopUpButton *preset,*amp,*cab,*module;
    NSButton *bypass,*fxBypass,*enabled;
    NSSlider* sliders[15];
    NSTextField *labels[15],*values[15],*stage;
    int ids[15],selected;
    NSTimer* timer;
#ifdef STUMPWIZARD_STANDALONE
    MacAudio* audio;
    NSButton* start;
    NSTextField* status;
    bool waiting;
#endif
}
-(instancetype)initWithRack:(IEditController*)controller;
-(void)shutdown;
-(void)refresh:(id)sender;
-(void)edit:(NSControl*)sender;
@end

@implementation SWRackPanel140
-(void)drawRect:(NSRect)dirty {
    [[NSColor colorWithCalibratedWhite:.14 alpha:1.] setFill];
    NSRectFill(dirty);
}
-(BOOL)isFlipped { return YES; }
-(NSTextField*)label:(NSString*)s x:(int)x y:(int)y width:(int)w size:(int)size {
    NSTextField* v=[NSTextField labelWithString:s];
    [v setFrame:NSMakeRect(x,y,w,24)];
    if(size){ [v setFont:[NSFont boldSystemFontOfSize:size]]; [v setTextColor:[NSColor systemOrangeColor]]; }
    [self addSubview:v]; return v;
}
-(NSButton*)button:(NSString*)s tag:(int)t x:(int)x y:(int)y width:(int)w check:(BOOL)check {
    NSButton* v=check ? [NSButton checkboxWithTitle:s target:self action:@selector(edit:)]
                      : [NSButton buttonWithTitle:s target:self action:@selector(edit:)];
    [v setFrame:NSMakeRect(x,y,w,28)]; [v setTag:t]; [self addSubview:v]; return v;
}
-(NSPopUpButton*)menu:(const char* const*)items count:(int)n tag:(int)t x:(int)x y:(int)y width:(int)w {
    NSPopUpButton* v=[[[NSPopUpButton alloc] initWithFrame:NSMakeRect(x,y,w,30) pullsDown:NO] autorelease];
    for(int i=0;i<n;++i) [v addItemWithTitle:str(items[i])];
    [v setTag:t]; [v setTarget:self]; [v setAction:@selector(edit:)]; [self addSubview:v]; return v;
}
-(instancetype)initWithRack:(IEditController*)controller {
    int height=H;
#ifdef STUMPWIZARD_STANDALONE
    height+=70;
#endif
    self=[super initWithFrame:NSMakeRect(0,0,W,height)];
    if(!self) return nil;
    ctl=controller; ctl->addRef();
    [self setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]];
    [self label:@"STUMPWIZARD   /   AMP RACK" x:22 y:14 width:395 size:19];
    [self label:@"STUDIO FX" x:442 y:16 width:160 size:16];
    bypass=[self button:@"Bypass" tag:100 x:315 y:10 width:105 check:YES];
    fxBypass=[self button:@"Bypass FX" tag:101 x:713 y:10 width:123 check:YES];
    preset=[self menu:rack::presets count:rack::ampCount tag:102 x:18 y:48 width:188];
    [preset addItemWithTitle:@"Custom"];
    amp=[self menu:rack::amps count:rack::ampCount tag:103 x:210 y:48 width:201];
    cab=[self menu:rack::cabs count:6 tag:104 x:18 y:82 width:188];
    [self label:@"Cabinet" x:217 y:89 width:180 size:0];
    module=[self menu:rack::modules count:18 tag:105 x:438 y:48 width:224];
    enabled=[self button:@"Effect on" tag:106 x:680 y:49 width:145 check:YES];
    stage=[self label:@"" x:443 y:89 width:370 size:12];
    for(int i=0;i<15;++i){
        int x=i<9?22:443, y=i<9?120+39*i:120+43*(i-9);
        labels[i]=[self label:@"" x:x y:y+4 width:94 size:0];
        sliders[i]=[[[NSSlider alloc] initWithFrame:NSMakeRect(x+92,y,200,26)] autorelease];
        [sliders[i] setMinValue:0]; [sliders[i] setMaxValue:1]; [sliders[i] setContinuous:YES];
        [sliders[i] setTrackFillColor:[NSColor systemOrangeColor]];
        [sliders[i] setTag:i]; [sliders[i] setTarget:self]; [sliders[i] setAction:@selector(edit:)];
        [self addSubview:sliders[i]];
        values[i]=[self label:@"" x:x+301 y:y+4 width:91 size:0];
    }
    [self button:@"Reset effect" tag:107 x:439 y:388 width:140 check:NO];
    [self label:@"Choose an effect, then select Effect on." x:443 y:429 width:384 size:0];
    [self label:@"Amp presets preserve your effects." x:443 y:452 width:384 size:0];
#ifdef STUMPWIZARD_STANDALONE
    audio=new MacAudio;
    start=[self button:@"Start" tag:108 x:18 y:505 width:112 check:NO];
    status=[self label:@"Uses the input and output selected in System Settings > Sound." x:140 y:511 width:695 size:0];
#endif
    [self refresh:nil];
    timer=[NSTimer scheduledTimerWithTimeInterval:.08 target:self selector:@selector(refresh:) userInfo:nil repeats:YES];
    return self;
}
-(void)change:(int)key value:(double)v {
    // Notify the host through the same controller gesture path as Windows.
    macRackEdit(ctl,key,v);
}
-(void)edit:(NSControl*)sender {
    int t=int([sender tag]), k=rack::slot(selected);
    if(t>=0 && t<15) [self change:ids[t] value:[sender doubleValue]];
    else if(t==100) [self change:rack::Bypass value:[bypass state]];
    else if(t==101) [self change:rack::FxBypass value:[fxBypass state]];
    else if(t==102){
        int n=int([preset indexOfSelectedItem]);
        if(n>=0 && n<rack::ampCount) macRackPreset(ctl,n);
    } else if(t==103) [self change:rack::Amp value:rack::modelValue(int([amp indexOfSelectedItem]))];
    else if(t==104) [self change:rack::Cab value:[cab indexOfSelectedItem]/5.];
    else if(t==105) selected=std::clamp(int([module indexOfSelectedItem]),0,17);
    else if(t==106) [self change:k value:[enabled state]];
    else if(t==107){
        const auto& panel=rack::panels[selected];
        for(int i=0;i<panel.count;++i){
            int key=panel.controls[i].id;
            [self change:key value:rack::defaults[key]];
        }
    }
#ifdef STUMPWIZARD_STANDALONE
    else if(t==108){
        if(audio->input){ audio->stop(); [status setStringValue:@"Stopped"]; }
        else {
            NSInteger auth=[AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];
            if(auth==0){
                waiting=true; [start setEnabled:NO];
                [status setStringValue:@"Allow microphone access to use your instrument input."];
                [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL granted){(void)granted;}];
            } else if(auth!=3) [status setStringValue:@"Allow microphone access under Privacy & Security in System Settings."];
            else {
                int err=audio->start();
                if(err) [status setStringValue:[NSString stringWithFormat:@"Audio error %d. Check your default input and output.",err]];
            }
        }
    }
#endif
    [self refresh:nil];
}
-(void)refresh:(id)sender {
    if(!ctl) return;
    rack::Values p;
    for(int i=0;i<rack::Count;++i){
        p[i]=ctl->getParamNormalized(i);
#ifdef STUMPWIZARD_STANDALONE
        audio->params[i].store(p[i],std::memory_order_relaxed);
#endif
    }
    int n=rack::choice(p[rack::Amp],rack::ampCount-1);
    bool same=true;
    for(int i=0;i<rack::Bypass;++i) if(std::abs(p[i]-rack::factory[n][i])>.0005) same=false;
    [preset selectItemAtIndex:same?n:rack::ampCount];
    [amp selectItemAtIndex:n]; [cab selectItemAtIndex:rack::choice(p[rack::Cab],5)];
    [bypass setState:p[rack::Bypass]>=.5]; [fxBypass setState:p[rack::FxBypass]>=.5];
    [enabled setState:p[rack::slot(selected)]>=.5];
    [stage setStringValue:selected<4?@"PRE AMP":selected<16?@"POST CAB":@"OUTPUT"];
    auto& panel=rack::panels[selected];
    for(int i=0;i<15;++i){
        BOOL hide=(i==8 && n!=rack::deluxe) || i>=9+panel.count;
        [labels[i] setHidden:hide]; [values[i] setHidden:hide]; [sliders[i] setHidden:hide];
        if(hide) continue;
        int key=i<8 ? rack::Input+i : i==8 ? int(rack::Spring) : panel.controls[i-9].id;
        ids[i]=key;
        [labels[i] setStringValue:str(i<8?rack::names[key]:i==8?"Spring":panel.controls[i-9].label)];
        [sliders[i] setDoubleValue:p[key]];
        String128 text{}; ctl->getParamStringByValue(key,p[key],text);
        char ascii[128]{};
        for(int j=0;j<127 && text[j];++j) ascii[j]=char(text[j]);
        [values[i] setStringValue:str(ascii)];
    }
#ifdef STUMPWIZARD_STANDALONE
    if(waiting && [AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio]!=0){
        waiting=false; [start setEnabled:YES];
        [status setStringValue:@"Click Start to monitor your input."];
    }
    if(audio->input && !audio->running){audio->stop(); [status setStringValue:@"Stream interrupted. Check devices and restart."];}
    [start setTitle:audio->running?@"Stop":@"Start"];
    if(audio->running) [status setStringValue:[NSString stringWithFormat:@"Live    /    48 kHz    /    Input peak  %.1f dBFS",20*std::log10(std::max(1e-6,double(audio->peak.load())))]];
#endif
}
-(void)shutdown {
    [timer invalidate]; timer=nil;
#ifdef STUMPWIZARD_STANDALONE
    delete audio; audio=nullptr;
#endif
    if(ctl){ctl->release();ctl=nullptr;}
}
-(void)dealloc { [self shutdown]; [super dealloc]; }
@end

#ifdef STUMPWIZARD_STANDALONE
@interface SWRackDelegate140 : NSObject
@end
@implementation SWRackDelegate140
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {return YES;}
@end
int main(){
    @autoreleasepool {
        NSApplication* app=[NSApplication sharedApplication];
        [app setActivationPolicy:0];
        SWRackDelegate140* delegate=[[SWRackDelegate140 alloc] init];
        [app setDelegate:(id)delegate];
        IEditController* controller=createStandaloneRackController();
        if(!controller) return 1;
        controller->initialize(nullptr);
        SWRackPanel140* panel=[[SWRackPanel140 alloc] initWithRack:controller];
        NSWindow* window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,W,H+70)
            styleMask:7 backing:2 defer:NO];
        [window setReleasedWhenClosed:NO];
        [window setTitle:@"Stumpwizard Amp Rack"];
        [window setContentView:panel];
        [window center]; [window makeKeyAndOrderFront:nil];
        [app activateIgnoringOtherApps:YES];
        [app run];
        [panel shutdown]; [panel release]; [window release];
        controller->terminate(); controller->release(); [delegate release];
    }
    return 0;
}
IPlugView* makeMacEditor(IEditController*) {return nullptr;}
#else
class MacEditor final : public IPlugView {
    IEditController* ctl;
    SWRackPanel140* view{};
    std::atomic<uint32> refs{1};
public:
    explicit MacEditor(IEditController* c):ctl(c){ctl->addRef();}
    ~MacEditor(){removed();ctl->release();}
    tresult queryInterface(const TUID iid,void** result) override {
        if(!result) return kInvalidArgument;
        *result=nullptr;
        if(std::memcmp(iid,IPlugView_iid,16) && std::memcmp(iid,FUnknown_iid,16)) return kNoInterface;
        *result=static_cast<IPlugView*>(this); addRef(); return kResultOk;
    }
    uint32 addRef() override {return ++refs;}
    uint32 release() override {auto n=--refs; if(!n) delete this; return n;}
    tresult isPlatformTypeSupported(FIDString t) override {
        return t && !std::strcmp(t,kPlatformTypeNSView)?kResultOk:kResultFalse;
    }
    tresult attached(void* parent,FIDString t) override {
        if(!parent || view || isPlatformTypeSupported(t)!=kResultOk) return kResultFalse;
        view=[[SWRackPanel140 alloc] initWithRack:ctl];
        if(!view) return kResultFalse;
        [(NSView*)parent addSubview:view]; return kResultOk;
    }
    tresult removed() override {
        [view shutdown]; [view removeFromSuperview]; [view release]; view=nil; return kResultOk;
    }
    tresult getSize(ViewRect* size) override {if(!size) return kInvalidArgument; *size=ViewRect(0,0,W,H); return kResultOk;}
    tresult onSize(ViewRect* size) override {return size && size->getWidth()==W && size->getHeight()==H ? kResultOk:kResultFalse;}
    tresult onFocus(TBool) override {return kResultOk;}
    tresult setFrame(IPlugFrame*) override {return kResultOk;}
    tresult canResize() override {return kResultFalse;}
    tresult checkSizeConstraint(ViewRect* size) override {return getSize(size);}
    tresult onWheel(float) override {return kResultFalse;}
    tresult onKeyDown(Steinberg::char16,int16,int16) override {return kResultFalse;}
    tresult onKeyUp(Steinberg::char16,int16,int16) override {return kResultFalse;}
};
IPlugView* makeMacEditor(IEditController* ctl){return new MacEditor(ctl);}
#endif
