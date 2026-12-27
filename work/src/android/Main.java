package org.sweeplab.meter;
import android.Manifest;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.media.*;
import android.media.audiofx.*;
import android.net.Uri;
import android.os.*;
import android.provider.DocumentsContract;
import android.view.*;
import android.widget.*;
import org.json.*;
import java.io.*;
import java.nio.*;
import java.util.*;
import java.text.SimpleDateFormat;

public final class Main extends Activity {
 static { System.loadLibrary("response"); }
 private static native int analyze(String dir);
 static final int RATE=48000, STREAM=AudioManager.STREAM_MUSIC, INK=0xff10384a, SEA=0xff007769;
 AudioManager am; AudioDeviceInfo mic,speaker;
 TextView location,status; Button choose,start,again; ProgressBar bar;
 volatile boolean busy,cancel,recording;
 Uri tree; File last; int target,old,max,source;
 int dp(int n){return Math.round(getResources().getDisplayMetrics().density*n);}
 LinearLayout page;
 TextView label(String s,int size,int color,int gap){
  TextView v=new TextView(this);v.setText(s);v.setTextColor(color);v.setTextSize(size);
  v.setPadding(0,dp(gap),0,0);v.setLineSpacing(dp(3),1);page.addView(v);return v;
 }
 Button button(String s,boolean primary,int gap){
  Button b=new Button(this);b.setText(s);b.setAllCaps(false);b.setTextSize(16);b.setTextColor(primary?Color.WHITE:INK);
  GradientDrawable g=new GradientDrawable();g.setColor(primary?SEA:0xffe0eeec);g.setCornerRadius(dp(14));b.setBackground(g);
  LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,dp(54));p.topMargin=dp(gap);page.addView(b,p);return b;
 }
 public void onCreate(Bundle state){
  super.onCreate(state);am=(AudioManager)getSystemService(AUDIO_SERVICE);
  ScrollView scroll=new ScrollView(this);scroll.setBackgroundColor(0xfff5f9f8);
  scroll.setOnApplyWindowInsetsListener((v,w)->{v.setPadding(w.getSystemWindowInsetLeft(),w.getSystemWindowInsetTop(),w.getSystemWindowInsetRight(),w.getSystemWindowInsetBottom());return w;});
  page=new LinearLayout(this);page.setOrientation(LinearLayout.VERTICAL);page.setPadding(dp(24),dp(20),dp(24),dp(32));
  scroll.addView(page);setContentView(scroll);
  label("SWEEPLAB     /     本机声学测量",13,SEA,12).setTypeface(Typeface.DEFAULT_BOLD);
  label("相对频响",32,INK,12).setTypeface(Typeface.DEFAULT_BOLD);
  label("20 Hz  –  20 kHz     ·     48 kHz PCM",17,INK,6);
  label("内置扬声器 → 内置麦克风\n连续 5 轮，约 65 秒。媒体音量将调至最接近 70% 的档位，测完恢复。",15,INK,20);
  label("断开耳机和蓝牙音频，保持安静。请勿贴耳，测量期间保持应用在前台。",14,0xff576874,12);
  choose=button("选择保存文件夹",false,22);
  location=label("每次新建子文件夹，保存 CSV、WAV 和测量记录。",13,0xff476374,8);
  bar=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);bar.setMax(1000);
  LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,dp(10));lp.topMargin=dp(22);page.addView(bar,lp);
  status=label("就绪  ·  至少 3 轮有效才生成曲线",15,INK,10);
  start=button("开始测量",true,20);
  again=button("重新导出上次文件",false,10);
  String path=getPreferences(0).getString("last","");
  if(!path.isEmpty())last=new File(path);
  again.setVisibility(last!=null&&last.isDirectory()?View.VISIBLE:View.GONE);
  choose.setOnClickListener(v->pick());
  start.setOnClickListener(v->{if(busy){cancel=true;start.setEnabled(false);status.setText("正在停止并恢复音量…");}else if(tree==null)pick();else if(checkSelfPermission(Manifest.permission.RECORD_AUDIO)!=PackageManager.PERMISSION_GRANTED)requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO},7);else launch(false);});
  again.setOnClickListener(v->{if(tree==null)pick();else launch(true);});
 }
 void pick(){startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_WRITE_URI_PERMISSION),9);}
 protected void onActivityResult(int req,int result,Intent data){
  super.onActivityResult(req,result,data);
  if(req==9&&result==RESULT_OK&&data!=null){tree=data.getData();location.setText("保存至  "+DocumentsContract.getTreeDocumentId(tree));}
 }
 public void onRequestPermissionsResult(int req,String[] p,int[] g){
  super.onRequestPermissionsResult(req,p,g);
  if(req==7&&g.length>0&&g[0]==0)launch(false);else status.setText("请在应用权限里允许使用麦克风。");
 }
 protected void onStop(){if(recording)cancel=true;super.onStop();}
 public void onBackPressed(){if(busy)cancel=true;else super.onBackPressed();}
 void update(String s,int value){runOnUiThread(()->{bar.setProgress(value);if(s!=null)status.setText(s);});}
 void launch(boolean exportOnly){
  if(busy)return;
  busy=true;recording=!exportOnly;cancel=false;choose.setEnabled(false);again.setEnabled(false);
  start.setText(exportOnly?"正在导出":"停止测量");start.setEnabled(!exportOnly);
  getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
  new Thread(()->{
   String msg="";File folder=exportOnly?last:null;
   try{
    if(!exportOnly){
     folder=new File(getFilesDir(),"SweepLab-"+new SimpleDateFormat("yyyyMMdd-HHmmss-SSS",Locale.US).format(new Date()));
     if(!folder.mkdirs())throw new IOException("无法新建测量目录");
     update("检查内置设备和音量…",0);
     try{int ok=measure(folder);msg=ok>=3?"有效 "+ok+"/5 轮 · response.csv":"未生成曲线 · "+(ok>=0?"有效 "+ok+"/5 轮，请检查 quality.csv":"分析错误 "+ok);}
     catch(Exception ex){msg="测量中止 · "+ex.getMessage();}
     finally{recording=false;}
    }else msg="已重新导出";
    if(folder!=null&&new File(folder,"session.json").isFile()){
     File prev=last;last=folder;getPreferences(0).edit().putString("last",folder.getAbsolutePath()).commit();
     if(prev!=null&&!prev.equals(folder)&&new File(prev,".saved").exists())clearSaved(prev);
     update("正在保存到所选文件夹…",975);export(folder);
     new File(folder,".saved").createNewFile();
     msg+="\n已保存到 "+folder.getName();
    }
   }catch(Exception ex){msg+="\n保存失败 · "+ex.getMessage()+"\n可换目录重新导出。";}
   String done=msg;
   runOnUiThread(()->{
    recording=busy=false;getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    choose.setEnabled(true);again.setEnabled(true);if(last!=null)again.setVisibility(View.VISIBLE);
    start.setText("开始测量");start.setEnabled(true);status.setText(done);bar.setProgress(1000);
   });
  },"SweepLab").start();
 }
 void clearSaved(File dir){File[] files=dir.listFiles();if(files!=null)for(File f:files)f.delete();dir.delete();}
 void export(File dir)throws IOException{
  ContentResolver cr=getContentResolver();Uri parent=DocumentsContract.buildDocumentUriUsingTree(tree,DocumentsContract.getTreeDocumentId(tree));
  Uri dst=DocumentsContract.createDocument(cr,parent,DocumentsContract.Document.MIME_TYPE_DIR,dir.getName());
  if(dst==null)throw new IOException("无法创建文件夹");
  File[] files=dir.listFiles();if(files==null)throw new IOException("读取文件失败");
  for(File f:files){
   String name=f.getName();if(name.startsWith("."))continue;
   String type=name.endsWith(".wav")?"audio/wav":name.endsWith(".json")?"application/json":"text/csv";
   Uri uri=DocumentsContract.createDocument(cr,dst,type,name);if(uri==null)throw new IOException(name);
   try(InputStream in=new FileInputStream(f);OutputStream out=cr.openOutputStream(uri,"w")){
    byte[] b=new byte[65536];int n;while((n=in.read(b))>0)out.write(b,0,n);
   }
  }
 }
 static void write(File file,byte[] b)throws IOException{try(FileOutputStream out=new FileOutputStream(file)){out.write(b);}}
 void check(boolean cond,String s)throws IOException{if(!cond)throw new IOException(s);}
 void route()throws IOException{
  check(am.getMode()==AudioManager.MODE_NORMAL,"请结束通话后重试");
  for(AudioDeviceInfo d:am.getDevices(AudioManager.GET_DEVICES_OUTPUTS)){
   int t=d.getType();
   check(t!=3&&t!=4&&t!=7&&t!=8&&t!=11&&t!=12&&t!=22&&t!=23&&t!=26&&t!=27,"请断开耳机、USB 和蓝牙音频设备");
   if(t==AudioDeviceInfo.TYPE_BUILTIN_SPEAKER)speaker=d;
  }
  for(AudioDeviceInfo d:am.getDevices(AudioManager.GET_DEVICES_INPUTS))if(d.getType()==AudioDeviceInfo.TYPE_BUILTIN_MIC&&mic==null)mic=d;
  check(speaker!=null&&mic!=null,"找不到内置扬声器或麦克风");
 }
 int measure(File dir)throws Exception{
  mic=speaker=null;route();
  max=am.getStreamMaxVolume(STREAM);old=am.getStreamVolume(STREAM);target=Math.round(.7f*max);
  check(max>0&&!am.isVolumeFixed(),"系统媒体音量不可调");
  byte[] wav=new byte[1084844];
  try(DataInputStream in=new DataInputStream(getAssets().open("sweep.wav"))){in.readFully(wav);}
  write(new File(dir,"sweep.wav"),wav);
  short[] x=new short[542400];ByteBuffer.wrap(wav,44,wav.length-44).order(ByteOrder.LITTLE_ENDIAN).asShortBuffer().get(x);
  source="true".equalsIgnoreCase(am.getProperty(AudioManager.PROPERTY_SUPPORT_AUDIO_SOURCE_UNPROCESSED))?9:6;
  JSONObject meta=new JSONObject().put("version",1).put("device",Build.MANUFACTURER+" "+Build.MODEL).put("android",Build.VERSION.RELEASE)
   .put("start_unix_ms",System.currentTimeMillis()).put("volume_before",old).put("volume_max",max).put("volume_target",target)
   .put("input_id",mic.getId()).put("speaker_id",speaker.getId()).put("sample_rate",RATE).put("format","pcm16 mono").put("reference","sweep.wav").put("runs",5);
  JSONArray takes=new JSONArray();meta.put("takes",takes);
  File info=new File(dir,"session.json");write(info,meta.toString(2).getBytes("UTF-8"));
  AudioFocusRequest focus=new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN_TRANSIENT).setAudioAttributes(attrs()).setOnAudioFocusChangeListener(v->{if(v<0&&recording)cancel=true;}).build();
  check(am.requestAudioFocus(focus)==AudioManager.AUDIOFOCUS_REQUEST_GRANTED,"无法获得音频焦点");
  try{
   am.setStreamVolume(STREAM,target,0);Thread.sleep(250);
   meta.put("volume_readback",am.getStreamVolume(STREAM));
   for(int i=0;i<5;i++){
    check(!cancel,"已停止");route();
    JSONObject take=new JSONObject().put("index",i+1).put("start_unix_ms",System.currentTimeMillis());takes.put(take);
    capture(dir,i,x,take);write(info,meta.toString(2).getBytes("UTF-8"));
   }
  }catch(Exception ex){meta.put("aborted",ex.toString());throw ex;}
  finally{
   try{am.setStreamVolume(STREAM,old,0);}finally{am.abandonAudioFocusRequest(focus);}
   meta.put("volume_after",am.getStreamVolume(STREAM));write(info,meta.toString(2).getBytes("UTF-8"));
  }
  check(!cancel,"已停止");update("正在对齐和计算频响…",935);
  int n=analyze(dir.getAbsolutePath());meta.put("analysis_result",n);write(info,meta.toString(2).getBytes("UTF-8"));return n;
 }
 AudioAttributes attrs(){return new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build();}
 AudioRecord open(int src){
  return new AudioRecord.Builder().setAudioSource(src).setAudioFormat(new AudioFormat.Builder().setSampleRate(RATE).setEncoding(2).setChannelMask(AudioFormat.CHANNEL_IN_MONO).build())
   .setBufferSizeInBytes(Math.max(96000,2*AudioRecord.getMinBufferSize(RATE,16,2))).build();
 }
 void capture(File dir,int i,short[] x,JSONObject take)throws Exception{
  update("第 "+(i+1)+" / 5 轮  ·  正在采集",i*180);
  AudioTrack track=null;AudioRecord rec=null;
  ArrayList<AudioEffect> effects=new ArrayList<>();
  short[] y=new short[x.length+48000];int pos=0;
  try{
   try{rec=open(source);}catch(RuntimeException e){if(source!=9||i!=0)throw e;source=6;rec=open(source);}
   take.put("source",source==9?"UNPROCESSED":"VOICE_RECOGNITION");
   int id=rec.getAudioSessionId();
   try{effects.add(AutomaticGainControl.create(id));}catch(Exception ignored){}
   try{effects.add(AcousticEchoCanceler.create(id));}catch(Exception ignored){}
   try{effects.add(NoiseSuppressor.create(id));}catch(Exception ignored){}
   for(AudioEffect e:effects)if(e!=null)try{e.setEnabled(false);take.put(e.getClass().getSimpleName(),e.getEnabled());}catch(Exception ignored){}
   track=new AudioTrack.Builder().setAudioAttributes(attrs()).setAudioFormat(new AudioFormat.Builder().setSampleRate(RATE).setEncoding(2).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build()).setTransferMode(AudioTrack.MODE_STATIC).setBufferSizeInBytes(x.length*2).build();
   check(rec.setPreferredDevice(mic)&&track.setPreferredDevice(speaker),"无法指定内置音频设备");
   check(track.write(x,0,x.length)==x.length,"扫频载入失败");
   rec.startRecording();long limit=SystemClock.elapsedRealtime()+17000;
   boolean playing=false;
   while(pos<y.length){
    check(!cancel,"已停止或音频被占用");check(SystemClock.elapsedRealtime()<limit,"录音超时");
    check(am.getStreamVolume(STREAM)==target&&!am.isStreamMute(STREAM),"媒体音量未保持在目标档位");
    if(!playing&&pos>=14400){route();track.play();playing=true;}
    int n=rec.read(y,pos,Math.min(2400,y.length-pos),AudioRecord.READ_NON_BLOCKING);
    check(n>=0,"录音读取失败");if(n==0){Thread.sleep(12);continue;}pos+=n;
    if(pos>10000){
     AudioDeviceInfo in=rec.getRoutedDevice();check(in!=null&&in.getType()==AudioDeviceInfo.TYPE_BUILTIN_MIC,"输入未走内置麦克风");
     if(playing&&pos>24000&&pos<550000){
      AudioDeviceInfo out=track.getRoutedDevice();check(out!=null&&out.getType()==AudioDeviceInfo.TYPE_BUILTIN_SPEAKER,"输出未走内置扬声器");
      take.put("actual_input",in.getId()).put("actual_output",out.getId());
     }
    }
    update(null,i*180+pos*180/y.length);
   }
  }finally{
   if(track!=null){try{track.stop();}catch(Exception ignored){}track.release();}
   for(AudioEffect e:effects)if(e!=null)e.release();
   if(rec!=null)rec.release();
   take.put("frames",pos);
   if(pos>0){
    ByteBuffer b=ByteBuffer.allocate(44+2*pos).order(ByteOrder.LITTLE_ENDIAN);
    b.putInt(0x46464952).putInt(36+pos*2).putInt(0x45564157).putInt(0x20746d66).putInt(16).putShort((short)1).putShort((short)1).putInt(RATE).putInt(2*RATE).putShort((short)2).putShort((short)16).putInt(0x61746164).putInt(2*pos);
    b.asShortBuffer().put(y,0,pos);write(new File(dir,"take-0"+(i+1)+".wav"),b.array());
   }
  }
 }
}
