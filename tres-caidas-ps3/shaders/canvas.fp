float4 main(float2 t:TEXCOORD0,uniform sampler2D canvas:TEXUNIT0):COLOR{
    return tex2D(canvas,t);
}
