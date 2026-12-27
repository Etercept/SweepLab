from pathlib import Path as P
import zipfile,sys,hashlib,shutil,struct,subprocess
from datetime import datetime
sys.path.insert(0,'src/mac')
from verify_bundle import verify
o=P('../outputs')
apk=o/'SweepLab-Android.apk';mac=o/'SweepLab-macOS.zip'
with zipfile.ZipFile(apk) as a,zipfile.ZipFile(mac) as m:
 assert a.testzip()==m.testzip()==None
 print(m.namelist())
 assert m.getinfo('SweepLab.app/Contents/MacOS/SweepLab').external_attr>>16==0o100755
 wav=a.read('assets/sweep.wav')
 assert wav==m.read('SweepLab.app/Contents/Resources/sweep.wav')==P('src/common/sweep.wav').read_bytes()
 print('shared WAV',len(wav),hashlib.sha256(wav).hexdigest())
 m.extractall('build/unpack')
 verify(P('build/unpack/SweepLab.app'))
 for abi in ('arm64-v8a','x86_64'):
  data=a.read('lib/'+abi+'/libresponse.so')
  assert b'Java_org_sweeplab_meter_Main_analyze' in data and b'repeats.csv' in data
  print('JNI',abi,len(data))
  p=struct.unpack_from('<Q',data,32)[0]
  for j in range(struct.unpack_from('<H',data,56)[0]):
   if struct.unpack_from('<I',data,p)[0]==1:assert struct.unpack_from('<Q',data,p+48)[0]>=16384
   p+=56
assert 'PASS' in P('build/bench.txt').read_text()
with zipfile.ZipFile(o/'SweepLab-source.zip','w',zipfile.ZIP_DEFLATED) as z:
 for f in P('src').rglob('*'):
  if f.is_file() and '__pycache__' not in f.parts:z.write(f)
 z.write(o/'使用说明.md','src/使用说明.md');z.write('build/bench.txt','src/tests/bench.txt')
with zipfile.ZipFile(o/'SweepLab-source.zip') as z:
 assert z.testzip() is None
 print(z.namelist())
 assert not any('password' in n or '.p12' in n for n in z.namelist())
for f in [o/'Signing/apk-verify.txt',o/'Signing/mac-signature.txt']:
 f.write_bytes(f.read_bytes().replace(b'\r\r\n',b'\n'))
(o/'SHA256SUMS.txt').write_text(''.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+str(f.relative_to(o).as_posix())+'\n' for f in sorted(o.rglob('*')) if f.is_file() and f.suffix not in ('.p12',) and f.name not in ('Android-key-password.txt','SHA256SUMS.txt')))
