from pathlib import Path as P
import subprocess, plistlib,os,shutil,zipfile,sys
zig=next(P('.').glob('zig*/zig.exe'));rc=next(P('.').glob('apple-code*/rcodesign.exe'))
os.environ['ZIG_GLOBAL_CACHE_DIR']=str(P.cwd()/'build/cache')
def run(*args):subprocess.run(list(map(str,args)),check=True)
b=P('build/mac');b.mkdir(parents=True,exist_ok=True)
def tbd(name,syms):
 path='/usr/lib/libobjc.A.dylib' if name=='objc' else '/System/Library/Frameworks/%s.framework/Versions/%s/%s'%(name,{'Foundation':'C','AppKit':'C'}.get(name,'A'),name)
 (b/('lib'+name+'.tbd')).write_text("""--- !tapi-tbd
tbd-version: 4
targets: [ x86_64-macos, arm64-macos ]
install-name: '%s'
exports:
  - targets: [ x86_64-macos, arm64-macos ]
    symbols: [ %s ]
...
"""%(path,', '.join("'"+s+"'" for s in syms.split())))
 return '-l'+name
links=[
tbd('objc','__objc_empty_cache _objc_alloc _objc_autoreleasePoolPop _objc_autoreleasePoolPush _objc_msgSend _objc_release _OBJC_METACLASS_$_NSObject _OBJC_CLASS_$_NSObject'),
tbd('AppKit',' '.join('_OBJC_CLASS_$_NS'+s for s in 'Application Button Color Font OpenPanel ProgressIndicator TextField Window Workspace'.split())),
tbd('Foundation','_OBJC_CLASS_$_NSBundle _OBJC_CLASS_$_NSString _OBJC_CLASS_$_NSThread'),
tbd('CoreFoundation','___CFConstantStringClassReference'),
tbd('AVFoundation','_OBJC_CLASS_$_AVCaptureDevice'),
tbd('CoreAudio','_AudioObjectGetPropertyData _AudioObjectSetPropertyData'),
tbd('AudioToolbox',' '.join('_AudioQueue'+s for s in 'AllocateBuffer Dispose EnqueueBuffer NewInput NewOutput SetProperty Start Stop'.split()))]
for cpu in ('aarch64','x86_64'):
 cc=[zig,'cc','-target',cpu+'-macos.11.0','-O2','-g0']
 run(*cc,'-DCROSS','-fblocks','-c','src/mac/Main.m','-o',b/'ui.o')
 run(*cc,'-c','src/common/response.c','-o',b/'dsp.o')
 run(*cc,b/'ui.o',b/'dsp.o','-Wl,-headerpad,0x800','-L'+str(b),*links,'-o',b/cpu)
app=b/'SweepLab.app';contents=app/'Contents';dest=contents/'MacOS/SweepLab';res=contents/'Resources'
res.mkdir(exist_ok=True,parents=True);dest.parent.mkdir(exist_ok=True,parents=True)
shutil.copyfile('src/common/sweep.wav',res/'sweep.wav')
shutil.copyfile('src/mac/Info.plist',contents/'Info.plist')
if P('src/mac/SweepLab.icns').exists():shutil.copyfile('src/mac/SweepLab.icns',res/'SweepLab.icns')
run(rc,'macho-universal-create','-o',dest,b/'aarch64',b/'x86_64')
run(rc,'sign',app)
from verify_bundle import verify
verify(app)
sign=P('../outputs/Signing');sign.mkdir(exist_ok=True,parents=True)
(sign/'mac-signature.txt').write_bytes(subprocess.check_output([rc,'print-signature-info',dest]))
shutil.copyfile(contents/'_CodeSignature/CodeResources',sign/'mac-CodeResources.plist')
with zipfile.ZipFile('../outputs/SweepLab-macOS.zip','w') as z:
 for f in app.rglob('*'):
  if f.is_file():
   a=zipfile.ZipInfo.from_file(f,f.relative_to(b));a.create_system=3;a.external_attr=(0o100755 if f==dest else 0o100644)<<16
   z.writestr(a,f.read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
