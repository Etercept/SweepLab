"""Check local ad-hoc bundle coverage without a Developer ID identity."""
from pathlib import Path
import struct,hashlib,plistlib,sys
def verify(bundle):
 c=Path(bundle)/'Contents'
 exe=(c/'MacOS/SweepLab').read_bytes()
 resources=(c/'_CodeSignature/CodeResources').read_bytes()
 info=(c/'Info.plist').read_bytes()
 def digest(b):return hashlib.sha256(b).digest()
 for rel,item in plistlib.loads(resources)['files2'].items():
  assert digest((c/rel).read_bytes())==item['hash2'],rel
  print('OK resource',rel)
 assert struct.unpack_from('>II',exe)==(0xcafebabe,2)
 types=set()
 for i in range(2):
  cpu,sub,start,size,align=struct.unpack_from('>5I',exe,8+20*i)
  assert start%(1<<align)==0
  b=exe[start:start+size];types.add(cpu)
  assert struct.unpack_from('<II',b)==(0xfeedfacf,cpu)
  p=32;offset=0
  for j in range(struct.unpack_from('<I',b,16)[0]):
   t,n=struct.unpack_from('<II',b,p)
   if t==0x1d:offset,length=struct.unpack_from('<II',b,p+8)
   p+=n
  assert offset and offset+length==len(b)
  sig=b[offset:];magic,total,count=struct.unpack_from('>III',sig)
  assert magic==0xfade0cc0 and total<=length
  blobs={}
  for j in range(count):
   slot,at=struct.unpack_from('>II',sig,12+j*8)
   blobs[slot]=sig[at:at+struct.unpack_from('>I',sig,at+4)[0]]
  d=blobs[0]
  magic,size,version,flags,table,idAt,special,pages,limit,hsize,htype,platform,logpage=struct.unpack_from('>9I4B',d)
  assert magic==0xfade0c02 and flags&2 and htype==2 and hsize==32 and limit==offset
  assert d[idAt:].split(b'\0')[0].decode()==plistlib.loads(info)['CFBundleIdentifier']
  assert special>=3
  for j,x in enumerate((info,blobs[2],resources),1):
   assert d[table-32*j:table-32*j+32]==digest(x)
  step=1<<logpage
  assert (limit+step-1)//step==pages
  for j in range(pages):
   assert d[table+32*j:table+32*j+32]==digest(b[step*j:min(limit,step*(j+1))]),(i,j)
  print('OK',hex(cpu),'ad-hoc SHA256 code pages',pages,'+ Info.plist + requirements + resources')
 assert types=={0x100000c,0x1000007}
if __name__=='__main__':verify(sys.argv[1])
