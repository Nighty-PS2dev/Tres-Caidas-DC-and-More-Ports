__internal float4 tex2D(sampler2D s,float2 uv);float4 main(float2 t:TEXCOORD0,uniform sampler2D tex:TEXUNIT0):COLOR{return tex2D(tex,t);}

