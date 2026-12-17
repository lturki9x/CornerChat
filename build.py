from pathlib import Path
import subprocess as sp,struct as st
import json, os
os.chdir(Path(__file__).resolve().parent)
reader = Path("reader.js").read_text(encoding="utf-8")
Path("reader.inc").write_text("static const W readerJS[]=\n" + "\n".join("L"+json.dumps(line) for line in reader.splitlines(True)) + ";\n")
def run(*args): sp.run(args,check=True)
# Soft two-note chime for alerts (generated, no outside sound files).
import math, wave, struct as _st
if not Path("chime.wav").exists():
 rate=22050;samples=[]
 for i in range(int(rate*0.55)):
  t=i/rate;v=0.0
  for start,freq in ((0.0,880.0),(0.11,1318.5)):
   if t>=start:
    u=t-start;v+=math.sin(2*math.pi*freq*u)*math.exp(-u*7.0)*min(1.0,u*400)*0.32
  samples.append(int(max(-1,min(1,v))*32767))
 with wave.open("chime.wav","wb") as w:
  w.setnchannels(1);w.setsampwidth(2);w.setframerate(rate);w.writeframes(b''.join(_st.pack('<h',x) for x in samples))
def out(*args): return sp.check_output(args,text=True)
def align(n,a):return (n+a-1)//a*a
run('gcc','-c','-O2','-mabi=ms','-fshort-wchar','-ffreestanding','-fno-builtin','-mno-red-zone','-fPIC','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-tree-slp-vectorize','-fno-jump-tables','-fno-tree-switch-conversion','app.c','-o','app.o')
imports=[line.split()[-1] for line in out('nm','-u','app.o').splitlines() if not line.split()[-1].startswith('inter_')]
kernel='MoveFileExW DeleteFileW CreateProcessW CreateFileW WriteFile GetPrivateProfileStringW AcquireSRWLockExclusive CloseHandle CreateThread ExitProcess GetModuleHandleW GetProcessHeap GetTickCount HeapAlloc HeapFree FindFirstFileW FindNextFileW FindClose LoadLibraryExW GetProcAddress SetEnvironmentVariableW WideCharToMultiByte GetModuleFileNameW GetPrivateProfileIntW WritePrivateProfileStringW MultiByteToWideChar ReleaseSRWLockExclusive Sleep'.split()
gdi='StretchDIBits CreatePen RoundRect SetBkColor DeleteObject GdiFlush CreateDIBSection AddFontMemResourceEx CreateCompatibleDC CreateFontW CreateSolidBrush SelectObject SetBkMode SetTextColor'.split()
user=set('GetForegroundWindow SetForegroundWindow RedrawWindow GetKeyState RegisterHotKey UnregisterHotKey SetCapture SetFocus IsDialogMessageW ReleaseCapture DestroyWindow EnableWindow LoadImageW DrawIconEx GetSystemMetrics BeginPaint CreateWindowExW DefWindowProcW DispatchMessageW DrawTextW EndPaint FillRect GetClientRect GetMessageW GetMonitorInfoW GetWindowRect GetWindowTextW InvalidateRect LoadCursorW MonitorFromWindow PostMessageW PostQuitMessage RegisterClassW SendMessageW SetProcessDPIAware SetTimer SetWindowLongW SetWindowPos SetWindowTextW ShowWindow SystemParametersInfoW TranslateMessage UpdateLayeredWindow GetDlgCtrlID DrawFocusRect'.split())
groups={}
for f in imports:
 dll='DWMAPI' if f=='DwmSetWindowAttribute' else 'UXTHEME' if f=='SetWindowTheme' else 'OLE32' if f in ('CoInitializeEx','CoCreateInstance') else 'WINMM' if f=='PlaySoundW' else 'SHELL32' if f=='SHGetFolderPathW' else 'COMDLG32' if f=='ChooseColorW' else 'KERNEL32' if f in kernel else 'GDI32' if f in gdi else 'WINHTTP' if f.startswith('WinHttp') else 'USER32' if f in user else None
 if not dll: raise ValueError('Unknown Windows import: '+f)
 groups.setdefault(dll,[]).append(f)
asm=['.section .rodata','.global inter_chime','inter_chime: .incbin "chime.wav"',' .global inter_start,inter_end','inter_start: .incbin "chatfont.ttf"','inter_end:', '.asciz "Copyright 2009 The Cairo Project Authors. SIL Open Font License 1.1. Static Regular instance for CornerChat."','.incbin "assets/Cairo-OFL.txt"','.text']
for f in imports: asm += [f'.globl {f}',f'{f}: jmp *slot_{f}(%rip)']
asm+=['.section .imports,"aw"', '.globl imports_start, imports_end','imports_start:']
for d in groups:asm += [f'.long lookup_{d},0,0,dll_{d},iat_{d}']
asm+=['.zero 20','imports_end:']
for d,fs in groups.items():
 asm += ['.balign 8',f'lookup_{d}:']+[f'.quad hint_{f}' for f in fs]+['.quad 0',f'iat_{d}:']+[f'slot_{f}: .quad hint_{f}' for f in fs]+['.quad 0',f'dll_{d}: .asciz "{d}.dll"']
 for f in fs:asm+=['.balign 2',f'hint_{f}: .short 0',f'.asciz "{f}"']
Path('imports.s').write_text('\n'.join(asm)+'\n')
run('as','-o','imports.o','imports.s')
Path('layout.ld').write_text('SECTIONS { . = 0x1000; .text : { *(.text*) } . = ALIGN(0x1000); .rdata : { *(.rodata*) } . = ALIGN(0x1000); .idata : { *(.imports) } . = ALIGN(0x1000); .data : { *(.data*) *(.bss*) *(COMMON) BYTE(0); } /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) } }')
run('ld','-T','layout.ld','app.o','imports.o','-o','linked')
symbols={x[2]:int(x[0],16) for l in out('nm','linked').splitlines() if len(x:=l.split())==3}
assert not out('nm','-u','linked').strip()
sec=[];pos=1024
for name,flags in [('.text',0x60000020),('.rdata',0x40000040),('.idata',0xc0000040),('.data',0xc0000040)]:
 run('objcopy','--dump-section',name+'=section.bin','linked')
 b=Path('section.bin').read_bytes()
 row=next(l.split() for l in out('objdump','-h','linked').splitlines() if len(l.split())>1 and l.split()[1]==name)
 v=int(row[3],16)
 sec.append((name,b,v,pos,flags));pos+=align(len(b),512)
h=bytearray(1024);h[:2]=b'MZ';st.pack_into('<I',h,60,128);h[128:132]=b'PE\0\0'
st.pack_into('<HHIIIHH',h,132,0x8664,4,0,0,0,240,0x22)
p=152
st.pack_into('<HBBIIIIIQII',h,p,0x20b,1,0,align(len(sec[0][1]),512),pos-1024-align(len(sec[0][1]),512),0,symbols['entrypoint'],0x1000,0x140000000,4096,512)
st.pack_into('<HHHHHHIIIIHHQQQQII',h,p+40,6,2,1,0,6,2,0,align(sec[-1][2]+len(sec[-1][1]),4096),1024,0,2,0x100,1048576,65536,1048576,4096,0,16)
st.pack_into('<II',h,p+120,symbols['imports_start'],symbols['imports_end']-symbols['imports_start'])
for i,(name,b,v,raw,flags) in enumerate(sec):st.pack_into('<8sIIIIIIHHI',h,p+240+i*40,name.encode(),len(b),v,align(len(b),512),raw,0,0,0,0,flags)
Path('CornerChat.exe').write_bytes(h+b''.join(b.ljust(align(len(b),512),b'\0') for _,b,*_ in sec))

from iconresource import embed
embed("CornerChat.exe")
