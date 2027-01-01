float4 main(float4 c:COLOR0,float4 pos:WPOS,float4 spec:TEXCOORD0,float4 haze:TEXCOORD1):COLOR{
    float2 hp=float2(pos.x+pos.y,pos.y-pos.x)*.7071/3;
    float d=length(frac(hp)-.5)-spec.w;
    float3 col=c.xyz+(spec.xyz-c.xyz)*(.5-.5*smoothstep(-.08,.08,d));
    col+=(haze.xyz-col)*haze.w;
    return float4(lerp(12.92*col,1.055*pow(max(col,0),1.0/2.4)-.055,step(.0031308,col)),1);
}
