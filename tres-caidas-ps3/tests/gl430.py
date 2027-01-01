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
def test(src):
 sh=gl('CreateShader',I,I)(0x8b31)
 gl('ShaderSource',None,I,I,P,P)(sh,1,c.byref(S(src.encode())),None)
 gl('CompileShader',None,I)(sh)
 b=c.create_string_buffer(4096)
 gl('GetShaderInfoLog',None,I,I,P,P)(sh,4096,None,b)
 ok=I();gl('GetShaderiv',None,I,I,P)(sh,0x8b81,c.byref(ok))
 gl('DeleteShader',None,I)(sh)
 print("OK" if ok.value else "FAIL",b.value.strip()[:500])

 return bool(ok.value)

if sys.argv[1:] == ["--probe"]:
    # Minimal driver test, independent of RPCS3 and any captured program.
    for label, expression in [
        ("int mix", "mix(a,b,sign_check)"),
        ("float operands", "ivec4(mix(vec4(a),vec4(b),sign_check))"),
        ("component selects", "ivec4(sign_check.x?b.x:a.x,sign_check.y?b.y:a.y,sign_check.z?b.z:a.z,sign_check.w?b.w:a.w)"),
    ]:
        print(label,end=" ")
        ok=test("""#version 430
        uniform ivec4 bits;
        void main(){
            ivec4 a=bits-65536,b=bits;
            bvec4 sign_check=lessThan(bits,ivec4(32768));
            gl_Position=vec4("""+expression+""");
        }""")
        if label!="int mix": assert ok
    # Test injection at shader parse time separately from actual use. Keep
    # the game and emulator unchanged. An unsupported extension may fail.
    for label,header,body in [
        ("unused selector", "", "vec4(1.)"),
        ("extension", "#extension GL_EXT_shader_integer_mix : require", "vec4(decode(bits))"),
        ("GLSL 440", "", "vec4(decode(bits))"),
        ("unsigned mix", "", "vec4(decode(bits))"),
    ]:
        version="440" if label=="GLSL 440" else "430"
        ty="uvec4" if label=="unsigned mix" else "ivec4"
        source=f"""#version {version}
        {header}
        uniform {ty} bits;
        {ty} decode({ty} value){{
            return mix(value-{ty}(65536),value,lessThan(value,{ty}(32768)));
        }}
        void main(){{gl_Position={body};}}"""
        print(label,end=" ")
        test(source)
else:
    log = Path(sys.argv[1]).read_text(encoding="utf8", errors="replace")
    end = log.rindex("// RPCS3 hash: 8CAA542CC7EE9955.vp")
    source = log[log.rindex("#version 430", 0, end):end]
    integer = "_select(bits - 65536, bits, sign_check)"
    floating = "_select(vec4(bits - 65536), vec4(bits), sign_check)"
    assert source.count(integer) == 1 and "a0.x+" in source
    # Specialize the captured descriptor, leaving the common decoder intact.
    field="attribute_desc desc = fetch_desc(location);"
    assert source.count(field)==1
    for fmt in ("FLOAT32","FLOAT16","UNORM8","SINT16","COMP32"):
        variant=source.replace(field,field+" desc.type = uint(VTX_FMT_"+fmt+");")
        print(fmt, end=" ")
        test(variant)
    print("unused decoder",end=" ")
    test(source[:source.index("void vs_main")]+"void main(){gl_Position=vec4(1.);}")
    for label, shader in [
        ("original", source),
        ("static bone indices", source.replace("a0.x+", "0+")),
        ("float mix", source.replace(integer, floating)),
        ("integer mix extension", source.replace("#version 430",
            "#version 430\n#extension GL_EXT_shader_integer_mix : enable")),
    ]:
        print(label, end=" ")
        ok=test(shader)
        if label=="float mix": assert ok
fn(l.wglMakeCurrent,I,P,P)(None,None)
fn(l.wglDeleteContext,I,P)(rc)
fn(u.ReleaseDC,I,P,P)(win,dc)
fn(u.DestroyWindow,I,P)(win)
