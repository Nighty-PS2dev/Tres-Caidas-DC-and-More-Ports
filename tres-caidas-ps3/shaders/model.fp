// geometry.qT + characters.GE. Inputs are linear, lighting is per fragment.
float4 main(float4 rgb:COLOR0,float4 pos:WPOS,float4 n:TEXCOORD0,
            float4 v:TEXCOORD1,float4 bc:TEXCOORD2,float4 mode:TEXCOORD3
#ifdef FABRIC
            ,float3 cloth:TEXCOORD4,uniform sampler2D pattern:TEXUNIT1
#endif
            ):COLOR {
    float3 N=normalize(n.xyz),V=normalize(v.xyz),L=normalize(float3(5,19,11.5));
    float3 base=rgb.rgb;
#ifdef FABRIC
    float4 ink=tex2D(pattern,cloth.xy);
    base=lerp(base,ink.rgb,ink.a*step(.5,cloth.z));
#endif
    float3 shade=base*float3(.42,.25,.44);
    float lit=smoothstep(.02,.62,max(0.0,dot(N,L)));
    float2 hp=float2(pos.x+pos.y,pos.y-pos.x)*.7071/3.0;
    float hd=length(frac(hp)-.5),hr=sqrt(max(0.0,1.0-lit))*.74;
    float3 light=lerp(shade,base,max(step(.985,lit),smoothstep(hr-.09,hr+.09,hd)));
    float3 sua=lerp(lerp(shade,base,.22),base,smoothstep(0,1,lit));
    float3 c=lerp(light,sua,.74)+base*.16*smoothstep(.35,1,N.y)*lit;
    float sp=pow(max(dot(reflect(-L,N),V),0.0),26.0);
    c=lerp(c,float3(1,.98,.92),.42*smoothstep(.35,.6,sp)*lit);
    c=lerp(c,base*.5+bc.xyz*.75,.62*(1-smoothstep(-.8,.15,N.y))*(1-smoothstep(.2,1.7,n.w)));
    float3 ghost=float3(.06848,.00518,.03955);
    c=lerp(c,ghost,mode.y);
    float fr=1-max(dot(N,V),0.0);
    float rim=smoothstep(.5,.68,fr)*smoothstep(.12,.6,abs(N.x))*smoothstep(-.75,.1,N.y);
    c=lerp(c,float3(1,.87137,.52712),rim*(.7+.25*mode.y));
#ifdef COMBAT
    c=lerp(light,ghost,mode.y);
#endif
    c=max(c,0.0);
    float3 srgb=lerp(12.92*c,1.055*pow(c,1.0/2.4)-.055,step(.0031308,c));
    return float4(srgb,1);
}
