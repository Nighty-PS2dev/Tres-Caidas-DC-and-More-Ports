"""Minimal OpenGL controls. No emulator process or emulator files."""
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


vertex="""#version 430
layout(location=0) in ivec4 a;
vec4 decode(ivec4 bits){
    bvec4 sign_check=lessThan(bits,ivec4(32768));
    return mix(bits - 65536, bits, sign_check);
}
void main(){gl_Position=decode(a);}
"""
fragment="""#version 430
#define UNIT(i) tex##i
uniform sampler2D tex0;
out vec4 color;
void main(){color=texture(UNIT(0), vec2(0.5));}
"""
for name,code,fp in [
    ("integer",vertex,False),
    ("float",vertex.replace("bits - 65536, bits","vec4(bits - 65536), vec4(bits)"),False),
    ("tex0",fragment,True),
    ("tex1",fragment.replace("tex0","tex1").replace("UNIT(0)","UNIT(1)"),True),
    ("r8","#version 430\nout vec4 c;void main(){vec4 r8=vec4(1.);c=r8;}",True),
    ("temp8","#version 430\nout vec4 c;void main(){vec4 temp8=vec4(1.);c=temp8;}",True)]:
    print(name,end=" ")
    test(code,fp)
fn(l.wglMakeCurrent,I,P,P)(None,None)
fn(l.wglDeleteContext,I,P)(rc)
fn(u.ReleaseDC,I,P,P)(win,dc)
fn(u.DestroyWindow,I,P)(win)
