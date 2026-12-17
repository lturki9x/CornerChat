import io,struct as s
from pathlib import Path
from PIL import Image,ImageOps
def align(n,a):return (n+a-1)//a*a
def embed(file):
 image=ImageOps.pad(Image.open('icon-source.png').convert('RGBA'),(512,512),color=(0,0,0,0))
 entries={}; sizes=(16,20,24,32,40,48,64,128,256); group=s.pack('<HHH',0,1,len(sizes))
 for i,n in enumerate(sizes,1):
  buf=io.BytesIO();image.resize((n,n),Image.Resampling.LANCZOS).save(buf,'PNG')
  data=buf.getvalue();entries[i]={0:data}
  group+=s.pack('<BBBBHHIH',n%256,n%256,0,0,1,32,len(data),i)
 pe=bytearray(Path(file).read_bytes());o=s.unpack_from('<I',pe,60)[0]+24
 section=o+240;num=s.unpack_from('<H',pe,o-18)[0];prev=section+40*(num-1)
 size,addr=s.unpack_from('<II',pe,prev+8);base=align(addr+size,4096)
 blob=bytearray()
 def directory(children):
  start=len(blob);blob.extend(s.pack('<IIHHHH',0,0,0,0,0,len(children))+bytes(8*len(children)))
  for j,(id,child) in enumerate(children.items()):
   if isinstance(child,dict):target=0x80000000|directory(child)
   else:
    target=len(blob);blob.extend(s.pack('<IIII',base+target+16,len(child),0,0)+child)
    blob.extend(bytes(-len(blob)%4))
   s.pack_into('<II',blob,start+16+j*8,id,target)
  return start
 directory({3:entries,14:{101:{0:group}}})
 raw=len(pe);padded=align(len(blob),512);pe.extend(blob+bytes(padded-len(blob)))
 s.pack_into('<8sIIIIIIHHI',pe,section+num*40,b'.rsrc',len(blob),base,padded,raw,0,0,0,0,0x40000040)
 s.pack_into('<H',pe,o-18,num+1);s.pack_into('<I',pe,o+56,align(base+len(blob),4096))
 s.pack_into('<I',pe,o+8,s.unpack_from('<I',pe,o+8)[0]+padded);s.pack_into('<II',pe,o+128,base,len(blob))
 Path(file).write_bytes(pe)
