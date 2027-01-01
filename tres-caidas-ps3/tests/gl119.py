"""Compile the logged vertex shader on Windows without starting RPCS3."""
import ctypes as c
import sys
from pathlib import Path
u,g,l=c.windll.user32,c.windll.gdi32,c.windll.opengl32
P,I,S=c.c_void_p,c.c_int,c.c_char_p
def fn(f,r,*args):
 f.restype=r;f.argtypes=args;return f
win=fn(u.CreateWindowExW,P,I,c.c_wchar_p,P,I,I,I,I,I,P,P,P,P)(0,"STATIC",None,0,0,0,10,10,None,None,None,None)
dc=fn(u.GetDC,P,P)(win)
pfd=(c.c_ubyte*40)(40,0,1,0,37,0,0,0,0,32)
fmt=fn(g.ChoosePixelFormat,I,P,P)(dc,pfd)
assert fn(g.SetPixelFormat,I,P,I,P)(dc,fmt,pfd)
rc=fn(l.wglCreateContext,P,P)(dc)
assert fn(l.wglMakeCurrent,I,P,P)(dc,rc)
print(fn(l.glGetString,S,I)(7937),l.glGetString(7938))
def gl(n,r,*args):return c.WINFUNCTYPE(r,*args)(fn(l.wglGetProcAddress,P,S)(('gl'+n).encode()))
def test(src,fragment=False):
 sh=gl('CreateShader',I,I)(0x8b30 if fragment else 0x8b31)
 gl('ShaderSource',None,I,I,P,P)(sh,1,c.byref(S(src.encode())),None)
 gl('CompileShader',None,I)(sh)
 b=c.create_string_buffer(4096)
 gl('GetShaderInfoLog',None,I,I,P,P)(sh,4096,None,b)
 ok=I();gl('GetShaderiv',None,I,I,P)(sh,0x8b81,c.byref(ok))
 gl('DeleteShader',None,I)(sh)
 print("OK" if ok.value else "FAIL",b.value.strip()[:500])

 return bool(ok.value)

# Offline diagnostic. Neither executable nor emulator files are written.
import re
log=Path(sys.argv[1]).read_text(encoding="utf8")
assert "20820-cf7c9806" in log
for part in log.split("source: #version ")[1:]:
    shader="#version "+part.split("·")[0].strip()
    key=re.search(r"RPCS3 hash: (\w+\.[vf]p)",shader)[1]
    fragment=key.endswith(".fp")
    print(key,"captured",end=" ")
    test(shader,fragment)
    if not fragment:
        expr="_select(bits - 65536, bits, sign_check)"
        assert shader.count(expr)==1
        print("float mix",end=" ")
        assert test(shader.replace(expr,"ivec4(mix(vec4(bits - 65536), vec4(bits), sign_check))"))
    elif "TEX2D(0," in shader:
        print("unit 1",end=" ")
        assert test(shader.replace("tex0","tex1").replace("TEX2D(0,","TEX2D(1,"),True)
    else:
        print("register alias",end=" ")
        assert test(re.sub(r"\br8\b","temp8",shader),True)
fn(l.wglMakeCurrent,I,P,P)(None,None)
fn(l.wglDeleteContext,I,P)(rc)
fn(u.ReleaseDC,I,P,P)(win,dc)
fn(u.DestroyWindow,I,P)(win)
