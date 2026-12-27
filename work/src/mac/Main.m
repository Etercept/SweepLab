#ifdef CROSS
#import "Bridge.h"
#else
#import <Cocoa/Cocoa.h>
#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <CoreAudio/CoreAudio.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdatomic.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <unistd.h>
#include <time.h>
#define FRAMES 542400
#define TOTAL (FRAMES+48000)
#define PATH(s) [(s) fileSystemRepresentation]
int analyze(const char *);
static atomic_int cancelled;
typedef struct {UInt32 in,out,first,channels;float before[2],actual[2];NSString *mic,*spk;int touched;} Route;
static int prop(UInt32 dev,UInt32 key,UInt32 scope,UInt32 elem,void *value,UInt32 size,int set){
 AudioObjectPropertyAddress p={key,scope,elem};
 return set?AudioObjectSetPropertyData(dev,&p,0,NULL,size,value):AudioObjectGetPropertyData(dev,&p,0,NULL,&size,value);
}
static UInt32 get32(UInt32 dev,UInt32 key,UInt32 scope){
 UInt32 u=0;return prop(dev,key,scope,0,&u,4,0)?0:u;
}
static int current(Route *r){
 UInt32 s=get32(r->out,'ssrc','outp');
 return r->in&&r->out&&get32(1,'dIn ','glob')==r->in&&get32(1,'dOut','glob')==r->out&&
 s!='hdpn'&&s!='hdph'&&s!='line'&&!get32(r->out,'mute','outp');
}
static int volume(Route *r,int mode){
 for(int j=0;j<r->channels;j++){
  float v=mode==2?r->before[j]:.70f;
  if(prop(r->out,'volm','outp',r->first+j,&v,4,mode!=0))return 0;
  if(!mode){r->actual[j]=v;if(fabs(v-.70)>.025)return 0;}
 }
 return 1;
}
static NSString *setup(Route *r){
 r->in=get32(1,'dIn ','glob');r->out=get32(1,'dOut','glob');
 if(!current(r)||get32(r->in,'tran','glob')!='bltn'||get32(r->out,'tran','glob')!='bltn')
  return @"请选用内置麦克风和扬声器，取消静音并断开耳机。";
 if(prop(r->in,'uid ','glob',0,&r->mic,sizeof(id),0)||prop(r->out,'uid ','glob',0,&r->spk,sizeof(id),0)||!r->mic||!r->spk)
  return @"无法读取音频设备标识。";
 if([[r->spk lowercaseString] containsString:@"head"]||[[r->mic lowercaseString] containsString:@"head"]||[[r->spk lowercaseString] containsString:@"lineout"]||[[r->mic lowercaseString] containsString:@"linein"])return @"请断开耳机和外接音频设备。";
 r->channels=1;
 if(prop(r->out,'volm','outp',0,&r->before[0],4,0)){
  r->first=1;r->channels=2;
  for(int j=0;j<2;j++)if(prop(r->out,'volm','outp',j+1,&r->before[j],4,0))return @"无法读取系统音量。";
 }
 r->touched=1;
 if(!volume(r,1))return @"系统拒绝调节输出音量。";
 usleep(250000);
 if(!volume(r,0))return @"无法把系统音量设为 70%。";
 return nil;
}
typedef struct {short *data;atomic_int n,error;} Capture;
static void receive(void *ctx,AudioQueueRef q,AudioQueueBufferRef b,const AudioTimeStamp *t,UInt32 count,const AudioStreamPacketDescription *packets){
 Capture *a=ctx;int i=atomic_load(&a->n),n=b->mAudioDataByteSize/2;
 if(n>TOTAL-i)n=TOTAL-i;
 if(n>0)memcpy(a->data+i,b->mAudioData,n*2);
 atomic_store(&a->n,i+n);
 if(i+n<TOTAL&&AudioQueueEnqueueBuffer(q,b,0,NULL))atomic_store(&a->error,1);
}
static void played(void *ctx,AudioQueueRef q,AudioQueueBufferRef b){}
static int save(const char *filename,const void *data,size_t bytes){
 FILE *f=fopen(filename,"wb");if(!f)return 0;
 int ok=fwrite(data,1,bytes,f)==bytes;return fclose(f)==0&&ok;
}
static NSString *recordOne(Route *r,unsigned char *wav,const char *path,int *frames){
 AudioStreamBasicDescription fmt={48000,'lpcm',12,2,1,2,1,16,0};
 AudioQueueRef in=NULL,out=NULL;AudioQueueBufferRef b=NULL;
 unsigned char *raw=malloc(44+TOTAL*2);
 if(!raw)return @"内存不足";
 Capture a={.data=(short*)(raw+44)};NSString *err=nil;
 int started=0,rc=0;
 #define TRY(f) if((rc=(f))!=0){err=[NSString stringWithFormat:@"音频设备初始化失败（%d）",rc];goto end;}
 TRY(AudioQueueNewInput(&fmt,receive,&a,NULL,NULL,0,&in))
 TRY(AudioQueueNewOutput(&fmt,played,NULL,NULL,NULL,0,&out))
 TRY(AudioQueueSetProperty(in,'aqcd',&r->mic,sizeof(id)))
 TRY(AudioQueueSetProperty(out,'aqcd',&r->spk,sizeof(id)))
 for(int j=0;j<6;j++){
  TRY(AudioQueueAllocateBuffer(in,4800,&b))
  TRY(AudioQueueEnqueueBuffer(in,b,0,NULL))
 }
 TRY(AudioQueueAllocateBuffer(out,FRAMES*2,&b))
 memcpy(b->mAudioData,wav+44,FRAMES*2);b->mAudioDataByteSize=FRAMES*2;
 TRY(AudioQueueEnqueueBuffer(out,b,0,NULL))
 TRY(AudioQueueStart(in,NULL))
 for(int tick=0;atomic_load(&a.n)<TOTAL;tick++){
  if(atomic_load(&cancelled)){err=@"测量已停止。";break;}
  if(atomic_load(&a.error)||tick>850){err=@"录音超时或队列中断。";break;}
  if(tick%5==0&&(!current(r)||!volume(r,0))){err=@"设备路由或音量改变，测量已停止。";break;}
  if(!started&&atomic_load(&a.n)>=14400){TRY(AudioQueueStart(out,NULL)) started=1;}
  usleep(20000);
 }
 end:
 if(out){AudioQueueStop(out,1);AudioQueueDispose(out,1);}
 if(in){AudioQueueStop(in,1);AudioQueueDispose(in,1);}
 *frames=atomic_load(&a.n);
 if(*frames){
  memcpy(raw,wav,44);UInt32 sz=*frames*2;memcpy(raw+40,&sz,4);sz+=36;memcpy(raw+4,&sz,4);
  if(!save(path,raw,44+*frames*2))err=@"写入录音失败，请检查目录权限与剩余空间。";
 }
 free(raw);return err;
}
static NSTextField *label(NSView *v,NSRect frame,NSString *text,double size,double weight,NSColor *color){
 NSTextField *t=[[NSTextField alloc]initWithFrame:frame];[t setEditable:0];[t setBordered:0];[t setDrawsBackground:0];
 [t setFont:[NSFont systemFontOfSize:size weight:weight]];[t setTextColor:color];[t setStringValue:text];[v addSubview:t];return t;
}
static NSButton *button(NSView *v,NSRect frame,NSString *title,id target,SEL action){
 NSButton *b=[[NSButton alloc]initWithFrame:frame];[b setTitle:title];[b setBezelStyle:1];[b setTarget:target];[b setAction:action];[v addSubview:b];return b;
}
@interface Meter:NSObject {
 NSWindow *win;NSTextField *folder,*status;NSProgressIndicator *progress;NSButton *start,*choose,*show;
 NSString *root,*last;int busy;
}
@end
@implementation Meter
-(void)applicationDidFinishLaunching:(id)note{
 win=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,570,430) styleMask:7 backing:2 defer:0];
 [win setTitle:@"听差   ·   SweepLab"];[win setReleasedWhenClosed:0];[win setDelegate:(id)self];
 NSView *v=[win contentView];NSColor *light=[NSColor secondaryLabelColor],*ink=[NSColor labelColor];
 label(v,NSMakeRect(32,375,510,23),@"SWEEPLAB     /     本机声学测量",13,.5,[NSColor systemTealColor]);
 label(v,NSMakeRect(30,319,510,48),@"相对频响",33,.5,ink);
 label(v,NSMakeRect(32,285,515,26),@"20 Hz – 20 kHz    ·    48 kHz PCM    ·    1/3 倍频程平滑",16,.2,ink);
 label(v,NSMakeRect(32,219,515,60),@"内置扬声器 → 内置麦克风，连续 5 轮，约 65 秒。\n系统音量将调至 70%，测完恢复。请断开耳机并保持安静。",14,0,light);
 choose=button(v,NSMakeRect(25,182,146,36),@"选择保存文件夹…",self,@selector(pick:));
 folder=label(v,NSMakeRect(180,187,350,24),@"将保存 CSV、原始 WAV 和测量记录",13,0,light);[folder setLineBreakMode:5];
 progress=[[NSProgressIndicator alloc]initWithFrame:NSMakeRect(33,151,504,15)];[progress setIndeterminate:0];[v addSubview:progress];
 status=label(v,NSMakeRect(32,83,512,52),@"就绪  ·  至少 3 轮有效才生成曲线",14,.2,ink);
 show=button(v,NSMakeRect(25,29,145,38),@"打开结果文件夹",self,@selector(reveal:));[show setEnabled:0];
 start=button(v,NSMakeRect(397,29,145,38),@"开始测量",self,@selector(go:));[start setKeyEquivalent:@"\r"];
 [win center];[win makeKeyAndOrderFront:nil];[[NSApplication sharedApplication] activateIgnoringOtherApps:1];
}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(id)sender{return 1;}
-(BOOL)windowShouldClose:(id)sender{if(busy)atomic_store(&cancelled,1);return !busy;}
-(NSUInteger)applicationShouldTerminate:(id)sender{if(busy)atomic_store(&cancelled,1);return busy?0:1;}
-(void)pick:(id)sender{
 NSOpenPanel *p=[NSOpenPanel openPanel];[p setCanChooseDirectories:1];[p setCanChooseFiles:0];[p setCanCreateDirectories:1];[p setPrompt:@"选择文件夹"];
 if([p runModal]==1){[root release];root=[[[p URL]path]copy];[folder setStringValue:root];}
}
-(void)reveal:(id)sender{if(last)[[NSWorkspace sharedWorkspace]openFile:last];}
-(void)finish:(NSString*)s{
 busy=0;[start setEnabled:1];[choose setEnabled:1];[start setTitle:@"开始测量"];[show setEnabled:last!=nil];[status setStringValue:s];[progress setDoubleValue:100];
}
-(void)permission:(id)allowed{
 if(!allowed||atomic_load(&cancelled)){[self finish:@"未开始。请在“隐私与安全性 → 麦克风”中允许 SweepLab。"];return;}
 time_t t=time(NULL);struct tm tm;localtime_r(&t,&tm);char name[96];strftime(name,sizeof name,"SweepLab-%Y%m%d-%H%M%S",&tm);
 NSString *dst=[root stringByAppendingPathComponent:[NSString stringWithUTF8String:name]];
 if(mkdir(PATH(dst),0700)){[self finish:@"无法新建目录，请更换文件夹后重试。"];return;}
 [last release];last=[dst copy];
 [NSThread detachNewThreadSelector:@selector(run:) toTarget:self withObject:last];
}
-(void)go:(id)sender{
 if(busy){atomic_store(&cancelled,1);[start setEnabled:0];[status setStringValue:@"正在停止并恢复音量…"];return;}
 if(!root)[self pick:nil];if(!root)return;
 busy=1;atomic_store(&cancelled,0);[start setTitle:@"停止测量"];[choose setEnabled:0];[show setEnabled:0];[progress setDoubleValue:0];[status setStringValue:@"检查麦克风权限与设备…"];
 if([AVCaptureDevice authorizationStatusForMediaType:@"soun"]==3)[self permission:self];
 else [AVCaptureDevice requestAccessForMediaType:@"soun" completionHandler:^(BOOL ok){
  [self performSelectorOnMainThread:@selector(permission:) withObject:ok?self:nil waitUntilDone:0];
 }];
}
-(void)step:(NSString*)s{
 static int count; if([s containsString:@"第 1 "])count=0;
 [progress setDoubleValue:count++*18];[status setStringValue:s];
}
-(void)run:(NSString*)dir{
 @autoreleasepool {
  NSString *err=nil;Route r={0};int result=-10,frames[5]={0};time_t times[5]={0};
  NSString *src=[[NSBundle mainBundle]pathForResource:@"sweep" ofType:@"wav"];
  FILE *f=src?fopen(PATH(src),"rb"):NULL;int size=44+2*FRAMES;unsigned char *wav=malloc(size);
  if(!f||!wav||fread(wav,1,size,f)!=size||!save(PATH([dir stringByAppendingPathComponent:@"sweep.wav"]),wav,size))err=@"参考文件读取或写入失败。";
  if(f)fclose(f);
  if(!err)err=setup(&r);
  for(int i=0;!err&&i<5;i++){
   if(atomic_load(&cancelled)){err=@"测量已停止。";break;}
   NSString *msg=[NSString stringWithFormat:@"第 %d / 5 轮  ·  正在采集，请勿调整音量",i+1];
   [self performSelectorOnMainThread:@selector(step:) withObject:msg waitUntilDone:0];
   NSString *file=[dir stringByAppendingPathComponent:[NSString stringWithFormat:@"take-%02d.wav",i+1]];
   times[i]=time(NULL);err=recordOne(&r,wav,PATH(file),&frames[i]);
  }
  int restored=!r.touched||volume(&r,2);
  [r.mic release];[r.spk release];free(wav);
  if(!err){
   [self performSelectorOnMainThread:@selector(step:) withObject:@"正在对齐、反卷积并计算 1/3 倍频程曲线…" waitUntilDone:0];
   result=analyze(PATH(dir));
  }
  char model[128]={0},os[128]={0};size_t len=sizeof model;
  sysctlbyname("hw.model",model,&len,NULL,0);len=sizeof os;sysctlbyname("kern.osproductversion",os,&len,NULL,0);
  FILE *info=fopen(PATH([dir stringByAppendingPathComponent:@"session.json"]),"wb");
  if(info){
   fprintf(info,"{\n\"version\":1,\"model\":\"%s\",\"macOS\":\"%s\",\"sample_rate\":48000,\"format\":\"pcm16 mono\",\"reference\":\"sweep.wav\",\"input_id\":%u,\"speaker_id\":%u,\"volume_channels\":%u,\"volume_before\":[%.4f,%.4f],\"volume_target\":0.7,\"volume_readback\":[%.4f,%.4f],\"restore_requested_ok\":%d,\"analysis_result\":%d,\"takes\":[",model,os,r.in,r.out,r.channels,r.before[0],r.before[1],r.actual[0],r.actual[1],restored,result);
   for(int j=0;j<5;j++)fprintf(info,"%s{\"index\":%d,\"start_unix_s\":%lld,\"frames\":%d}",j?",":"",j+1,(long long)times[j],frames[j]);
   fprintf(info,"]}\n");if(fclose(info))err=@"写入元数据失败。";
  }else err=@"写入元数据失败。";
  if(!restored)err=@"系统未能恢复音量，请手动检查。";
  if(!err)err=result>=3?[NSString stringWithFormat:@"有效 %d / 5 轮，已保存 response.csv。",result]:result<0?@"分析失败，请检查录音和剩余空间。":[NSString stringWithFormat:@"只通过 %d 轮，未生成曲线。请查看 quality.csv。",result];
  [self performSelectorOnMainThread:@selector(finish:) withObject:err waitUntilDone:1];
 }
}
@end
int main(void){
 @autoreleasepool{
 NSApplication *app=[NSApplication sharedApplication];Meter *delegate=[Meter new];
 [app setActivationPolicy:0];[app setDelegate:(id)delegate];[app run];
 }
 return 0;
}
