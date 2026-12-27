// LP64 ABI declarations for a cross build without a local Apple SDK.
// The native macOS build uses the actual system headers.
typedef signed char BOOL;
typedef long NSInteger;
typedef unsigned long NSUInteger;
typedef unsigned int UInt32;
typedef struct {double x,y;} NSPoint;
typedef struct {double width,height;} NSSize;
typedef struct {NSPoint origin; NSSize size;} NSRect;
#define NSMakeRect(x,y,w,h) ((NSRect){{x,y},{w,h}})
#define nil ((id)0)
@class NSString, NSURL, NSColor, NSFont;
__attribute__((objc_root_class))
@interface NSObject { Class isa; }
+(id)alloc;
+(id)new;
-(id)init;
-(id)copy;
-(void)release;
-(void)performSelectorOnMainThread:(SEL)s withObject:(id)o waitUntilDone:(BOOL)b;
@end
@interface NSString:NSObject
+(id)stringWithFormat:(NSString*)format,...;
+(id)stringWithUTF8String:(const char*)s;
-(NSString*)lowercaseString;
-(BOOL)containsString:(NSString*)s;
-(NSString*)stringByAppendingPathComponent:(NSString*)s;
-(const char*)fileSystemRepresentation;
@end
@interface NSURL:NSObject
-(NSString*)path;
@end
@interface NSBundle:NSObject
+(NSBundle*)mainBundle;
-(NSString*)pathForResource:(NSString*)a ofType:(NSString*)b;
@end
@interface NSThread:NSObject
+(void)detachNewThreadSelector:(SEL)s toTarget:(id)t withObject:(id)obj;
@end
@interface NSWorkspace:NSObject
+(NSWorkspace*)sharedWorkspace;
-(BOOL)openFile:(NSString*)file;
@end
@interface NSOpenPanel:NSObject
+(NSOpenPanel*)openPanel;
-(void)setCanChooseDirectories:(BOOL)b;
-(void)setCanChooseFiles:(BOOL)b;
-(void)setCanCreateDirectories:(BOOL)b;
-(void)setPrompt:(NSString*)s;
-(NSInteger)runModal;
-(NSURL*)URL;
@end
@interface NSApplication:NSObject
+(NSApplication*)sharedApplication;
-(BOOL)setActivationPolicy:(NSInteger)p;
-(void)setDelegate:(id)d;
-(void)activateIgnoringOtherApps:(BOOL)b;
-(void)run;
-(void)terminate:(id)sender;
@end
@interface NSView:NSObject
-(id)initWithFrame:(NSRect)frame;
-(void)addSubview:(NSView*)view;
@end
@interface NSWindow:NSObject
-(id)initWithContentRect:(NSRect)r styleMask:(NSUInteger)s backing:(NSUInteger)b defer:(BOOL)d;
-(void)setTitle:(NSString*)s;
-(void)setDelegate:(id)d;
-(void)setReleasedWhenClosed:(BOOL)b;
-(void)center;
-(NSView*)contentView;
-(void)makeKeyAndOrderFront:(id)o;
@end
@interface NSFont:NSObject
+(NSFont*)systemFontOfSize:(double)s weight:(double)w;
@end
@interface NSColor:NSObject
+(id)secondaryLabelColor;
+(id)systemTealColor;
+(id)labelColor;
@end
@interface NSTextField:NSView
-(void)setTextColor:(NSColor*)c;
-(void)setFont:(NSFont*)f;
-(void)setStringValue:(NSString*)s;
-(void)setEditable:(BOOL)b;
-(void)setSelectable:(BOOL)b;
-(void)setBordered:(BOOL)b;
-(void)setDrawsBackground:(BOOL)b;
-(void)setLineBreakMode:(NSInteger)m;
@end
@interface NSButton:NSView
-(void)setTitle:(NSString*)s;
-(void)setBezelStyle:(NSUInteger)n;
-(void)setTarget:(id)o;
-(void)setAction:(SEL)s;
-(void)setEnabled:(BOOL)b;
-(void)setKeyEquivalent:(NSString*)s;
@end
@interface NSProgressIndicator:NSView
-(void)setIndeterminate:(BOOL)b;
-(void)setDoubleValue:(double)v;
@end
@interface AVCaptureDevice:NSObject
+(NSInteger)authorizationStatusForMediaType:(NSString*)t;
+(void)requestAccessForMediaType:(NSString*)t completionHandler:(void(^)(BOOL))block;
@end
typedef struct {UInt32 mSelector,mScope,mElement;} AudioObjectPropertyAddress;
typedef struct {double rate;UInt32 format,flags,packetBytes,packetFrames,frameBytes,channels,bits,reserved;} AudioStreamBasicDescription;
typedef struct {UInt32 mAudioDataBytesCapacity;void *mAudioData;UInt32 mAudioDataByteSize;} *AudioQueueBufferRef;
typedef void *AudioQueueRef;
typedef void AudioTimeStamp, AudioStreamPacketDescription;
extern int AudioObjectGetPropertyData(UInt32,const AudioObjectPropertyAddress*,UInt32,const void*,UInt32*,void*);
extern int AudioObjectSetPropertyData(UInt32,const AudioObjectPropertyAddress*,UInt32,const void*,UInt32,const void*);
extern int AudioQueueNewInput(const AudioStreamBasicDescription*,void(*)(void*,AudioQueueRef,AudioQueueBufferRef,const AudioTimeStamp*,UInt32,const AudioStreamPacketDescription*),void*,void*,void*,UInt32,AudioQueueRef*);
extern int AudioQueueNewOutput(const AudioStreamBasicDescription*,void(*)(void*,AudioQueueRef,AudioQueueBufferRef),void*,void*,void*,UInt32,AudioQueueRef*);
extern int AudioQueueSetProperty(AudioQueueRef,UInt32,const void*,UInt32);
extern int AudioQueueAllocateBuffer(AudioQueueRef,UInt32,AudioQueueBufferRef*);
extern int AudioQueueEnqueueBuffer(AudioQueueRef,AudioQueueBufferRef,UInt32,const void*);
extern int AudioQueueStart(AudioQueueRef,const void*);
extern int AudioQueueStop(AudioQueueRef,unsigned char);
extern int AudioQueueDispose(AudioQueueRef,unsigned char);
