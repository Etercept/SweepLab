"""Run from work, with SDK, JDK 17, Zig and src in this directory."""
from pathlib import Path as P
import secrets, os, subprocess, zipfile, shutil, sys
root=P.cwd()
b=P('build/android');b.mkdir(parents=True,exist_ok=True)
src=P('src/android');sdk=P('android-15');jar=P('android-35/android.jar')
jdk=P('jdk/bin');zig=next(P('.').glob('zig*/zig.exe'))
out=P('../outputs');keys=out/'Signing';keys.mkdir(exist_ok=True,parents=True)
os.environ['ZIG_GLOBAL_CACHE_DIR']=str(root/'build/cache')
def run(*a):subprocess.run([str(s) for s in a],check=True)
def java(lib,*args): run(jdk/'java.exe','-Duser.language=en','-cp',sdk/'lib'/lib,*args)
inc=b/'include';inc.mkdir(exist_ok=True)
# Minimal C and JNI declarations for the LP64 Bionic ABI. Link against import
# libraries only at build time. Package ONLY libresponse.so, never the imports.
headers={
'jni_md.h':'''#define JNIEXPORT __attribute__((visibility("default")))
#define JNIIMPORT
#define JNICALL
typedef int jint;
typedef long long jlong;
typedef signed char jbyte;
''',
'stdio.h':'''#pragma once
#include <stddef.h>
typedef struct __sFILE FILE;
int snprintf(char*,size_t,const char*,...); FILE *fopen(const char*,const char*);
int fclose(FILE*);int fprintf(FILE*,const char*,...);int ferror(FILE*);
size_t fread(void*,size_t,size_t,FILE*);int remove(const char*);
''',
'stdlib.h':'#include <stddef.h>\nvoid *malloc(size_t);void free(void*);',
'string.h':'#include <stddef.h>\nvoid *memcpy(void*,const void*,size_t);void *memset(void*,int,size_t);int memcmp(const void*,const void*,size_t);',
'math.h':'double sqrt(double),sin(double),cos(double),log(double),log10(double),exp(double),fabs(double),ceil(double);'}
for name,text in headers.items():(inc/name).write_text(text)
for cpu,abi in [('aarch64','arm64-v8a'),('x86_64','x86_64')]:
 d=b/'lib'/abi;d.mkdir(parents=True,exist_ok=True)
 ld=[sdk/'lld-bin/lld.exe','-flavor','gnu','-shared','-z','max-page-size=16384','-z','relro','-z','now','-z','noexecstack','--hash-style=both','--build-id','-s']
 cc=[zig,'cc','-target',cpu+'-linux-android','-ffreestanding','-nostdlib','-fPIC','-fno-stack-protector','-O3','-g0','-c']
 for lib,syms in [('libc.so','memcpy memset memcmp malloc free snprintf fopen fclose fprintf ferror fread remove'),('libm.so','sqrt sin cos log log10 exp fabs ceil')]:
  (b/'imports.c').write_text('\n'.join('void '+x+'(void){}' for x in syms.split()))
  run(*cc,b/'imports.c','-o',b/'imports.o')
  run(*ld,'-soname',lib,b/'imports.o','-o',b/lib)
 run(*cc,'-D__ANDROID__=1','-I',inc,'-I','jdk/include','src/common/response.c','-o',b/'response.o')
 run(*ld,'--no-undefined','-soname','libresponse.so',b/'response.o',b/'libc.so',b/'libm.so','-o',d/'libresponse.so')
classes=b/'classes';classes.mkdir(exist_ok=True)
run(jdk/'javac.exe','-J-Duser.language=en','-source','8','-target','8','-bootclasspath',str(jar)+os.pathsep+str(sdk/'core-lambda-stubs.jar'),'-encoding','UTF-8','-d',classes,src/'Main.java')
java('d8.jar','com.android.tools.r8.D8','--release','--min-api','26','--lib',jar,'--output',b,*classes.rglob('*.class'))
run(sdk/'aapt2.exe','compile','--dir',src/'res','-o',b/'res.zip')
apk=b/'plain.apk'
run(sdk/'aapt2.exe','link','-o',apk,'-I',jar,'--manifest',src/'AndroidManifest.xml',b/'res.zip')
with zipfile.ZipFile(apk,'a',zipfile.ZIP_DEFLATED) as z:
 z.write(b/'classes.dex','classes.dex');z.write('src/common/sweep.wav','assets/sweep.wav')
 for f in (b/'lib').rglob('libresponse.so'):z.write(f,f.relative_to(b))
run(sdk/'zipalign.exe','-f','4',apk,b/'aligned.apk')
ks=keys/'SweepLab.p12';pw=out/'Android-key-password.txt'
keytool=jdk/'keytool.exe'
if not ks.exists():
 if pw.exists():raise RuntimeError("Passphrase already present, check your signing key")
 pw.write_text(secrets.token_urlsafe(30)+'\n')
 run(keytool,'-genkeypair','-alias','sweeplab','-storetype','PKCS12','-keystore',ks,'-storepass:file',pw,'-keyalg','RSA','-keysize','3072','-validity','10000','-dname','CN=SweepLab Local Release')
run(keytool,'-exportcert','-rfc','-keystore',ks,'-storepass:file',pw,'-alias','sweeplab','-file',keys/'android-cert.pem')
signed=out/'SweepLab-Android.apk'
java('apksigner.jar','com.android.apksigner.ApkSignerTool','sign','--ks',ks,'--ks-key-alias','sweeplab','--ks-pass','file:'+str(pw),'--v4-signing-enabled','false','--out',signed,b/'aligned.apk')
text=subprocess.check_output([jdk/'java.exe','-cp',sdk/'lib/apksigner.jar','com.android.apksigner.ApkSignerTool','verify','--verbose','--print-certs',signed])
print(text.decode('ascii','replace'));(keys/'apk-verify.txt').write_bytes(text)
run(sdk/'zipalign.exe','-c','4',signed)
