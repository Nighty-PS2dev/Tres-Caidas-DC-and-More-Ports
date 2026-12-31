// presentation.Yv. The mesh carries the palette, tile and trim colours.
// Screen-space half-tone and light falloff remain continuous across faces.
float4 main(float4 c:COLOR0, float4 pos:WPOS, float4 q:TEXCOORD0, float2 halo:TEXCOORD1):COLOR {
    float2 p=float2(pos.x+pos.y,pos.x-pos.y)*0.147314;
    float2 h=frac(p)-0.5;
    float dt=length(h);
    float3 pc=c.rgb;
    float3 luz=float3(0.953,0.851,0.643);
    float d=length(halo);
    float r=length(q.xz);
    float wall=1.0-step(-3.345,q.z);
    float floorMask=1.0-step(-0.49,q.y);
    float3 mural=pc*lerp(1.0,0.74,smoothstep(1.2,3.2,d));
    mural=lerp(mural,luz,0.3*smoothstep(0.0,0.1,(1.32-d)*1.9-dt));
    mural=lerp(mural,luz,1.0-smoothstep(0.997,1.003,d));
    pc=lerp(pc,mural,wall);
    float3 ground=(pc+luz*0.05*(1.0-smoothstep(1.6,3.0,r)))*lerp(0.3,1.0,smoothstep(1.4,2.0,r));
    pc=lerp(pc,ground,floorMask);
    float podium=(1.0-step(1.46,r))*(1.0-step(0.004,abs(q.y+0.34)));
    pc*=lerp(1.0,lerp(0.45,1.0,smoothstep(1.02,1.16,r)),podium);
    float dots=1.0-smoothstep(0.10,0.19,dt);
    return float4(pc*(1.0-0.16*dots),1.0);
}
