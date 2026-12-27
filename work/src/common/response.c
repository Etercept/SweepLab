// Same file on Android, macOS and the host test bench. Paths contain fixed PCM WAVs.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define FS 48000
#define N 524288
#define NF 16384
#define P 121
#define R 5
#define A 21600
#define B 489600
#define LEN 33600
#define S 76800
#define E 460800
#define REF 542400
#define PI 3.14159265358979323846
typedef struct { double r,i; } C;
typedef struct {
 const char *reason;
 double irpeak,start,ppm,c1,c2,peak,noise,anchor,dist,db[P],snr[P];
 int count,clipped;
} Trial;
static double sq(double x){return x*x;}
static double hz(int i){return 20*exp(log(1000.)*i/(P-1));}
static double logdb(double x){return 10*log10(x+1e-30);}
static double median(double *v,int n){
 for(int i=1;i<n;i++){int j=i;double t=v[i];while(j&&v[j-1]>t){v[j]=v[j-1];j--;}v[j]=t;}
 return n?(v[n/2]+v[(n-1)/2])*.5:0;
}
static void fft(C *x,int n){
 for(int i=1,j=0;i<n;i++){
  int b=n>>1;while(j&b){j^=b;b>>=1;}j|=b;
  if(i<j){C t=x[i];x[i]=x[j];x[j]=t;}
 }
 for(int m=1;m<n;m<<=1){
  double cr=cos(PI/m),ci=-sin(PI/m);
  for(int k=0;k<n;k+=2*m){
   double wr=1,wi=0;
   for(int j=k;j<k+m;j++){
    C a=x[j],b=x[j+m];
    double r=b.r*wr-b.i*wi,i=b.r*wi+b.i*wr;
    x[j]=(C){a.r+r,a.i+i};x[j+m]=(C){a.r-r,a.i-i};
    double t=wr*cr-wi*ci;wi=wi*cr+wr*ci;wr=t;
   }
  }
 }
}
static double power(C *f,int n,int k){
 double w=exp(log(2.)/6);
 double lo=hz(k)/w,hi=hz(k)*w;
 if(lo<20)lo=20;if(hi>20000)hi=20000;
 int a=(int)ceil(lo*n/FS),b=(int)ceil(hi*n/FS);
 if(a>=b){a=(int)(hz(k)*n/FS+.5);b=a+1;}
 double s=0;
 for(int i=a;i<b;i++)s+=sq(f[i].r)+sq(f[i].i);
 return s/(b-a);
}

// Match the two identical high-frequency acoustic timing sweeps by FFT correlation.
static double syncAt(short *y,int n,short *x,int l,int h,double *score,C *a,C *b){
 if(l<0)l=0;if(h>n-LEN)h=n-LEN;
 if(h<=l)return -1;
 int m=1;while(m<h-l+LEN)m*=2;
 memset(a,0,m*sizeof(C));memset(b,0,m*sizeof(C));
 double ex=0,ey=0;
 for(int i=0;i<LEN;i++){b[i].r=x[i];ex+=sq(x[i]);ey+=sq(y[l+i]);}
 for(int i=0;i<h-l+LEN;i++)a[i].r=y[l+i];
 fft(a,m);fft(b,m);
 for(int i=0;i<m;i++){
  C u=a[i],v=b[i];
  a[i]=(C){u.r*v.r+u.i*v.i,u.r*v.i-u.i*v.r};
 }
 fft(a,m);
 double best=0;int p=0;
 for(int j=0;j<=h-l;j++){
  if(j)ey+=sq(y[l+j+LEN-1])-sq(y[l+j-1]);
  double c=fabs(a[j].r)/(m*sqrt(ey*ex+1));
  if(c>best){best=c;p=j;}
 }
 *score=best;
 double u=fabs(a[(p-1+m)%m].r),v=fabs(a[(p+1)%m].r);
 double d=2*fabs(a[p].r)-u-v;
 return l+p+(d>fabs(v-u)?.5*(v-u)/d:0);
}
// Complex regularised division, inverse FFT, peak-centred asymmetric Tukey, FFT.
// Use the same window on a unity reference to remove band-edge window bias.
static double windowIR(C *h,double *out){
 fft(h,N); // input holds conjugated transfer function
 int peak=0;
 for(int j=-2400;j<=2400;j++){
  int k=(N+j)%N;
  if(fabs(h[k].r)>fabs(h[peak].r))peak=k;
 }
 for(int i=0;i<N;i++){
  int d=(i-peak+N+N/2)%N-N/2;
  double u=d<0?-d/6000.:d/24000.;
  double w=u>=1?0:u<=.75?1:.5+.5*cos(PI*(u-.75)*4);
  h[i]=(C){h[i].r*w/N,0};
 }
 fft(h,N);for(int k=0;k<P;k++)out[k]=power(h,N,k);
 return peak>N/2?peak-N:peak;
}
static void deconvolve(C *y,C *x,double *out,Trial *r){
 for(int i=0;i<N;i++){
  double f=(double)(i>N/2?N-i:i)*FS/N;
  double band=f<12||f>20300?0:f<19?.5-.5*cos(PI*(f-12)/7):f>20000?.5+.5*cos(PI*(f-20000)/300):1;
  C a=y[i],b=x[i];
  double scale=band/(sq(b.r)+sq(b.i)+10000);
  y[i]=(C){(a.r*b.r+a.i*b.i)*scale,(a.r*b.i-a.i*b.r)*scale};
 }
 double peak=windowIR(y,out);if(r)r->irpeak=peak;
}
static void spectrum(short *y,double start,double slope,C *buf,double *out){
 // 32-tap Blackman-windowed sinc, fractional phase table.
 double *t=malloc(513*32*sizeof(double));
 if(!t){for(int k=0;k<P;k++)out[k]=0;return;}
 for(int p=0;p<=512;p++)for(int j=0;j<32;j++){
  double u=PI*(j-15-p/512.);
  t[p*32+j]=(fabs(u)<1e-9?1:sin(u)/u)*(.42+.5*cos(u/16)+.08*cos(u/8));
 }
 memset(buf,0,N*sizeof(C));
 for(int i=S-4800;i<E+26400;i++){
  double q=start+slope*i;int m=(int)q,p=(int)((q-m)*512+.5);
  double v=0;for(int j=0;j<32;j++)v+=y[m+j-15]*t[p*32+j];
  if(i<S-2400)v*=.5-.5*cos(PI*(i-S+4800)/2400);
  if(i>E+24000)v*=.5-.5*cos(PI*(E+26400-i)/2400);
  buf[i-S+4800].r=v;
 }
 free(t);fft(buf,N);for(int k=0;k<P;k++)out[k]=power(buf,N,k);
}
static short *readwav(const char *path,int *n){
 FILE *f=fopen(path,"rb");if(!f)return NULL;
 unsigned char h[44];if(fread(h,1,44,f)!=44||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVEfmt ",8)||h[20]!=1||h[22]!=1||h[24]!=128||h[25]!=187||h[34]!=16||memcmp(h+36,"data",4)){fclose(f);return NULL;}
 unsigned size=h[40]+256u*h[41]+65536u*h[42]+16777216u*h[43];
 if(size>FS*2*18||size%2){fclose(f);return NULL;}
 *n=size/2;short *v=malloc(size);if(v&&fread(v,2,*n,f)!=(unsigned)*n){free(v);v=NULL;}
 fclose(f);return v;
}
static const char *measure(Trial *r,short *ref,double *base,short *y,int n,C *buf,C *x,C *tmp){
 if(!y||n<B+LEN)return "short_or_missing";
 int clipped=0;
 for(int i=0;i<n;i++){double v=fabs((double)y[i]);if(v>=32760)clipped++;if(v>r->peak)r->peak=v;}
 r->clipped=clipped;
 if(clipped>=4)return "clipping";
 if(r->peak<20)return "silence";
 double a=syncAt(y,n,ref+A,17000,A+FS,&r->c1,buf,tmp);
 double b=syncAt(y,n,ref+B,(int)a+B-A-6000,(int)a+B-A+6000,&r->c2,buf,tmp);
 if(r->c1<.075||r->c2<.075)return "sync_failed";
 double ratio=(b-a)/(B-A);
 r->ppm=(ratio-1)*1e6;r->start=a-A*ratio;
 if(fabs(r->ppm)>1500)return "clock_drift";
 if(a<NF+1600||r->start+(E+26400)*ratio+20>=n)return "truncated";
 double sum=0;
 for(int j=0;j<NF;j++){double v=y[(int)a-NF-1440+j];sum+=v*v;buf[j]=(C){v*(.5-.5*cos(2*PI*j/NF)),0};}
 r->noise=sqrt(sum/NF);fft(buf,NF);
 double noise[P],signal[P];
 for(int k=0;k<P;k++)noise[k]=power(buf,NF,k)/(.375*NF)*(E-S+31200);
 spectrum(y,r->start,ratio,buf,signal);
 double transfer[P];deconvolve(buf,x,transfer,r);
 int anchors=0;
 for(int k=0;k<P;k++){
  r->snr[k]=logdb(signal[k]/(noise[k]+1));
  r->db[k]=logdb(transfer[k]/(base[k]+1e-12));
  if(r->snr[k]>=10){
   r->count++;
   if(hz(k)>=500&&hz(k)<=2000){anchors++;r->anchor+=r->db[k];}
  }
 }
 if(anchors<16||r->count<40)return "low_snr";
 r->anchor/=anchors;
 return NULL;
}
static int finish(FILE *f){int ok=!ferror(f);return fclose(f)==0&&ok;}
// Returns number of accepted runs, or negative error.
int analyze(const char *dir){
 char path[4096];int n=0;
 snprintf(path,sizeof path,"%s/sweep.wav",dir);short *ref=readwav(path,&n);
 if(!ref||n!=REF){free(ref);return -1;}
 C *buf=malloc(N*sizeof(C)),*x=malloc(N*sizeof(C)),*tmp=malloc(N/2*sizeof(C));if(!buf||!x||!tmp){free(ref);free(buf);free(x);free(tmp);return -2;}
 double base[P];spectrum(ref,0,1,x,base);memcpy(buf,x,N*sizeof(C));deconvolve(buf,x,base,NULL);
 Trial rows[R]={0};double levels[R];int count=0;
 for(int i=0;i<R;i++){
  snprintf(path,sizeof path,"%s/take-%02d.wav",dir,i+1);
  short *y=readwav(path,&n);Trial *r=rows+i;
  r->reason=measure(r,ref,base,y,n,buf,x,tmp);free(y);
  if(!r->reason)levels[count++]=r->anchor;
 }
 free(buf);free(x);free(tmp);free(ref);
 double center=median(levels,count),typ[P];int usable[P];
 for(int k=0;k<P;k++){
  int m=0;
  for(int i=0;i<R;i++){Trial *r=rows+i;if(!r->reason&&r->snr[k]>=10)levels[m++]=r->db[k]-r->anchor;}
  typ[k]=median(levels,m);usable[k]=m>=3;
 }
 int valid=0;
 for(int i=0;i<R;i++){
  Trial *r=rows+i;if(r->reason)continue;
  double err=0;int m=0;
  for(int k=0;k<P;k++)if(usable[k]&&r->snr[k]>=10){err+=sq(r->db[k]-r->anchor-typ[k]);m++;}
  if(m)r->dist=sqrt(err/m);
  if(count>=3&&(m<32||r->dist>4||fabs(r->anchor-center)>5))r->reason="outlier";
  else valid++;
 }
 snprintf(path,sizeof path,"%s/quality.csv",dir);FILE *f=fopen(path,"wb");if(!f)return -3;
 fprintf(f,"take,status,offset_samples,drift_ppm,sync1,sync2,peak_dbfs,noise_dbfs,usable_bands,anchor_db,shape_rms_db,ir_peak_samples,clip_samples\r\n");
 for(int i=0;i<R;i++){
  Trial *r=rows+i;
  fprintf(f,"%d,%s,%.3f,%.2f,%.4f,%.4f,%.2f,%.2f,%d,%.3f,%.3f,%.0f,%d\r\n",i+1,r->reason?r->reason:"ok",r->start,r->ppm,r->c1,r->c2,logdb(sq(r->peak/32768)),logdb(sq(r->noise/32768)),r->count,r->anchor,r->dist,r->irpeak,r->clipped);
 }
 if(!finish(f))return -3;
 snprintf(path,sizeof path,"%s/repeats.csv",dir);f=fopen(path,"wb");if(!f)return -3;
 fprintf(f,"frequency_hz,take_01_db,take_02_db,take_03_db,take_04_db,take_05_db\r\n");
 for(int k=0;k<P;k++){
  fprintf(f,"%.3f",hz(k));for(int j=0;j<R;j++){
   Trial *r=rows+j;
   if(!r->reason&&r->snr[k]>=10&&fabs(r->db[k]-r->anchor-typ[k])<=6)fprintf(f,",%.3f",r->db[k]-r->anchor);
   else fprintf(f,",");
  }
  fprintf(f,"\r\n");
 }
 if(!finish(f))return -3;
 if(valid<3)return valid;
 snprintf(path,sizeof path,"%s/response.csv",dir);f=fopen(path,"wb");if(!f)return -3;
 fprintf(f,"frequency_hz,relative_db,transfer_db,sd_db,valid_runs,mean_snr_db,status\r\n");
 int good=0;
 for(int k=0;k<P;k++){
  double rel=0,powerSum=0,raw=0,sum2=0,snr=0;int m=0;
  for(int i=0;i<R;i++){
   Trial *r=rows+i;if(r->reason||r->snr[k]<10||fabs(r->db[k]-r->anchor-typ[k])>6)continue;
   double x=r->db[k]-r->anchor;rel+=x;raw+=exp(r->db[k]*log(10.)/10);powerSum+=exp(x*log(10.)/10);sum2+=x*x;snr+=r->snr[k];m++;
  }
  if(m<3)fprintf(f,"%.3f,,,,%d,,insufficient\r\n",hz(k),m);
  else{good++;fprintf(f,"%.3f,%.3f,%.3f,%.3f,%d,%.2f,ok\r\n",hz(k),logdb(powerSum/m),logdb(raw/m),sqrt(fabs((sum2-rel*rel/m)/(m-1))),m,snr/m);}
 }
 if(!finish(f)||good<24){remove(path);return good<24?-4:-3;}
 return valid;
}
#ifdef __ANDROID__
#include <jni.h>
JNIEXPORT jint JNICALL Java_org_sweeplab_meter_Main_analyze(JNIEnv *env,jclass cls,jstring path){
 const char *s=(*env)->GetStringUTFChars(env,path,NULL);if(!s)return -1;
 int n=analyze(s);(*env)->ReleaseStringUTFChars(env,path,s);return n;
}
#endif
#ifdef TEST
int main(int argc,char **argv){if(argc!=2)return 1;printf("%d\n",analyze(argv[1]));return 0;}
#endif
