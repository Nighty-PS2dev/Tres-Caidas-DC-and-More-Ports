// presentation.Yv: all dimensions in world units. Shared PPU and RSX mesh.
namespace dressing {
static void tri(V3 a,V3 b,V3 c,unsigned rgb){
    float p[3][4]; int i=0;
    for(V3 v:{a,b,c}){
        float *q=p[i++];
        if(batch){q[0]=v.x;q[1]=v.y;q[2]=v.z;q[3]=1;}
        else mat4_point(&s_vp,v.x,v.y,v.z,q,q+1,q+2,q+3);
    }
    rgb|=0xff000000u;
    if(batch)batch->triangle(p[0],p[1],p[2],rgb);
    else r_clip_triangle(p[0],p[1],p[2],rgb);
}
static void quad(V3 a,V3 b,V3 c,V3 d,unsigned col){
    tri(a,b,c,col);tri(a,c,d,col);
}
static void panel(float x,float y,float z,float w,float h,unsigned col){
    float l=x-w/2,r=x+w/2,t=y+h/2,b=y-h/2;
    quad(v3(l,t,z),v3(r,t,z),v3(r,b,z),v3(l,b,z),col);
}
static void box(float x,float y,float z,float w,float h,float d,unsigned col){
    float l=x-w/2,r=x+w/2,t=y+h/2,b=y-h/2,f=z+d/2,k=z-d/2;
    panel(x,y,f,w,h,col);
    unsigned shade=(col&0xfefefe)>>1;
    for(float a:{l,r})quad(v3(a,t,f),v3(a,t,k),v3(a,b,k),v3(a,b,f),shade);
    quad(v3(l,t,k),v3(r,t,k),v3(r,t,f),v3(l,t,f),col);
    quad(v3(l,b,k),v3(r,b,k),v3(r,b,f),v3(l,b,f),shade);
}
static void disk(float x,float y,float z,float radius,unsigned col){
    V3 center=v3(x,y,z),prev=v3(x+radius,y,z);
    const int steps=radius<.09f?10:radius<.25f?24:56;
    for(int i=1;i<=steps;i++){
        float a=i*6.2831853f/steps;
        V3 next=v3(x+radius*cosf(a),y+radius*sinf(a),z);
        tri(center,prev,next,col);prev=next;
    }
}
static void furniture(){
    const unsigned teal=0x17647a,ink=0x0a3547;
    box(-2.75f,.7f,-3.1f,3.3f,2.32f,.58f,0x0f4d62);
    box(-2.75f,1.85f,-3.08f,3.36f,.1f,.66f,teal);
    for(int i=0;i<4;i++){
        float x=-2.75f+(i-1.5f)*.8f;
        if(i==2){
            box(x,.7f,-2.8f,.7f,2.06f,.02f,ink);
            box(x-.34f,.7f,-2.43f,.05f,2.06f,.7f,teal);
            panel(x,.76f,-2.66f,.64f,1.6f,0xa42a5e);
            continue;
        }
        box(x,.7f,-2.78f,.72f,2.08f,.06f,teal);
        for(int j=0;j<4;j++)panel(x,1.38f-j*.11f,-2.735f,.46f,.035f,ink);
        box(x+.3f,.65f,-2.73f,.06f,.3f,.06f,0x8fb3b1);
    }
    box(-2.75f,.12f,-1.75f,2.7f,.11f,.5f,0x8a5b3c);
    for(int i:{-1,1})box(-2.75f+i*1.05f,-.21f,-1.75f,.1f,.58f,.42f,ink);
    box(-1.85f,.2f,-1.75f,.5f,.05f,.56f,0xe3d5b9);
    panel(-1.85f,0,-1.47f,.5f,.4f,0xe3d5b9);
    panel(-1.85f,-.1f,-1.44f,.5f,.07f,0xa42a5e);
    box(1.52f,-.04f,-2.72f,1.36f,.8f,.66f,0x5d3a35);
    box(1.52f,.38f,-2.72f,1.5f,.1f,.78f,0x8a5b3c);
    for(int i:{-1,1}){
        panel(1.52f+i*.32f,-.04f,-2.38f,.61f,.65f,0x764638);
        disk(1.52f+i*.1f,-.04f,-2.37f,.035f,0xc9962f);
    }
    // Trophy, championship belt and poster above the cabinet.
    box(1.1f,.48f,-2.72f,.32f,.12f,.22f,0x805522);
    box(1.1f,.66f,-2.72f,.09f,.32f,.09f,0xc9962f);
    quad(v3(.88f,1.04f,-2.72f),v3(1.32f,1.04f,-2.72f),
         v3(1.18f,.76f,-2.72f),v3(1.02f,.76f,-2.72f),0xc9962f);
    box(1.74f,.66f,-2.6f,.86f,.2f,.04f,0x7c2438);
    disk(1.74f,.67f,-2.55f,.21f,0xc9962f);
    disk(1.74f,.67f,-2.54f,.13f,0x8a5f1c);
    for(int i:{-1,1})panel(1.74f+i*.31f,.66f,-2.56f,.14f,.17f,0xc9962f);
    panel(1.62f,1.98f,-3.38f,1.24f,1.79f,0xb49769);
    panel(1.62f,2.53f,-3.36f,1.18f,.26f,0x422135);
    panel(1.62f,1.98f,-3.36f,1.18f,.48f,0x874034);
    box(4.15f,1.75f,-3.32f,2.3f,2,.1f,0x7d3a4a);
    panel(4.15f,1.75f,-3.26f,1.86f,1.56f,0x3d8f9c);
    for(int i:{-1,1})for(int j=0;j<3;j++)
        disk(4.15f+i*1.04f,1.15f+j*.6f,-3.22f,.085f,0xffdc99);
    for(float x:{3.45f,3.78f})
        quad(v3(x,1.06f,-3.21f),v3(x+.1f,1.06f,-3.21f),
             v3(x+.74f,2.44f,-3.21f),v3(x+.64f,2.44f,-3.21f),0x7fc0c2);
    box(4.15f,.55f,-2.98f,2.6f,.12f,.8f,0x8a5b3c);
    box(4.15f,0,-3.06f,2.4f,.95f,.6f,0x5d3a35);
}
static void flags(float time){
    const unsigned colors[]={0xb5476b,0xc79238,0x2f8f8c,0xa85436,0x5c6fae};
    for(int i=0;i<18;i++){
        float t=(i%9+.5f)/9,x=-4.6f+(i/9+t)*4.7f,y=3.17f-.8f*t*(1-t);
        float dx=.025f*sinf(time*1.1f+x),dz=.09f*sinf(time*1.5f+x*1.7f);
        float r=(t-.5f)*.045f;
        quad(v3(x-.24f,y+.25f-r,-3.1f),v3(x+.24f,y+.25f+r,-3.1f),
             v3(x+.24f+dx,y-.2f+r,-3.1f+dz),v3(x-.24f+dx,y-.2f-r,-3.1f+dz),colors[i%5]);
        for(int j=-2;j<=2;j++)panel(x+j*.084f+dx,y-.14f,-3+dz,.035f,.04f,0x164959);
    }

}
static void podium(unsigned a,unsigned b,unsigned c){
    auto ring=[](float r,float y,float t){return v3(r*sinf(t),y,r*cosf(t));};
    auto band=[&](float r,float y,float R,float Y,unsigned col,unsigned alt){
        V3 p=ring(r,y,0),q=ring(R,Y,0);
        for(int i=1;i<=56;i++){
            float t=i*6.2831853f/56;
            V3 u=ring(r,y,t),v=ring(R,Y,t);
            quad(p,u,v,q,((i*36/56)&1)?alt:col);p=u;q=v;
        }
    };
    const unsigned gold=0xffbc20;
    band(0,-.34f,1.384f,-.34f,c,c);
    band(1.384f,-.34f,1.416f,-.34f,gold,gold);
    band(1.416f,-.34f,1.46f,-.34f,a,a);
    band(1.46f,-.34f,1.46f,-.36f,a,a);
    band(1.46f,-.36f,1.48f,-.46f,a,c);
    band(1.52f,-.46f,1.54f,-.51f,gold,gold);
    band(1.48f,-.46f,1.52f,-.46f,gold,gold);
    for(int i=0;i<16;i++){
        float t=(i+.5f)*6.2831853f/16;
        V3 center=ring(1.24f,-.337f,t),prev=center;
        for(int j=0;j<=10;j++){
            V3 p=v3_add(center,ring(j%2?.042f:.105f,0,t+j*.62831853f));
            if(j)tri(center,prev,p,b);
            prev=p;
        }
    }
    // Upper turntable and light bulbs.
    band(1,-.34f,1,-.18f,a,c);
    band(1.04f,-.18f,1.04f,-.04f,a,a);
    band(1.04f,-.04f,.98f,0,0x240c28,0x240c28);
    band(.98f,0,.86f,0,b,b);
    band(.86f,0,.8f,0,c,c);
    band(.8f,0,0,0,b,b);
    V3 prev=ring(.78f,.002f,0);
    for(int i=1;i<=32;i++){
        V3 next=ring(i%2?.49f:.78f,.002f,i*.19634954f);
        tri(v3(0,.002f,0),prev,next,c);prev=next;
    }
    for(int j=0;j<24;j++){
        V3 p=ring(1.05f,-.11f,j*6.2831853f/24);
        disk(p.x,p.y,p.z,.042f,0xffde82);
    }
}
}
void r_dressing_sun(float *sun){
    const float k=(s_eye.z+3.4f)/s_eye.z;
    sun[0]=s_eye.x*(1-k);
    sun[1]=s_eye.y+(1.42f-s_eye.y)*k;
    sun[2]=1.f/(1.42f*k);
    sun[3]=1.f;
}
void r_dressing(int fighter,float time){
    using namespace dressing;
    const unsigned palette[][3]={
        {0xff4b97,0xffd3e2,0xa90f4f},
        {0x17a34f,0xd6f07a,0x0a5a33},
        {0x2a4be0,0xf6ead0,0x14237a},
        {0x8b35d9,0xfff3df,0x3f1273},
        {0xf79a14,0xfff0cf,0x7a3606},
        {0x14bdb4,0xfff6ea,0x0a5662}};
    const unsigned *p=palette[unsigned(fighter)%6];
    panel(0,6,-3.4f,40,14,0x166a71);
    panel(0,.18f,-3.39f,40,1.36f,0x0d485c);
    panel(0,1.03f,-3.38f,40,.4f,0x2c8789);
    for(int j=-12;j<=22;j++){
        float x=j*.34f;
        panel(x,.17f,-3.37f,.022f,1.34f,0x0a364d);
        quad(v3(x,.875f,-3.37f),v3(x+.16f,1.03f,-3.37f),
             v3(x,1.185f,-3.37f),v3(x-.16f,1.03f,-3.37f),0x729994);
        disk(x,1.03f,-3.36f,.046f,0xb88439);
    }
    if(!batch){
        float sun[4];r_dressing_sun(sun);
        disk(sun[0],sun[1],-3.35f,1.f/sun[2],0xf3d9a4);
    }
    for(int i=-6;i<=9;i++)for(int j=-4;j<8;j++){
        float x=i*.92f,z=j*.92f;
        quad(v3(x,-.5f,z),v3(x+.92f,-.5f,z),v3(x+.92f,-.5f,z+.92f),
             v3(x,-.5f,z+.92f),(i+j)%2?0x164959:0x10384b);
    }
    auto rug=[](float x,float w,unsigned col){
        quad(v3(x,-.495f,-1.5f),v3(x+w,-.495f,-1.5f),
             v3(x+w,-.495f,1.9f),v3(x,-.495f,1.9f),col);
    };
    rug(-1.65f,3.3f,0x742e45);
    for(int sign:{-1,1}){
        rug(sign*1.65f,sign*.14f,0x996326);rug(sign*1.79f,sign*.27f,0x15646b);
        rug(sign*2.06f,sign*.08f,0xb8a478);rug(sign*2.14f,sign*.22f,0x8b4334);
    }
    furniture();
    flags(time);
    podium(p[0],p[1],p[2]);
}
