#include "native.h"
#include "world.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
struct District {
    Part *parts;
    unsigned count;
};
District districts[7];
bool decode(FILE *f){
    static_assert(sizeof(MVert)==12,"packed vertex");
    const unsigned expected[]={0,12774,1873,4720,4560,17984,35308};
    int map=0;
    for(auto &d:districts){
        if(fread(&d.count,4,1,f)!=1 || d.count>512)return false;
        d.parts=new Part[d.count]();
        unsigned total=0;
        for(unsigned k=0;k<d.count;k++){
            unsigned nv,nf;
            if(fread(&nv,4,1,f)!=1 || fread(&nf,4,1,f)!=1 || !nv || nv>420 || !nf || nf>140)return false;
            Mesh &m=*(d.parts[k].mesh=mesh_new());
            m.nv=nv;
            m.v=new MVert[nv];
            if(fread(m.v,sizeof(MVert),nv,f)!=nv)return false;
            unsigned faces[140][4];
            if(fread(faces,16,nf,f)!=nf)return false;
            for(unsigned j=0;j<nf;j++){
                const unsigned *t=faces[j];
                if(t[0]>=nv || t[1]>=nv || t[2]>=nv)return false;
                mesh_tri(&m,t[0],t[1],t[2],t[3]);
            }
            total+=nf;
            mesh_bound(&m);
            mat4_ident(&d.parts[k].local);
            d.parts[k].tint=0xffffff;
        }
        if(total!=expected[map])return false;
        if(map>=2)r_bake_district(d.parts,d.count,map);
        ++map;
    }
    return fgetc(f)==EOF;
}
}
bool loadScenery(){
#ifdef __PS3__
    FILE *f=fopen("/dev_hdd0/game/TCPS30001/USRDIR/scenery.bin","rb");
#else
    FILE *f=fopen("build/fixtures/scenery.bin","rb");
#endif
    if(!f)return false;

    bool ok=decode(f);
    fclose(f);
    return ok;
}
void drawScenery(int map,float time){
    if(!map)return;
    District &d=districts[map];
    Node node;
    rig_init(&node,-1,v3(0,0,0));
    if(map==1){
        node.pos.y=sinf(time*1.1f)*.12f;
        node.rot.y=sinf(time*.25f)*.006f;
    }
    rig_update(&node,1);
#if (defined(__PS3__) && !defined(RSX_COMPAT)) || defined(TEST_NATIVE)
    if(r_native() && native::rigid(*d.parts[0].mesh,node.world,0xffffff,d.parts,d.count))return;
#endif
    r_draw_parts(&node,d.parts,d.count);

}
