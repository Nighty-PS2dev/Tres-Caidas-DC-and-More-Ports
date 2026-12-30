__internal float4 tex2D(sampler2D s,float2 uv);
float4 main(float4 c:COLOR0,float3 pattern:TEXCOORD0,uniform sampler2D fabric:TEXUNIT0):COLOR {
    float4 p=tex2D(fabric,pattern.xy);
    return float4(c.rgb + (p.rgb-c.rgb)*(pattern.z*p.a),1);
}
