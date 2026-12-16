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

#ifdef STUMPWIZARD_STANDALONE
@interface SWLargeKnob : NSSlider
@end
@implementation SWLargeKnob
-(BOOL)isFlipped { return YES; }
-(void)drawRect:(NSRect)dirty {
    const NSRect b=[self bounds];
    const double x=NSMidX(b), y=NSMidY(b), r=std::min(b.size.width,b.size.height)/2.-5.;
    const double v=std::clamp([self doubleValue],0.,1.);
    auto at=[&](double angle,double radius) {
        const double k=angle*3.141592653589793/180.;
        return NSMakePoint(x+std::cos(k)*radius,y+std::sin(k)*radius);
    };
    auto ring=[&](double fraction, NSColor* color) {
        if(fraction<=0.) return;
        NSBezierPath* path=[NSBezierPath bezierPath];
        [path moveToPoint:at(135.,r)];
        for(int i=1;i<=54;++i) [path lineToPoint:at(135.+270.*fraction*i/54.,r)];
        [path setLineWidth:5.]; [path setLineCapStyle:NSLineCapStyleRound];
        [color setStroke]; [path stroke];
    };
    ring(1.,[NSColor colorWithCalibratedWhite:.39 alpha:1.]);
    ring(v,[NSColor systemOrangeColor]);
    const double cap=r-10.;
    NSBezierPath* face=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x-cap,y-cap,2.*cap,2.*cap)];
    [[NSColor colorWithCalibratedWhite:.24 alpha:1.] setFill]; [face fill];
    [[NSColor colorWithCalibratedWhite:.57 alpha:1.] setStroke]; [face setLineWidth:1.]; [face stroke];
    NSBezierPath* pointer=[NSBezierPath bezierPath];
    [pointer moveToPoint:at(135.+270.*v,cap*.35)];
    [pointer lineToPoint:at(135.+270.*v,cap*.83)];
    [pointer setLineWidth:4.]; [pointer setLineCapStyle:NSLineCapStyleRound];
    [[NSColor systemOrangeColor] setStroke]; [pointer stroke];
}
-(void)setDoubleValue:(double)value {
    [super setDoubleValue:value];
    [self setNeedsDisplay:YES];
}
-(void)adjustBy:(double)delta {
    const double before=[self doubleValue];
    const double after=std::clamp(before+delta,0.,1.);
    if(after==before) return;
    [self setDoubleValue:after];
    [self sendAction:[self action] to:[self target]];
}
-(void)mouseDown:(NSEvent*)event {
    if(![self isEnabled]) return;
    [[self window] makeFirstResponder:self];
    double last=[event locationInWindow].y;
    for(;;) {
        NSEvent* next=[[self window] nextEventMatchingMask:NSEventMaskLeftMouseDragged|NSEventMaskLeftMouseUp];
        if(!next || [next type]==NSEventTypeLeftMouseUp) break;
        double y=[next locationInWindow].y;
        [self adjustBy:(y-last)*(([next modifierFlags]&NSEventModifierFlagShift) ? .001 : .006)];
        last=y;
    }
}
-(void)scrollWheel:(NSEvent*)event {
    if([self isEnabled]) [self adjustBy:[event deltaY]*(([event modifierFlags]&NSEventModifierFlagShift) ? .002 : .012)];
}
@end
#endif

#ifdef STUMPWIZARD_STANDALONE
struct SWIdentity { const char* mark; unsigned color; };
static constexpr SWIdentity swPedals[]={
    {"GT",0x54d3ad},{"CP",0xe9b84f},{"OD",0xff755e},{"WA",0xe6d65c},
    {"EQ",0x5cc9fa},{"DS",0xf482b7},{"EX",0xfa9c50},{"PT",0xb18afa},
    {"CH",0x6b9fff},{"FL",0x25cab9},{"PH",0x95d95d},{"VI",0xdc87f8},
    {"TR",0xff846e},{"DL",0x91a4ff},{"TE",0xe9a86f},{"RV",0xc2a3e4},
    {"WD",0x58cde0},{"LM",0xf49d9c}
};
static constexpr SWIdentity swAmps[]={
    {"GL",0xb9d9fb},{"TW",0xf3c66e},{"BR",0xf17c56},{"HR",0xff617c},
    {"HG",0xcfa0ff},{"AC",0x75debb},{"DR",0x84a6ff},{"SO",0xf197a4}
};
static_assert(sizeof(swPedals)/sizeof(swPedals[0])==18);
static_assert(sizeof(swAmps)/sizeof(swAmps[0])==rack::ampCount);
static NSColor* swColor(unsigned rgb,double a=1.) {
    return [NSColor colorWithSRGBRed:((rgb>>16)&255)/255. green:((rgb>>8)&255)/255.
        blue:(rgb&255)/255. alpha:a];
}
static void swFit(NSString* text, NSPoint point, CGFloat width, CGFloat initial, NSColor* ink) {
    NSDictionary* style=nil;
    CGFloat size=initial;
    do {
        style=@{NSFontAttributeName:[NSFont boldSystemFontOfSize:size],NSForegroundColorAttributeName:ink};
        if([text sizeWithAttributes:style].width<=width) break;
        size-=.5;
    } while(size>=6.5);
    if([text sizeWithAttributes:style].width>width)
        [text drawInRect:NSMakeRect(point.x,point.y,width,22) withAttributes:style];
    else [text drawAtPoint:point withAttributes:style];
}
@interface SWTypeBadge : NSView {
    int identity;
    BOOL effect;
}
-(void)showIdentity:(int)index effect:(BOOL)isEffect;
-(BOOL)showsIdentity:(int)index effect:(BOOL)isEffect;
@end
@implementation SWTypeBadge
-(BOOL)isFlipped { return YES; }
-(BOOL)showsIdentity:(int)index effect:(BOOL)isEffect { return identity==index && effect==isEffect; }
-(void)showIdentity:(int)index effect:(BOOL)isEffect {
    if([self showsIdentity:index effect:isEffect]) return;
    identity=index; effect=isEffect; [self setNeedsDisplay:YES];
}
-(void)drawRect:(NSRect)dirty {
    const auto item=effect?swPedals[identity]:swAmps[identity];
    const NSRect b=[self bounds];
    [swColor(item.color,.22) setFill];
    [[NSBezierPath bezierPathWithRoundedRect:b xRadius:8 yRadius:8] fill];
    [swColor(item.color) setFill];
    [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(8,7,48,33) xRadius:5 yRadius:5] fill];
    swFit(str(item.mark),NSMakePoint(17,14),33,16,swColor(0x13202a));
    swFit(str(effect?rack::modules[identity]:rack::amps[identity]),NSMakePoint(68,6),NSWidth(b)-80,17,swColor(0xf3f6fa));
    swFit(effect?@"STUMPWIZARD  /  EFFECT":@"STUMPWIZARD  /  AMP MODEL",NSMakePoint(69,27),NSWidth(b)-82,10,swColor(item.color));
}
@end

@interface SWTunerView : NSView {
    tuner::Pitch pitch;
    BOOL listening;
}
-(void)showPitch:(tuner::Pitch)value listening:(BOOL)active;
@end
@implementation SWTunerView
-(BOOL)isFlipped { return YES; }
-(void)showPitch:(tuner::Pitch)value listening:(BOOL)active {
    if(listening==active && pitch.midi==value.midi && pitch.cents==value.cents) return;
    pitch=value; listening=active; [self setNeedsDisplay:YES];
}
-(void)drawRect:(NSRect)dirty {
    NSRect b=[self bounds];
    NSBezierPath* frame=[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(b,1,1) xRadius:9 yRadius:9];
    [swColor(0x111b23) setFill]; [frame fill];
    [swColor(0x3f6972) setStroke]; [frame stroke];
    [@"CHROMATIC TUNER" drawAtPoint:NSMakePoint(14,9) withAttributes:@{
        NSFontAttributeName:[NSFont boldSystemFontOfSize:12],NSForegroundColorAttributeName:swColor(0x8ee0d0)}];
    [@"A4 = 440 Hz  ·  Dry input" drawAtPoint:NSMakePoint(14,31) withAttributes:@{
        NSFontAttributeName:[NSFont systemFontOfSize:10],NSForegroundColorAttributeName:swColor(0xb1c4cd)}];
    NSString* note=pitch.midi>=0?[NSString stringWithFormat:@"%s%d",tuner::noteName(pitch.midi),pitch.midi/12-1]:@"—";
    [note drawAtPoint:NSMakePoint(208,9) withAttributes:@{
        NSFontAttributeName:[NSFont monospacedSystemFontOfSize:31 weight:NSFontWeightBold],
        NSForegroundColorAttributeName:swColor(pitch.midi<0?0x9aabb7:std::abs(pitch.cents)<=3?0x6ce6b0:0xf5bd69)}];
    const CGFloat left=329,right=630,mid=(left+right)/2.;
    [swColor(0x53646e) setStroke]; [NSBezierPath strokeLineFromPoint:NSMakePoint(left,26) toPoint:NSMakePoint(right,26)];
    for(int i=0;i<=10;++i){
        CGFloat x=left+(right-left)*i/10.;
        [swColor(i==5?0x6ce6b0:0x6e8792) setStroke];
        [NSBezierPath strokeLineFromPoint:NSMakePoint(x,22) toPoint:NSMakePoint(x,i==5?34:31)];
    }
    if(pitch.midi>=0) {
        const CGFloat x=mid+std::clamp(pitch.cents,-50.,50.)*(right-left)/100.;
        [swColor(std::abs(pitch.cents)<=3?0x6ce6b0:0xf5bd69) setFill];
        [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x-5,21,10,10)] fill];
    }
    [@"FLAT" drawAtPoint:NSMakePoint(left,37) withAttributes:@{
        NSFontAttributeName:[NSFont systemFontOfSize:9],NSForegroundColorAttributeName:swColor(0xa1b5c2)}];
    [@"SHARP" drawAtPoint:NSMakePoint(right-30,37) withAttributes:@{
        NSFontAttributeName:[NSFont systemFontOfSize:9],NSForegroundColorAttributeName:swColor(0xa1b5c2)}];
    NSString* status=pitch.midi>=0?[NSString stringWithFormat:@"%+.0f cents",pitch.cents]:
        listening?@"Play one note":@"Start audio to tune";
    [status drawAtPoint:NSMakePoint(650,20) withAttributes:@{
        NSFontAttributeName:[NSFont boldSystemFontOfSize:13],NSForegroundColorAttributeName:swColor(0xe4edf2)}];
}
@end

@protocol SWPatchBoardSelection
 -(void)selectPatchTile:(NSNumber*)row;
-(void)openPatchTile:(NSInteger)row;
-(void)movePatchTile:(NSInteger)from to:(NSInteger)to;
@end
@interface SWPatchBoard : NSView {
    rack::PatchOrder order;
    unsigned enabledMask;
    int activeAmp;
    NSInteger selectedRow;
    id<SWPatchBoardSelection> selectionTarget;
    NSInteger dragFrom, dragTo;
    NSPoint dragOrigin, dragPoint;
    BOOL pressed, dragging;
}
-(NSRect)tile:(int)i;
-(void)selectAtPoint:(NSPoint)point;
-(void)showOrder:(const rack::PatchOrder&)route mask:(unsigned)mask selected:(NSInteger)row amp:(int)model;
-(int)displayedAmp;
-(void)setSelectionTarget:(id<SWPatchBoardSelection>)target;
-(void)beginDragAt:(NSPoint)point;
-(void)handlePressAt:(NSPoint)point clickCount:(NSInteger)count;
-(void)updateDragAt:(NSPoint)point;
-(void)finishDragAt:(NSPoint)point;
@end
@implementation SWPatchBoard
-(BOOL)isFlipped { return YES; }
-(NSRect)tile:(int)i {
    int row=i/4, pos=i%4, col=row%2?3-pos:pos;
    return NSMakeRect(17+126*col,11+67*row,108,52);
}
-(NSInteger)rowAt:(NSPoint)point {
    for(int i=1;i<=20;++i) if(NSPointInRect(point,[self tile:i])) return i-1;
    return -1;
}
-(void)selectAtPoint:(NSPoint)point {
    NSInteger row=[self rowAt:point];
    if(row>=0) [selectionTarget selectPatchTile:@(row)];
}
-(void)beginDragAt:(NSPoint)point {
    dragFrom=[self rowAt:point]; dragTo=-1;
    pressed=dragFrom>=0; dragging=NO; dragOrigin=dragPoint=point;
    if(pressed) [self selectAtPoint:point];
}
-(void)updateDragAt:(NSPoint)point {
    if(!pressed) return;
    dragPoint=point;
    if(!dragging && std::hypot(point.x-dragOrigin.x,point.y-dragOrigin.y)<5.) return;
    dragging=YES; dragTo=[self rowAt:point]; [self setNeedsDisplay:YES];
}
-(void)finishDragAt:(NSPoint)point {
    const NSInteger from=dragFrom, to=[self rowAt:point];
    const BOOL commit=pressed && dragging && to>=0 && from!=to;
    pressed=dragging=NO; dragFrom=dragTo=-1;
    if(commit) [selectionTarget movePatchTile:from to:to];
    [self setNeedsDisplay:YES];
}
-(void)handlePressAt:(NSPoint)point clickCount:(NSInteger)count {
    if(count==2){
        pressed=dragging=NO; dragFrom=dragTo=-1;
        const NSInteger row=[self rowAt:point];
        if(row>=0) [selectionTarget openPatchTile:row];
        return;
    }
    [self beginDragAt:point];
}
-(void)mouseDown:(NSEvent*)event {
    [self handlePressAt:[self convertPoint:[event locationInWindow] fromView:nil] clickCount:[event clickCount]];
}
-(void)mouseDragged:(NSEvent*)event { [self updateDragAt:[self convertPoint:[event locationInWindow] fromView:nil]]; }
-(void)mouseUp:(NSEvent*)event { [self finishDragAt:[self convertPoint:[event locationInWindow] fromView:nil]]; }
-(void)setSelectionTarget:(id<SWPatchBoardSelection>)target { selectionTarget=target; }
-(int)displayedAmp { return activeAmp; }
-(void)showOrder:(const rack::PatchOrder&)route mask:(unsigned)mask selected:(NSInteger)row amp:(int)model {
    order=route; enabledMask=mask; selectedRow=row; activeAmp=model; [self setNeedsDisplay:YES];
}
-(void)drawRect:(NSRect)dirty {
    [[NSColor colorWithCalibratedRed:.070 green:.090 blue:.105 alpha:1.] setFill];
    [[NSBezierPath bezierPathWithRoundedRect:[self bounds] xRadius:12 yRadius:12] fill];
    NSColor* cable=[NSColor colorWithCalibratedRed:.33 green:.8 blue:.71 alpha:1.];
    for(int i=0;i<21;++i){
        const NSRect a=[self tile:i], b=[self tile:i+1];
        const int dir=(i/4)%2?-1:1;
        const NSPoint start=NSMakePoint(dir>0?NSMaxX(a):NSMinX(a),NSMidY(a));
        const NSPoint end=NSMakePoint((i+1)/4%2?NSMaxX(b):NSMinX(b),NSMidY(b));
        const BOOL turn=i/4!=(i+1)/4;
        NSBezierPath* path=[NSBezierPath bezierPath];
        [path moveToPoint:start];
        [path curveToPoint:end
            controlPoint1:NSMakePoint(start.x+dir*(turn?19:8),start.y+(turn?6:13))
            controlPoint2:NSMakePoint(end.x+dir*(turn?19:-8),end.y+(turn?-6:13))];
        [path setLineWidth:2.5]; [path setLineCapStyle:NSLineCapStyleRound];
        [cable setStroke]; [path stroke];
        for(NSValue* pt in @[[NSValue valueWithPoint:start],[NSValue valueWithPoint:end]]){
            NSPoint q=[pt pointValue];
            [cable setFill]; [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(q.x-3,q.y-3,6,6)] fill];
        }
        // Direction cue, placed on the destination end of the cable.
        const int arrival=(i+1)/4%2?-1:1;
        NSBezierPath* arrow=[NSBezierPath bezierPath];
        [arrow moveToPoint:NSMakePoint(end.x-arrival*2,end.y)];
        [arrow lineToPoint:NSMakePoint(end.x-arrival*8,end.y-3)];
        [arrow lineToPoint:NSMakePoint(end.x-arrival*8,end.y+3)]; [arrow closePath];
        [cable setFill]; [arrow fill];
    }
    NSArray<NSString*>* icons=@[@"⊓",@"⇥",@"ϟ",@"◈",@"≋",@"∿",@"✦",@"♯",@"≈",@"≋",@"⌀",@"∿",@"⌁",@"↻",@"◎",@"⋯",@"↔",@"⊣"];
    NSArray<NSString*>* shortNames=@[@"Gate",@"Comp",@"Overdrive",@"Auto-Wah",@"EQ",@"De-esser",@"Exciter",@"Pitch",@"Chorus",@"Flanger",@"Phaser",@"Vibrato",@"Tremolo",@"Delay",@"Tape Echo",@"Reverb",@"Width",@"Limiter"];
    for(int i=0;i<22;++i){
        const int id=i==0?-1:i==21?-2:order[i-1];
        const BOOL effect=id>=0 && id<18, on=!effect || (enabledMask&(1u<<id));
        const BOOL selected=i>=1 && i<=20 && i-1==selectedRow;
        const NSRect r=[self tile:i];
        const BOOL drop=dragging && dragTo>=0 && dragTo!=dragFrom && i==dragTo+1;
        const unsigned rgb=effect?swPedals[id].color:id==rack::PatchAmp?swAmps[activeAmp].color:0x71b9c3;
        NSColor* accent=swColor(rgb);
        NSColor* edge=drop?cable:selected?[NSColor systemOrangeColor]:swColor(rgb,on?.85:.65);
        NSBezierPath* box=[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(r,3,0) xRadius:8 yRadius:8];
        [swColor(rgb,on?.28:.14) setFill];
        [box fill]; [box setLineWidth:drop?3.5:selected?2.5:1.];
        [edge setStroke]; [box stroke];
        NSString* name=effect?str(rack::modules[id]):id==-1?@"Input":id==-2?@"Output":
            id==rack::PatchAmp?str(rack::amps[activeAmp]):@"Output Gain";
        NSString* icon=effect?icons[id]:id==rack::PatchAmp?str(swAmps[activeAmp].mark):id==rack::PatchOutput?@"◉":@"⇢";
        [swColor(rgb,on?.34:.24) setFill];
        [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(NSMinX(r)+9,NSMinY(r)+11,23,29)
            xRadius:5 yRadius:5] fill];
        swFit(icon,NSMakePoint(NSMinX(r)+12,NSMinY(r)+17),19,14,accent);
        swFit(name,NSMakePoint(NSMinX(r)+38,NSMinY(r)+9),64,11,swColor(on?0xf5f8fc:0xd2dbe3));
        NSString* tag=effect?(on?@"ON":@"OFF"):i==0?@"START":i==21?@"END":id==rack::PatchAmp?@"AMP / CAB":@"STAGE";
        swFit(tag,NSMakePoint(NSMinX(r)+38,NSMinY(r)+29),62,9,accent);

    }
    if(dragging && dragFrom>=0){
        const int id=order[dragFrom];
        NSString* name=id<18?shortNames[id]:id==rack::PatchAmp?@"Amp / Cab":@"Output Gain";
        NSRect ghost=NSMakeRect(std::clamp(dragPoint.x+10.,2.,NSWidth([self bounds])-106.),
                               std::clamp(dragPoint.y-30.,2.,NSHeight([self bounds])-28.),104,26);
        [[NSColor colorWithCalibratedWhite:.12 alpha:.93] setFill];
        NSBezierPath* outline=[NSBezierPath bezierPathWithRoundedRect:ghost xRadius:6 yRadius:6];
        [outline fill]; [[NSColor systemOrangeColor] setStroke]; [outline stroke];
        [name drawAtPoint:NSMakePoint(NSMinX(ghost)+9,NSMinY(ghost)+6) withAttributes:@{
            NSFontAttributeName:[NSFont boldSystemFontOfSize:11],NSForegroundColorAttributeName:[NSColor whiteColor]}];
    }
}
@end
#endif

@interface SWRackPanel140 : NSView
#ifdef STUMPWIZARD_STANDALONE
<SWPatchBoardSelection>
#endif
{
    IEditController* ctl;
    NSPopUpButton *preset,*amp,*cab,*module;
    NSButton *bypass,*fxBypass;
#ifdef STUMPWIZARD_STANDALONE
    NSSwitch* enabled;
    NSTextField* effectSwitchLabel;
    SWTunerView* tunerView;
#else
    NSButton* enabled;
#endif
    NSSlider* sliders[15];
    NSTextField *labels[15],*values[15],*stage;
    int ids[15],selected;
    NSTimer* timer;
#ifdef STUMPWIZARD_STANDALONE
    NSSegmentedControl* viewMode;
    NSTextField *cabCaption,*fxHelp,*fxPresetHelp;
    NSButton* resetEffect;
    rack::PatchOrder patch;
    SWPatchBoard* patchBoard;
    NSSwitch* pedalSwitch[18];
    SWTypeBadge* typeBadge;
    NSPopUpButton* patchPicker;
    NSButton *patchUp,*patchDown,*patchToggle,*patchDefault,*patchEdit;
    NSTextField *patchHelp,*patchHint;
    int patchRow;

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
#ifdef STUMPWIZARD_STANDALONE
-(BOOL)testViewSwitch;
-(void)refreshPatch;
-(void)togglePedalFromBoard:(NSSwitch*)sender;
-(void)selectPatchTile:(NSNumber*)row;
#endif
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
    height+=135;
#endif
    self=[super initWithFrame:NSMakeRect(0,0,W,height)];
    if(!self) return nil;
    ctl=controller; ctl->addRef();
    [self setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]];
#ifdef STUMPWIZARD_STANDALONE
    NSImageView* logo=[[[NSImageView alloc] initWithFrame:NSMakeRect(17,10,29,29)] autorelease];
    NSString* iconFile=[[NSBundle mainBundle] pathForResource:@"Stumpwizard" ofType:@"icns"];
    if(iconFile) [logo setImage:[[[NSImage alloc] initWithContentsOfFile:iconFile] autorelease]];
    [logo setImageScaling:NSImageScaleProportionallyUpOrDown]; [self addSubview:logo];
    [self label:@"STUMPWIZARD  /  AMP RACK" x:51 y:14 width:248 size:16];
    typeBadge=[[[SWTypeBadge alloc] initWithFrame:NSMakeRect(445,54,365,48)] autorelease];
    [self addSubview:typeBadge];
#else
    [self label:@"STUMPWIZARD   /   AMP RACK" x:22 y:14 width:395 size:19];
#endif
#ifdef STUMPWIZARD_STANDALONE
    viewMode=[NSSegmentedControl segmentedControlWithLabels:@[@"Amp / Cab",@"Effects Rack",@"Patch Bay"]
        trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(edit:)];
    [viewMode setFrame:NSMakeRect(417,12,287,26)];
    [viewMode setTag:109]; [viewMode setSelectedSegment:0];
    [self addSubview:viewMode];
#else
    [self label:@"STUDIO FX" x:442 y:16 width:160 size:16];
#endif
    bypass=[self button:@"Bypass" tag:100 x:315 y:10 width:105 check:YES];
    fxBypass=[self button:@"Bypass FX" tag:101 x:713 y:10 width:123 check:YES];
    preset=[self menu:rack::presets count:rack::ampCount tag:102 x:18 y:48 width:188];
    [preset addItemWithTitle:@"Custom"];
    amp=[self menu:rack::amps count:rack::ampCount tag:103 x:210 y:48 width:201];
    cab=[self menu:rack::cabs count:6 tag:104 x:18 y:82 width:188];
    NSTextField* cabinetLabel=[self label:@"Cabinet" x:217 y:89 width:180 size:0];
#ifdef STUMPWIZARD_STANDALONE
    cabCaption=cabinetLabel;
#else
    (void)cabinetLabel;
#endif
    module=[self menu:rack::modules count:18 tag:105 x:438 y:48 width:224];
#ifdef STUMPWIZARD_STANDALONE
    enabled=[[[NSSwitch alloc] initWithFrame:NSMakeRect(681,53,35,20)] autorelease];
    [enabled setControlSize:NSControlSizeSmall]; [enabled setTag:106];
    [enabled setTarget:self]; [enabled setAction:@selector(edit:)];
    [enabled setAccessibilityLabel:@"Selected effect on/off"]; [self addSubview:enabled];
    effectSwitchLabel=[self label:@"Effect on / off" x:724 y:57 width:111 size:0];
#else
    enabled=[self button:@"Effect on" tag:106 x:680 y:49 width:145 check:YES];
#endif
    stage=[self label:@"" x:443 y:89 width:370 size:12];
    for(int i=0;i<15;++i){
        int x=i<9?22:443, y=i<9?120+39*i:120+43*(i-9);
        labels[i]=[self label:@"" x:x y:y+4 width:94 size:0];
#ifdef STUMPWIZARD_STANDALONE
        sliders[i]=[[[SWLargeKnob alloc] initWithFrame:NSMakeRect(x+92,y,200,26)] autorelease];
#else
        sliders[i]=[[[NSSlider alloc] initWithFrame:NSMakeRect(x+92,y,200,26)] autorelease];
#endif
        [sliders[i] setMinValue:0]; [sliders[i] setMaxValue:1]; [sliders[i] setContinuous:YES];
        [sliders[i] setTrackFillColor:[NSColor systemOrangeColor]];
        [sliders[i] setTag:i]; [sliders[i] setTarget:self]; [sliders[i] setAction:@selector(edit:)];
        [self addSubview:sliders[i]];
        values[i]=[self label:@"" x:x+301 y:y+4 width:91 size:0];
    }
    NSButton* reset=[self button:@"Reset effect" tag:107 x:439 y:388 width:140 check:NO];
    NSTextField* help=[self label:@"Choose an effect, then select Effect on." x:443 y:429 width:384 size:0];
    NSTextField* preserve=[self label:@"Amp presets preserve your effects." x:443 y:452 width:384 size:0];
#ifdef STUMPWIZARD_STANDALONE
    resetEffect=reset; fxHelp=help; fxPresetHelp=preserve;
    for(NSView* control in @[module,enabled,effectSwitchLabel,stage,resetEffect,fxHelp,fxPresetHelp]){
        NSRect r=[control frame]; r.origin.x-=421; [control setFrame:r];
    }
    for(int i=0;i<15;++i){
        const int j=i<9 ? i : i-9;
        const int x=145+(j%3)*273, y=113+(j/3)*125;
        [labels[i] setFrame:NSMakeRect(x-100,y,200,22)];
        [labels[i] setAlignment:NSTextAlignmentCenter];
        [sliders[i] setSliderType:NSSliderTypeCircular];
        [sliders[i] setFrame:NSMakeRect(x-48,y+20,96,96)];
        [values[i] setFrame:NSMakeRect(x-100,y+111,200,21)];
        [values[i] setAlignment:NSTextAlignmentCenter];
    }
    patchBoard=[[[SWPatchBoard alloc] initWithFrame:NSMakeRect(18,58,519,413)] autorelease];
    [patchBoard setSelectionTarget:self]; [self addSubview:patchBoard];
    for(int id=0;id<18;++id){
        NSSwitch* control=[[[NSSwitch alloc] initWithFrame:NSMakeRect(0,0,24,14)] autorelease];
        [control setControlSize:NSControlSizeMini];
        [control setTag:id];
        [control setTarget:self]; [control setAction:@selector(togglePedalFromBoard:)];
        [control setAccessibilityLabel:[NSString stringWithFormat:@"%@ on/off",str(rack::modules[id])]];
        [patchBoard addSubview:control]; pedalSwitch[id]=control;
    }
    patchHelp=[self label:@"PATCH BAY" x:556 y:66 width:272 size:15];
    patchPicker=[self menu:nullptr count:0 tag:110 x:551 y:101 width:279];
    patchUp=[self button:@"Move Up" tag:111 x:551 y:148 width:130 check:NO];
    patchDown=[self button:@"Move Down" tag:112 x:691 y:148 width:139 check:NO];
    patchToggle=[self button:@"Enable Effect" tag:113 x:551 y:191 width:130 check:NO];
    patchEdit=[self button:@"Edit Effect" tag:115 x:691 y:191 width:139 check:NO];
    patchDefault=[self button:@"Restore Default Order" tag:114 x:551 y:244 width:229 check:NO];
    patchHint=[self label:@"Flip a pedal switch to turn it on or off." x:556 y:294 width:271 size:0];
    // Keep the default order in the same initialization path as the previous build.
    patch=rack::defaultPatch;
    audio=new MacAudio;
    [self refreshPatch];
    start=[self button:@"Start" tag:108 x:18 y:505 width:112 check:NO];
    status=[self label:@"Uses the input and output selected in System Settings > Sound." x:140 y:511 width:695 size:0];
    tunerView=[[[SWTunerView alloc] initWithFrame:NSMakeRect(19,548,812,57)] autorelease];
    [self addSubview:tunerView];
#else
    (void)reset; (void)help; (void)preserve;
#endif
    [self refresh:nil];
    timer=[NSTimer scheduledTimerWithTimeInterval:.08 target:self selector:@selector(refresh:) userInfo:nil repeats:YES];
    return self;
}
#ifdef STUMPWIZARD_STANDALONE
-(void)refreshPatch {
    unsigned mask=0;
    [patchPicker removeAllItems];
    for(unsigned j=0;j<patch.size();++j){
        const int id=patch[j];
        NSString* name=id==rack::PatchAmp?@"AMP / CAB":id==rack::PatchOutput?@"OUTPUT GAIN":str(rack::modules[id]);
        const BOOL effect=id<18;
        const BOOL enabledNow=effect && ctl->getParamNormalized(rack::slot(id))>=.5;
        NSString* label=[NSString stringWithFormat:@"%02u  %@",j+1,name];
        [patchPicker addItemWithTitle:label];
        if(effect){
            const NSRect tile=[patchBoard tile:int(j)+1];
            [pedalSwitch[id] setFrame:NSMakeRect(NSMaxX(tile)-32,NSMinY(tile)+29,24,14)];
            [pedalSwitch[id] setState:enabledNow?NSControlStateValueOn:NSControlStateValueOff];
        }
        if(enabledNow) mask|=1u<<id;
    }
    const int model=rack::choice(ctl->getParamNormalized(rack::Amp),rack::ampCount-1);
    [patchBoard showOrder:patch mask:mask selected:patchRow amp:model];
    [patchPicker selectItemAtIndex:patchRow];
    [patchUp setEnabled:patchRow>0]; [patchDown setEnabled:patchRow<19];
    const int id=patch[patchRow];
    [patchToggle setEnabled:id<18]; [patchEdit setEnabled:id<18 || id==rack::PatchAmp];
    [patchEdit setTitle:id==rack::PatchAmp?@"Edit Amp / Cab":@"Edit Effect"];
    const BOOL on=id<18 && ctl->getParamNormalized(rack::slot(id))>=.5;
    [patchToggle setTitle:on?@"Disable Effect":@"Enable Effect"];
}
-(void)togglePedalFromBoard:(NSSwitch*)sender {
    const int id=int([sender tag]);
    if(id<0 || id>=18 || sender!=pedalSwitch[id]) return;
    [self change:rack::slot(id) value:[sender state]==NSControlStateValueOn?1.:0.];
    [self refreshPatch]; [self refresh:nil];
}
-(void)selectPatchTile:(NSNumber*)row {
    patchRow=std::clamp([row intValue],0,19);
    [self refreshPatch];
}
-(void)openPatchTile:(NSInteger)row {
    if(row<0 || row>=20) return;
    const int id=patch[row];
    if(id==rack::PatchOutput) return;
    patchRow=int(row);
    if(id==rack::PatchAmp) [viewMode setSelectedSegment:0];
    else {
        selected=id; [module selectItemAtIndex:selected]; [viewMode setSelectedSegment:1];
    }
    [self refreshPatch]; [self refresh:nil];
}
-(void)movePatchTile:(NSInteger)from to:(NSInteger)to {
    if(from<0 || from>=20 || to<0 || to>=20 || from==to) return;
    if(from<to) std::rotate(patch.begin()+from,patch.begin()+from+1,patch.begin()+to+1);
    else std::rotate(patch.begin()+to,patch.begin()+from,patch.begin()+from+1);
    patchRow=int(to);
    audio->publishPatch(patch);
    [self refreshPatch];
}
#endif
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
    else if(t==109){ if([viewMode selectedSegment]==2) [self refreshPatch]; [self refresh:nil]; return; }
    else if(t>=110 && t<=115) {
        if(t==110) patchRow=std::clamp(int([patchPicker indexOfSelectedItem]),0,19);
        if(t==111 && patchRow>0) { std::swap(patch[patchRow],patch[patchRow-1]); --patchRow; }
        if(t==112 && patchRow<19) { std::swap(patch[patchRow],patch[patchRow+1]); ++patchRow; }
        if(t==113 && patch[patchRow]<18) {
            const int key=rack::slot(patch[patchRow]);
            [self change:key value:ctl->getParamNormalized(key)<.5?1.:0.];
        }
        if(t==114) { patch=rack::defaultPatch; patchRow=0; }
        if(t==115) [self openPatchTile:patchRow];
        if(t==111 || t==112 || t==114) audio->publishPatch(patch);
        [self refreshPatch];
    }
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
#ifdef STUMPWIZARD_STANDALONE
    const auto fxPosition=std::find(patch.begin(),patch.end(),selected);
    const auto ampPosition=std::find(patch.begin(),patch.end(),rack::PatchAmp);
    const auto outputPosition=std::find(patch.begin(),patch.end(),rack::PatchOutput);
    [stage setStringValue:fxPosition<ampPosition?@"BEFORE AMP / CAB":fxPosition<outputPosition?@"AFTER AMP / CAB":@"AFTER OUTPUT GAIN"];
#else
    [stage setStringValue:selected<4?@"PRE AMP":selected<16?@"POST CAB":@"OUTPUT"];
#endif
    auto& panel=rack::panels[selected];
#ifdef STUMPWIZARD_STANDALONE
    BOOL showEffects=[viewMode selectedSegment]==1;
    BOOL showPatch=[viewMode selectedSegment]==2;
    [typeBadge setHidden:showPatch];
    if(!showPatch) [typeBadge showIdentity:showEffects?selected:n effect:showEffects];
    for(NSView* control in @[patchBoard,patchPicker,patchUp,patchDown,patchToggle,patchEdit,patchDefault,patchHelp,patchHint])
        [control setHidden:!showPatch];
    for(NSView* control in @[preset,amp,cab,cabCaption]) [control setHidden:showEffects||showPatch];
    for(NSView* control in @[module,enabled,effectSwitchLabel,stage,resetEffect,fxHelp,fxPresetHelp])
        [control setHidden:!showEffects];
#endif
    for(int i=0;i<15;++i){
        BOOL hide=(i==8 && n!=rack::deluxe) || i>=9+panel.count;
#ifdef STUMPWIZARD_STANDALONE
        hide=hide || showPatch || ((i>=9)!=bool(showEffects));
#endif
        [labels[i] setHidden:hide]; [values[i] setHidden:hide]; [sliders[i] setHidden:hide];
        if(hide) continue;
        int key=i<8 ? rack::Input+i : i==8 ? int(rack::Spring) : panel.controls[i-9].id;
        ids[i]=key;
        [labels[i] setStringValue:str(i<8?rack::names[key]:i==8?"Spring":panel.controls[i-9].label)];
#ifdef STUMPWIZARD_STANDALONE
        [sliders[i] setAccessibilityLabel:[labels[i] stringValue]];
#endif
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
    tuner::Samples samples;
    const bool live=audio->running.load();
    [tunerView showPitch:live && audio->tuningInput.read(samples)?tuner::estimate(samples):tuner::Pitch{} listening:live];
    if(audio->running) [status setStringValue:[NSString stringWithFormat:@"Live    /    48 kHz    /    Input peak  %.1f dBFS",20*std::log10(std::max(1e-6,double(audio->peak.load())))]];
#endif
}
#ifdef STUMPWIZARD_STANDALONE
-(BOOL)testViewSwitch {
    rack::Values snapshot;
    [module selectItemAtIndex:2]; [self edit:module];
    [enabled setState:NSControlStateValueOn]; [self edit:enabled];
    for(int i=0;i<15;++i){
        if([sliders[i] sliderType]!=NSSliderTypeCircular ||
           ![sliders[i] isKindOfClass:[SWLargeKnob class]] ||
           !NSEqualSizes([sliders[i] frame].size,NSMakeSize(96,96))) return NO;
    }
    [(SWLargeKnob*)sliders[0] adjustBy:.63-[sliders[0] doubleValue]];
    if(std::abs(ctl->getParamNormalized(rack::Input)-.63)>.0001) return NO;
    for(int i=0;i<rack::Count;++i) snapshot[i]=ctl->getParamNormalized(i);
    if([preset isHidden] || ![module isHidden] || [sliders[0] isHidden] || ![sliders[9] isHidden]) return NO;
    [viewMode setSelectedSegment:1]; [self edit:viewMode];
    if(![amp isHidden] || ![cab isHidden] || [module isHidden] ||
       ![sliders[0] isHidden] || [sliders[9] isHidden] || [start isHidden] ||
       [module indexOfSelectedItem]!=2 || [enabled state]!=NSControlStateValueOn) return NO;
    [viewMode setSelectedSegment:0]; [self edit:viewMode];
    if([amp isHidden] || [cab isHidden] || ![module isHidden] ||
       [sliders[0] isHidden] || ![sliders[9] isHidden] || [start isHidden]) return NO;
    for(int i=0;i<rack::Count;++i) if(snapshot[i]!=ctl->getParamNormalized(i)) return NO;
    [viewMode setSelectedSegment:1]; [self edit:viewMode];
    int key=ids[9];
    [(SWLargeKnob*)sliders[9] adjustBy:.71-[sliders[9] doubleValue]];
    if(std::abs(ctl->getParamNormalized(key)-.71)>=.0001 ||
       std::abs(ctl->getParamNormalized(rack::Input)-.63)>=.0001) return NO;
    [viewMode setSelectedSegment:2]; [self edit:viewMode];
    if([patchBoard isHidden] || ![sliders[9] isHidden] || [start isHidden]) return NO;
    NSRect compressor=[patchBoard tile:2];
    [patchBoard selectAtPoint:NSMakePoint(NSMidX(compressor),NSMidY(compressor))];
    if(patchRow!=1 || [patchPicker indexOfSelectedItem]!=1) return NO;
    NSRect gate=[patchBoard tile:1];
    [patchBoard selectAtPoint:NSMakePoint(NSMidX(gate),NSMidY(gate))];
    if(patchRow!=0) return NO;
    [self edit:patchToggle];
    if(ctl->getParamNormalized(rack::slot(0))<.5) return NO;
    const NSRect drop=[patchBoard tile:5];
    const NSPoint startPoint=NSMakePoint(NSMidX(gate),NSMidY(gate));
    const NSPoint dropPoint=NSMakePoint(NSMidX(drop),NSMidY(drop));
    [patchBoard beginDragAt:startPoint]; [patchBoard updateDragAt:dropPoint];
    if(patch!=rack::defaultPatch) return NO; // hover never alters routing
    [patchBoard finishDragAt:dropPoint];
    if(!rack::validPatch(patch) || patch[4]!=0 || patch[3]!=rack::PatchAmp ||
       [patchPicker indexOfSelectedItem]!=4) return NO;
    const auto moved=patch;
    [patchBoard beginDragAt:dropPoint]; [patchBoard updateDragAt:NSMakePoint(-10,-10)];
    [patchBoard finishDragAt:NSMakePoint(-10,-10)];
    if(patch!=moved) return NO;
    [patchBoard beginDragAt:dropPoint]; [patchBoard updateDragAt:startPoint];
    [patchBoard finishDragAt:startPoint];
    if(patch!=rack::defaultPatch || [patchPicker indexOfSelectedItem]!=0) return NO;
    [patchBoard beginDragAt:startPoint]; [patchBoard updateDragAt:dropPoint];
    [patchBoard finishDragAt:dropPoint];
    [self edit:patchUp];
    if(patch[3]!=0 || [patchPicker indexOfSelectedItem]!=3) return NO;
    [self edit:patchEdit];
    if([viewMode selectedSegment]!=1 || [module indexOfSelectedItem]!=0) return NO;
    [self edit:patchDefault];
    if(patch!=rack::defaultPatch || ctl->getParamNormalized(rack::slot(0))<.5) return NO;
    for(int row=0;row<20;++row) {
        [viewMode setSelectedSegment:2]; [self edit:viewMode];
        const NSRect tile=[patchBoard tile:row+1];
        const NSPoint point=NSMakePoint(NSMidX(tile),NSMidY(tile));
        [patchBoard handlePressAt:point clickCount:1];
        [patchBoard finishDragAt:point];
        if([viewMode selectedSegment]!=2 || patchRow!=row) return NO;
        const int id=patch[row];
        [patchBoard handlePressAt:point clickCount:2];
        [patchBoard finishDragAt:point];
        if(id==rack::PatchAmp) {
            if([viewMode selectedSegment]!=0 || [amp isHidden] || [cab isHidden]) return NO;
        } else if(id==rack::PatchOutput) {
            if([viewMode selectedSegment]!=2) return NO;
        } else if([viewMode selectedSegment]!=1 || [module indexOfSelectedItem]!=id ||
                  [sliders[9] isHidden]) return NO;
    }
    if(patch!=rack::defaultPatch || ctl->getParamNormalized(rack::slot(0))<.5) return NO;
    for(int model=0; model<rack::ampCount; ++model) {
        [viewMode setSelectedSegment:0]; [self edit:viewMode];
        [amp selectItemAtIndex:model]; [self edit:amp];
        if([typeBadge isHidden] || ![typeBadge showsIdentity:model effect:NO]) return NO;
        [viewMode setSelectedSegment:2]; [self edit:viewMode];
        if(![typeBadge isHidden] || [patchBoard displayedAmp]!=model) return NO;
    }
    [viewMode setSelectedSegment:1]; [self edit:viewMode];
    for(int id=0; id<18; ++id) {
        [module selectItemAtIndex:id]; [self edit:module];
        if([typeBadge isHidden] || ![typeBadge showsIdentity:id effect:YES]) return NO;
    }
    [viewMode setSelectedSegment:2]; [self edit:viewMode];
    const auto routeBefore=patch;
    const int rowBefore=patchRow;
    for(int id=0;id<18;++id){
        NSSwitch* control=pedalSwitch[id];
        const auto it=std::find(patch.begin(),patch.end(),id);
        if(!control || it==patch.end() ||
           !NSContainsRect([patchBoard tile:int(it-patch.begin())+1],[control frame])) return NO;
        // A click on the switch must hit its native control, not the draggable board.
        const NSRect frame=[control frame];
        const NSPoint click=[patchBoard convertPoint:NSMakePoint(NSMidX(frame),NSMidY(frame)) toView:self];
        if([patchBoard hitTest:click]!=control) return NO;
        const BOOL before=ctl->getParamNormalized(rack::slot(id))>=.5;
        [control setState:before?NSControlStateValueOff:NSControlStateValueOn];
        [control sendAction:[control action] to:[control target]];
        if((ctl->getParamNormalized(rack::slot(id))>=.5)==before ||
           patch!=routeBefore || patchRow!=rowBefore || [viewMode selectedSegment]!=2) return NO;
        [control setState:before?NSControlStateValueOn:NSControlStateValueOff];
        [control sendAction:[control action] to:[control target]];
        if((ctl->getParamNormalized(rack::slot(id))>=.5)!=before) return NO;
    }
    // The compact tile switch and the native editor switch operate on the same state.
    for(int id=0;id<18;++id){
        [viewMode setSelectedSegment:1]; [self edit:viewMode];
        [module selectItemAtIndex:id]; [self edit:module];
        if([enabled isHidden] || [tunerView isHidden]) return NO;
        const BOOL before=ctl->getParamNormalized(rack::slot(id))>=.5;
        [enabled setState:before?NSControlStateValueOff:NSControlStateValueOn];
        [enabled sendAction:[enabled action] to:[enabled target]];
        [viewMode setSelectedSegment:2]; [self edit:viewMode];
        if([tunerView isHidden] || ![enabled isHidden] ||
           !NSEqualSizes([pedalSwitch[id] frame].size,NSMakeSize(24,14)) ||
           ([pedalSwitch[id] state]==NSControlStateValueOn)==before) return NO;
    }
    return YES;
}
#endif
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
int main(int argc,const char* argv[]){
    @autoreleasepool {
        NSApplication* app=[NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        SWRackDelegate140* delegate=[[SWRackDelegate140 alloc] init];
        [app setDelegate:(id)delegate];
        IEditController* controller=createStandaloneRackController();
        if(!controller) return 1;
        controller->initialize(nullptr);
        SWRackPanel140* panel=[[SWRackPanel140 alloc] initWithRack:controller];
        if(argc==2 && std::strcmp(argv[1],"--test-view-switch")==0){
            BOOL ok=[panel testViewSwitch];
            [panel shutdown]; [panel release];
            controller->terminate(); controller->release(); [delegate release];
            return ok?0:2;
        }
        NSWindow* window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,W,H+135)
            styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable) backing:NSBackingStoreBuffered defer:NO];
        [window setReleasedWhenClosed:NO];
        [window setTitle:@"Stumpwizard Amp Rack | Tuner and Pedal Switches"];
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

