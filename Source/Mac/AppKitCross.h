// Cross-build declarations only. Native builds use AppKit from the Apple SDK.
enum : long { NSLineCapStyleRound=1, NSEventMaskLeftMouseDragged=64, NSEventMaskLeftMouseUp=8,
    NSEventTypeLeftMouseUp=3,NSEventModifierFlagShift=1<<17,NSControlSizeMini=2,NSControlSizeSmall=1,
    NSControlStateValueOn=1,NSControlStateValueOff=0,NSImageScaleProportionallyUpOrDown=3,
    NSSegmentSwitchTrackingSelectOne=0,NSSliderTypeCircular=1,NSTextAlignmentCenter=2,
    NSApplicationActivationPolicyRegular=0, NSWindowStyleMaskTitled=1,NSWindowStyleMaskClosable=2,
    NSWindowStyleMaskResizable=8,NSWindowStyleMaskMiniaturizable=4,NSBackingStoreBuffered=2 };
extern "C" NSString *const NSFontAttributeName, *const NSForegroundColorAttributeName;
constexpr double NSFontWeightBold=.4;
@interface NSArray<__covariant T> : NSObject
+(instancetype)arrayWithObjects:(const id*)o count:(NSUInteger)n;
-(T)objectAtIndexedSubscript:(NSUInteger)n;
-(NSUInteger)countByEnumeratingWithState:(void*)s objects:(id*)o count:(NSUInteger)c;
@end
@interface NSDictionary:NSObject
+(instancetype)dictionaryWithObjects:(const id*)o forKeys:(const id*)k count:(NSUInteger)c;
@end
@interface NSValue:NSObject
+(instancetype)valueWithPoint:(NSPoint)p;
-(NSPoint)pointValue;
@end
@interface NSNumber:NSValue
+(instancetype)numberWithLong:(long)v;
+(instancetype)numberWithInteger:(NSInteger)v;
-(int)intValue;
@end
@interface NSString(Drawing)
-(NSSize)sizeWithAttributes:(NSDictionary*)d;
-(void)drawAtPoint:(NSPoint)p withAttributes:(NSDictionary*)d;
-(void)drawInRect:(NSRect)p withAttributes:(NSDictionary*)d;
@end
@interface NSColor(Drawing)
+(instancetype)whiteColor;
+(instancetype)colorWithSRGBRed:(double)r green:(double)g blue:(double)b alpha:(double)a;
+(instancetype)colorWithCalibratedRed:(double)r green:(double)g blue:(double)b alpha:(double)a;
-(void)setStroke;
@end
@interface NSFont(Fonts)
+(instancetype)systemFontOfSize:(double)v;
+(instancetype)monospacedSystemFontOfSize:(double)v weight:(double)w;
@end
@interface NSBezierPath:NSObject
+(instancetype)bezierPath;
+(instancetype)bezierPathWithOvalInRect:(NSRect)r;
+(instancetype)bezierPathWithRoundedRect:(NSRect)r xRadius:(double)x yRadius:(double)y;
+(void)strokeLineFromPoint:(NSPoint)p toPoint:(NSPoint)q;
-(void)moveToPoint:(NSPoint)p;
-(void)lineToPoint:(NSPoint)p;
-(void)curveToPoint:(NSPoint)p controlPoint1:(NSPoint)a controlPoint2:(NSPoint)b;
-(void)setLineWidth:(double)w;
-(void)setLineCapStyle:(NSInteger)s;
-(void)closePath;
-(void)stroke;
-(void)fill;
@end
@interface NSBundle:NSObject
+(instancetype)mainBundle;
-(NSString*)pathForResource:(NSString*)s ofType:(NSString*)type;
@end
@interface NSImage:NSObject
-(instancetype)initWithContentsOfFile:(NSString*)file;
@end
@interface NSImageView:NSControl
-(void)setImage:(NSImage*)img;
-(void)setImageScaling:(NSUInteger)s;
@end
@interface NSEvent:NSObject
-(NSPoint)locationInWindow;
-(NSInteger)clickCount;
-(NSUInteger)type;
-(NSUInteger)modifierFlags;
-(double)deltaY;
@end
@interface NSWindow(Events)
-(void)setContentMinSize:(NSSize)s;
-(NSEvent*)nextEventMatchingMask:(NSUInteger)m;
-(BOOL)makeFirstResponder:(id)o;
@end
@interface NSView(Geometry)
-(void)setBounds:(NSRect)r;
-(void)setAutoresizesSubviews:(BOOL)b;
-(NSWindow*)window;
-(NSRect)bounds;
-(NSRect)frame;
-(BOOL)isHidden;
-(NSView*)hitTest:(NSPoint)p;
-(NSPoint)convertPoint:(NSPoint)p fromView:(NSView*)v;
-(NSPoint)convertPoint:(NSPoint)p toView:(NSView*)v;
-(void)setNeedsDisplay:(BOOL)b;
-(void)setAccessibilityLabel:(NSString*)label;
@end
@interface NSControl(Actions)
-(SEL)action;
-(id)target;
-(BOOL)isEnabled;
-(BOOL)sendAction:(SEL)s to:(id)o;
-(void)setControlSize:(NSUInteger)s;
-(void)setAlignment:(NSInteger)a;
-(NSString*)stringValue;
@end
@interface NSSlider(Knob)
-(void)setSliderType:(NSUInteger)s;
-(NSUInteger)sliderType;
@end
@interface NSView(AmpHelp)
-(void)setToolTip:(NSString*)tip;
@end
enum : NSInteger {NSAlertSecondButtonReturn=1001};
@interface NSAlert:NSObject
-(void)setMessageText:(NSString*)s;
-(void)setInformativeText:(NSString*)s;
-(NSButton*)addButtonWithTitle:(NSString*)s;
-(NSInteger)runModal;
@end
@interface NSMenuItem:NSObject
-(void)setEnabled:(BOOL)enabled;
-(void)setToolTip:(NSString*)tip;
@end
@interface NSPopUpButton(Picker)
-(void)setAutoenablesItems:(BOOL)enabled;
-(NSMenuItem*)itemAtIndex:(NSInteger)i;
-(void)removeAllItems;
@end
@interface NSSwitch:NSControl
-(void)setState:(NSInteger)s;
-(NSInteger)state;
@end
@interface NSSegmentedControl:NSControl
+(instancetype)segmentedControlWithLabels:(NSArray*)a trackingMode:(NSUInteger)m target:(id)t action:(SEL)s;
-(void)setSelectedSegment:(NSInteger)i;
-(NSInteger)selectedSegment;
@end
@interface NSObject(Types)
+(Class)class;
-(BOOL)isKindOfClass:(Class)c;
@end





