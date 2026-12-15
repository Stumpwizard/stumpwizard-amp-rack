#pragma once
#if __has_include(<AppKit/AppKit.h>)
#import <AppKit/AppKit.h>
#ifdef STUMPWIZARD_STANDALONE
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#endif
#else
// Minimal 64-bit declarations for cross builds. Xcode uses the SDK above.
#include <objc/objc.h>
#include <stdint.h>
typedef long NSInteger;
typedef unsigned long NSUInteger;
struct NSRect { double x,y,w,h; };
static NSRect NSMakeRect(double x,double y,double w,double h){ return {x,y,w,h}; }
__attribute__((objc_root_class))
@interface NSObject { Class isa; }
+(instancetype)alloc;
-(instancetype)init;
-(instancetype)retain;
-(oneway void)release;
-(instancetype)autorelease;
-(void)dealloc;
@end
@interface NSString:NSObject
+(instancetype)stringWithUTF8String:(const char*)s;
+(instancetype)stringWithFormat:(NSString*)s,...;
-(instancetype)initWithCharacters:(const unsigned short*)s length:(NSUInteger)n;
@end
extern "C" NSString* const NSAppearanceNameDarkAqua;
extern "C" void NSRectFill(NSRect);
@interface NSColor:NSObject
+(instancetype)colorWithCalibratedWhite:(double)w alpha:(double)a;
-(void)setFill;
+(instancetype)systemOrangeColor;
+(instancetype)secondaryLabelColor;
@end
@interface NSFont:NSObject
+(instancetype)boldSystemFontOfSize:(double)size;
@end
@interface NSAppearance:NSObject
+(instancetype)appearanceNamed:(NSString*)name;
@end
@interface NSView:NSObject
-(instancetype)initWithFrame:(NSRect)r;
-(void)addSubview:(NSView*)v;
-(void)removeFromSuperview;
-(void)setFrame:(NSRect)r;
-(void)setHidden:(BOOL)v;
-(void)setAppearance:(NSAppearance*)a;
-(void)setWantsLayer:(BOOL)v;
@end
@interface NSControl:NSView
-(NSInteger)tag;
-(void)setTag:(NSInteger)t;
-(void)setTarget:(id)t;
-(void)setAction:(SEL)a;
-(void)setEnabled:(BOOL)v;
-(void)setContinuous:(BOOL)v;
-(void)setDoubleValue:(double)v;
-(double)doubleValue;
-(void)setFont:(NSFont*)f;
@end
@interface NSTextField:NSControl
+(instancetype)labelWithString:(NSString*)s;
-(void)setStringValue:(NSString*)s;
-(void)setTextColor:(NSColor*)c;
@end
@interface NSButton:NSControl
+(instancetype)buttonWithTitle:(NSString*)s target:(id)t action:(SEL)a;
+(instancetype)checkboxWithTitle:(NSString*)s target:(id)t action:(SEL)a;
-(void)setTitle:(NSString*)s;
-(NSInteger)state;
-(void)setState:(NSInteger)v;
@end
@interface NSSlider:NSControl
-(void)setMinValue:(double)v;
-(void)setMaxValue:(double)v;
-(void)setTrackFillColor:(NSColor*)c;
@end
@interface NSPopUpButton:NSButton
-(instancetype)initWithFrame:(NSRect)r pullsDown:(BOOL)v;
-(void)addItemWithTitle:(NSString*)s;
-(void)selectItemAtIndex:(NSInteger)i;
-(NSInteger)indexOfSelectedItem;
@end
@interface NSTimer:NSObject
+(NSTimer*)scheduledTimerWithTimeInterval:(double)t target:(id)v selector:(SEL)s userInfo:(id)info repeats:(BOOL)repeat;
-(void)invalidate;
@end
@interface NSWindow:NSObject
-(instancetype)initWithContentRect:(NSRect)r styleMask:(NSUInteger)m backing:(NSUInteger)b defer:(BOOL)d;
-(void)setContentView:(NSView*)v;
-(void)setTitle:(NSString*)s;
-(void)setReleasedWhenClosed:(BOOL)v;
-(void)center;
-(void)makeKeyAndOrderFront:(id)sender;
@end
@interface NSApplication:NSObject
+(instancetype)sharedApplication;
-(BOOL)setActivationPolicy:(NSInteger)p;
-(void)setDelegate:(id)d;
-(void)activateIgnoringOtherApps:(BOOL)v;
-(void)run;
@end
#ifdef STUMPWIZARD_STANDALONE
@interface AVCaptureDevice:NSObject
+(NSInteger)authorizationStatusForMediaType:(NSString*)type;
+(void)requestAccessForMediaType:(NSString*)type completionHandler:(void(^)(BOOL))block;
@end
extern "C" {
extern NSString* const AVMediaTypeAudio;
struct AudioStreamBasicDescription {
    double mSampleRate;
    uint32_t mFormatID,mFormatFlags,mBytesPerPacket,mFramesPerPacket,mBytesPerFrame,mChannelsPerFrame,mBitsPerChannel,mReserved;
};
struct AudioQueueBuffer { uint32_t mAudioDataBytesCapacity; void* mAudioData; uint32_t mAudioDataByteSize; };
using AudioQueueBufferRef=AudioQueueBuffer*;
using AudioQueueRef=struct OpaqueAudioQueue*;
struct AudioTimeStamp;
struct AudioStreamPacketDescription;
int AudioQueueNewInput(const AudioStreamBasicDescription*,void(*)(void*,AudioQueueRef,AudioQueueBufferRef,const AudioTimeStamp*,uint32_t,const AudioStreamPacketDescription*),void*,void*,void*,uint32_t,AudioQueueRef*);
int AudioQueueNewOutput(const AudioStreamBasicDescription*,void(*)(void*,AudioQueueRef,AudioQueueBufferRef),void*,void*,void*,uint32_t,AudioQueueRef*);
int AudioQueueAllocateBuffer(AudioQueueRef,uint32_t,AudioQueueBufferRef*);
int AudioQueueEnqueueBuffer(AudioQueueRef,AudioQueueBufferRef,uint32_t,const AudioStreamPacketDescription*);
int AudioQueueStart(AudioQueueRef,const AudioTimeStamp*);
int AudioQueueDispose(AudioQueueRef,unsigned char);
}
#endif
#endif

