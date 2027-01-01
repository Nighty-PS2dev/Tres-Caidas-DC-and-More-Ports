// presentation.Yv. The mesh carries the palette, tile and trim colours.
// Screen-space half-tone and light falloff remain continuous across faces.
float4 main(float4 c:COLOR0, float4 pos:WPOS, float4 q:TEXCOORD0, float2 halo:TEXCOORD1,uniform sampler2D atlas:TEXUNIT1):COLOR {
    if(c.a<.5){
        float4 image=tex2D(atlas,c.xy);
        clip(image.a-.5);
        float3 tint=c.b<.1?float3(169,180,189):c.b<.3?float3(181,71,107):
                    c.b<.5?float3(199,146,56):c.b<.7?float3(47,143,140):
                    c.b<.9?float3(168,84,54):float3(92,111,174);
        return float4(image.rgb*tint/255,1);
    }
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
    // presentation.Yv: woven stripes and the fringe of the rug.
    if(floorMask>.5 && abs(q.x)<2.5 && q.z>-1.5 && q.z<1.9){
        float ax=abs(q.x),x=ax+.05*abs(frac(q.z*3)-.5)*step(.5,frac(ax*1.6));
        float w=max(abs(ddx(ax))+abs(ddy(ax)),.0001);
        float3 t=float3(.3,.03,.08);
        t=lerp(t,float3(.42,.2,.03),1-smoothstep(-w,w,abs(x-1.72)-.07));
        t=lerp(t,float3(.02,.2,.22),1-smoothstep(-w,w,abs(x-1.93)-.1));
        t=lerp(t,float3(.5,.43,.3),1-smoothstep(-w,w,abs(x-2.1)-.025));
        t=lerp(t,float3(.33,.09,.03),1-smoothstep(-w,w,abs(x-2.24)-.07));
        if(ax>2.36)t=lerp(pc*pc,float3(.42,.36,.25),smoothstep(-.1,.1,abs(frac(q.z*13)-.5)-.2));
        pc=1.055*pow(t*.5,1.0/2.4)-.055;
    }
    float3 ground=(pc+luz*0.05*(1.0-smoothstep(1.6,3.0,r)))*lerp(0.3,1.0,smoothstep(1.4,2.0,r));
    pc=lerp(pc,ground,floorMask);
    float podium=(1.0-step(1.46,r))*(1.0-step(0.004,abs(q.y+0.34)));
    pc*=lerp(1.0,lerp(0.45,1.0,smoothstep(1.02,1.16,r)),podium);
    float dots=1.0-smoothstep(0.10,0.19,dt);
    return float4(pc*(1.0-0.16*dots),1.0);
}
