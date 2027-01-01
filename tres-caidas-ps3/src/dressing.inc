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
static void disk(float x,float y,float z,float radius,unsigned col){
    V3 center=v3(x,y,z),prev=v3(x+radius,y,z);
    const int steps=radius<.09f?10:radius<.25f?24:56;
    for(int i=1;i<=steps;i++){
        float a=i*6.2831853f/steps;
        V3 next=v3(x+radius*cosf(a),y+radius*sinf(a),z);
        tri(center,prev,next,col);prev=next;
    }
}
}
const FlatVertex *r_furniture(){
    using namespace vestdata;
    static FlatVertex data[vertices];
    static bool ready=false;
    if(ready)return data;
    FILE *file=vestdata::open();
    if(!file)return nullptr;
    struct Item {float x,y,z;unsigned color;};
    static_assert(sizeof(Item)==16,"vest.bin stride");
    Item row[96];
    for(unsigned i=0;i<vertices;i+=96){
        if(fread(row,sizeof(Item),96,file)!=96){fclose(file);return nullptr;}
        for(int j=0;j<96;j++){
            const Item &p=row[j];
            unsigned c=p.color;
            data[i+j]={p.x,p.y,p.z,1,((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,1};
        }
    }
    fclose(file);
    ready=true;
    return data;
}
const unsigned *r_wardrobe_texture(){
    using namespace vestdata;
    static unsigned pixels[atlasBytes/4];
    static bool ready=false;
    if(ready)return pixels;
    FILE *file=vestdata::open();
    if(!file)return nullptr;
    ready=!fseek(file,atlasOffset,SEEK_SET)&&fread(pixels,1,atlasBytes,file)==atlasBytes;
    fclose(file);
    return ready?pixels:nullptr;
}
namespace dressing {
static void furniture(){
    if(batch)return; // Immutable mesh is resident in RSX local memory.
    const FlatVertex *v=r_furniture();
    if(!v)return;
    for(unsigned i=0;i<vestdata::vertices;i+=3,v+=3){
        unsigned color=(unsigned(v->r*255+.5f)<<16)|(unsigned(v->g*255+.5f)<<8)|unsigned(v->b*255+.5f);
        tri(v3(v[0].x,v[0].y,v[0].z),v3(v[1].x,v[1].y,v[1].z),v3(v[2].x,v[2].y,v[2].z),color);
    }
}
static void printQuad(const V3 *v,int x,int y,int w,int h,int kind,unsigned tint){
    const int order[]={0,1,2,0,2,3};
    float uv[4][2];
    for(int i=0;i<4;i++){
        uv[i][0]=x+.5f+((i==1||i==2)?w-1:0);
        uv[i][1]=y+.5f+(i>=2?h-1:0);
    }
    if(batch){
        if(batch->count+6>batch->capacity){batch->dropped+=2;return;}
        for(int i:order)batch->data[batch->count++]={v[i].x,v[i].y,v[i].z,1,uv[i][0]/512,uv[i][1]/864,kind/5.f,0};
        return;
    }
    const unsigned *tex=r_wardrobe_texture();
    if(!tex)return;
    float sx[4],sy[4],z[4];
    for(int i=0;i<4;i++){
        float p[4];
        mat4_point(&s_vp,v[i].x,v[i].y,v[i].z,p,p+1,p+2,p+3);
        if(p[3]<=.05f)return;
        sx[i]=320+320*p[0]/p[3];sy[i]=240-240*p[1]/p[3];z[i]=64/p[3];
    }
    for(int k:{0,3}){
        int a=order[k],b=order[k+1],c=order[k+2];
        float dx=sx[b]-sx[a],dy=sy[b]-sy[a],ex=sx[c]-sx[a],ey=sy[c]-sy[a];
        float det=dx*ey-dy*ex;
        if(fabsf(det)<.0001f)continue;
        int right=std::min(640,1+int(std::max({sx[a],sx[b],sx[c]})));
        int bottom=std::min(480,1+int(std::max({sy[a],sy[b],sy[c]})));
        for(int j=std::max(0,int(std::min({sy[a],sy[b],sy[c]})));j<bottom;j++)
        for(int i=std::max(0,int(std::min({sx[a],sx[b],sx[c]})));i<right;i++){
            float u=i+.5f-sx[a],t=j+.5f-sy[a];
            float B=(u*ey-t*ex)/det,C=(t*dx-u*dy)/det,A=1-B-C;
            if(std::min({A,B,C})<0)continue;
            A*=z[a];B*=z[b];C*=z[c];
            float depth=A+B+C;
            int pixel=j*640+i;
            if(depth<=zbuf[pixel])continue;
            auto sample=[&](int d){return int((uv[a][d]*A+uv[b][d]*B+uv[c][d]*C)/depth);};
            unsigned p=tex[512*sample(1)+sample(0)];
            if(p>>31){
                unsigned rgb=0xff000000;
                for(int shift:{0,8,16})rgb|=(((p>>shift)&255)*((tint>>shift)&255)/255)<<shift;
                fb[pixel]=rgb;zbuf[pixel]=depth;
            }
        }
    }
}
static void posterPrint(){
    V3 poster[4];
    for(int i=0;i<4;i++){
        float x=(i==1||i==2)?.62f:-.62f,y=i>=2?-.895f:.895f;
        poster[i]=v3(1.62f+x*cosf(.025f)+y*sinf(.025f),1.98f+y*cosf(.025f)-x*sinf(.025f),-3.38f);
    }
    printQuad(poster,0,0,512,736,0,0xa9b4bd);
}
static void flags(float time){
    const unsigned colors[]={0xb5476b,0xc79238,0x2f8f8c,0xa85436,0x5c6fae};
    for(int i=0;i<18;i++){
        float t=(i%9+.5f)/9,angle=(t-.5f)*.18f;
        V3 points[4];
        for(int j=0;j<4;j++){
            float u=(j==1||j==2)?.25f:-.25f,v=j>=2?-.25f:.25f;
            float x=-4.6f+(i/9+t)*4.7f+u*cosf(angle)-v*sinf(angle);
            float y=3.17f-.8f*t*(1-t)+v*cosf(angle)+u*sinf(angle);
            float bj=j>=2?1.f:0.f;
            points[j]=v3(x+bj*.025f*sinf(time*1.1f+x),y,-3.1f+bj*.09f*sinf(time*1.5f+x*1.7f));
        }
        printQuad(points,128*(i%3),736,128,128,1+i%5,colors[i%5]);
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
    // presentation.Yv mixes palette colours in linear light.
    auto mixLinear=[](unsigned x,unsigned y,float gain,float weight){
        unsigned out=0;
        for(int shift:{0,8,16}){
            auto linear=[&](unsigned c){
                float v=((c>>shift)&255)/255.f;
                return v<=.04045f?v/12.92f:powf((v+.055f)/1.055f,2.4f);
            };
            float v=linear(x)*gain*(1-weight)+linear(y)*weight;
            float s=v<=.0031308f?v*12.92f:1.055f*powf(v,1/2.4f)-.055f;
            out|=unsigned(255*s+.5f)<<shift;
        }
        return out;
    };
    const unsigned gold=0xffc216,top=mixLinear(c,a,1,.35f);
    band(0,-.34f,1.384f,-.34f,top,top);
    band(1.384f,-.34f,1.416f,-.34f,gold,gold);
    band(1.416f,-.34f,1.46f,-.34f,top,top);
    band(1.46f,-.34f,1.46f,-.36f,a,a);
    band(1.46f,-.36f,1.48f,-.46f,mixLinear(c,a,.8f,0),mixLinear(c,a,.8f,.75f));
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
        // Mount the rings on the cylinder, not parallel to the back wall.
        float t=j*6.2831853f/24;
        V3 axis=v3(cosf(t),0,-sinf(t));
        auto lens=[&](float radius,float offset,unsigned color){
            V3 center=ring(offset,-.11f,t);
            V3 prev=v3_add(center,v3_scale(axis,radius));
            for(int i=1;i<=12;i++){
                float angle=i*.523598776f;
                V3 next=v3_add(center,v3_scale(axis,radius*cosf(angle)));
                next.y+=radius*sinf(angle);
                tri(center,prev,next,color);
                prev=next;
            }
        };
        lens(.054f,1.043f,0x40172b);
        lens(.044f,1.047f,0xffbb45);
        lens(.032f,1.051f,0xfff4c4);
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
namespace dressing {
struct Slot { FlatVertex *data; unsigned end; int key; };
static Slot slots[2]={};
static int retained=-1;
struct alignas(128) RoomImage {
    unsigned background[640*480];
    float depth[640*480];
    unsigned wings[2*684*152];
    Mat4 camera;
    int palette;
    bool valid;
};
static RoomImage rooms[2];
static int current;
static unsigned generation;
static void staticRoom(int fighter){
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
    if(!batch){
    auto rug=[](float x,float w,unsigned col){
        quad(v3(x,-.495f,-1.5f),v3(x+w,-.495f,-1.5f),
             v3(x+w,-.495f,1.9f),v3(x,-.495f,1.9f),col);
    };
    rug(-1.65f,3.3f,0x742e45);
    for(int sign:{-1,1}){
        rug(sign*1.65f,sign*.14f,0x996326);rug(sign*1.79f,sign*.27f,0x15646b);
        rug(sign*2.06f,sign*.08f,0xb8a478);rug(sign*2.14f,sign*.22f,0x8b4334);
    }
    }
    furniture();
    posterPrint();
    podium(p[0],p[1],p[2]);
    if(!batch){
        // The diagonal halftone is baked only on cache misses.
        for(int y=0;y<480;y+=2)
            for(int x=(y&2);x<640;x+=4){
                unsigned &pixel=fb[y*640+x];
                if(pixel)pixel=blend_pixel(pixel,0xff000000,36);
            }
    }
}
}
void r_room_slot(int index,bool room){
    dressing::retained=room?index:-1;
    if(!room)dressing::slots[index]={};
}
void r_dressing(int fighter,float time){
    using namespace dressing;
    // Software stores both colour and reciprocal depth so moving paper and
    // the doll still occlude correctly. RSX keeps world vertices per flip.
    // Keep the cover and shelf independently. Check both keys before
    // evicting the least recently used frustum, including its Z and wings.
    if(!batch){
        for(int n=0;n<2;n++){
            int i=current^n;
            const RoomImage &image=rooms[i];
            if(!image.valid || image.palette!=fighter ||
               memcmp(&image.camera,&s_vp,sizeof(Mat4)))continue;
            if(current!=i){current=i;++generation;}
            memcpy(fb,image.background,sizeof(image.background));
            memcpy(zbuf,image.depth,sizeof(image.depth));
            flags(time);
            return;
        }
        current^=1;
        rooms[current].valid=false;
    }
    RoomImage &image=rooms[current];
    auto &background=image.background;
    auto &depth=image.depth;
    auto &wings=image.wings;
    Slot *slot=nullptr;
    if(batch && !batch->count && retained>=0){
        slot=&slots[retained];
        if(slot->data==batch->data && slot->key==fighter && slot->end<=batch->capacity){
            batch->count=slot->end;
            flags(time);
            return;
        }
    }else if(!batch){
        memset(fb,0,sizeof(background));
        memset(zbuf,0,sizeof(depth));
    }
    if(!batch){
        // Project the same static room through two shifted frusta. Only
        // keep the 152 extra output columns on each side of the safe HUD.
        for(int side=0;side<2;side++){
            Mat4 saved=s_vp;
            for(int i=0;i<4;i++)s_vp.m[i]+=(side?-1.f:1.f)*s_vp.m[12+i];
            staticRoom(fighter);
            flags(0);
            s_vp=saved;
            for(int y=0;y<684;y++){
                int sy=(2*y+1)*480/1368;
                for(int x=0;x<152;x++){
                    int sx=320+(side?0:-107)+(2*x+1)*640/1824;
                    unsigned c=fb[sy*640+sx];
                    if(sy<46)c=0xff1d0b1f;
                    wings[(side*684+y)*152+x]=c?c:0xff166a71;
                }
            }
            memset(fb,0,sizeof(background));
            memset(zbuf,0,sizeof(depth));
        }
        ++generation;
    }
    staticRoom(fighter);
    if(slot && !batch->dropped)*slot={batch->data,batch->count,fighter};
    if(!batch && r_furniture() && r_wardrobe_texture()){
        image.camera=s_vp;
        image.palette=fighter;
        image.valid=true;
        memcpy(background,fb,sizeof(background));
        memcpy(depth,zbuf,sizeof(depth));
    }
    flags(time);
}
unsigned r_room_wings(unsigned *dst,unsigned previous){
    auto &wings=dressing::rooms[dressing::current].wings;
    if(previous!=dressing::generation)memcpy(dst,wings,sizeof(wings));
    return dressing::generation;
}
