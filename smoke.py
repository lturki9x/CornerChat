import ctypes as C,struct as S,mmap as M
from pathlib import Path
p=Path('CornerChat.exe').read_bytes()
u=lambda f,at:S.unpack_from('<'+f,p,at)[0]
pe=u('I',60);o=pe+24;sections=o+u('H',pe+20)
ram=M.mmap(-1,u('I',o+56),prot=M.PROT_READ|M.PROT_WRITE|M.PROT_EXEC);base=C.addressof(C.c_char.from_buffer(ram))
for i in range(u('H',pe+6)):
 n=sections+40*i;v=u('I',n+12);sz=u('I',n+16);off=u('I',n+20);ram[v:v+sz]=p[off:off+sz]
lib=C.CDLL('./harness.so');lib.resolve.restype=C.c_void_p;lib.resolve.argtypes=[C.c_char_p];lib.run.argtypes=[C.c_void_p]
offset=u('I',o+120)
while True:
 lookup,_,_,dll,iat=S.unpack_from('<5I',ram,offset)
 if not lookup:break
 while (sym:=S.unpack_from('<Q',ram,lookup)[0]):
  name=ram[sym+2:ram.find(b'\0',sym+2)];assert not name.startswith(b'_')
  S.pack_into('<Q',ram,iat,lib.resolve(name));lookup+=8;iat+=8
 offset+=20
lib.run(base+u('I',o+16))
