#include "roster.h"
#include <chrono>
#include <cassert>
#include <vector>
using Clock=std::chrono::steady_clock;
int main(){
    Camera camera={v3(1.32f,1.7f,8.3f),v3(1.32f,1.07f,0),.52359878f};
    r_set_camera(&camera);
    assert(r_furniture() && r_wardrobe_texture());
    for(int pass=0;pass<2;pass++){
        std::vector<FlatVertex> vertices(32768);
        SceneBatch mesh={vertices.data(),0,unsigned(vertices.size()),0};
        auto render=[&](int ch,float t){
            mesh.count=0;
            r_room_slot(0,pass);
            if(pass)r_set_batch(&mesh);
            else compat_begin(-5);
            r_dressing(ch,t);
            r_set_batch(nullptr);
            assert(!mesh.dropped);
        };
        render(0,0);
        auto start=Clock::now();
        for(int i=0;i<120;i++)render(0,i/60.f);
        printf("%s %.2f us/frame %u vertices\n",pass?"batch":"software",
            std::chrono::duration<double,std::micro>(Clock::now()-start).count()/120,mesh.count);
        render(0,0);
        unsigned bytes=pass?mesh.count*sizeof(FlatVertex):640*480*4;
        void *data=pass?(void*)vertices.data():(void*)r_fb();
        std::vector<char> ref(bytes);
        memcpy(ref.data(),data,bytes);
        if(!pass){
            FILE *f=fopen("build/room110.bgra","wb");assert(f);
            fwrite(data,1,bytes,f);fclose(f);
        }
        render(0,1);assert(memcmp(ref.data(),data,bytes));
        render(0,0);assert(!memcmp(ref.data(),data,bytes));
        render(1,0);assert(memcmp(ref.data(),data,bytes));
        render(0,0);assert(!memcmp(ref.data(),data,bytes));
        if(pass){
            // Simulate an intervening non-room frame reusing this slot.
            r_room_slot(0,false);
            memset(data,0,bytes);
            render(0,0);assert(!memcmp(ref.data(),data,bytes));
        }else{
            std::vector<unsigned> sides(2*152*684+2,0x12345678);
            unsigned generation=r_room_wings(sides.data()+1,0);
            assert(sides.front()==0x12345678 && sides.back()==0x12345678);
            auto original=sides;
            Camera moved=camera;
            moved.eye.x+=.5f;moved.center.x+=.5f;
            r_set_camera(&moved);render(0,0);
            assert(memcmp(ref.data(),data,bytes));
            unsigned other=r_room_wings(sides.data()+1,generation);assert(other!=generation);
            r_set_camera(&camera);render(0,0);
            assert(r_room_wings(sides.data()+1,other)!=other && sides==original);
            auto begin=Clock::now();
            for(int n=0;n<40;n++){
                r_set_camera(n%2?&camera:&moved);render(0,0);
                if(n%2)assert(!memcmp(ref.data(),data,bytes));
            }
            printf("switch %.2f us/frame\n",std::chrono::duration<double,std::micro>(Clock::now()-begin).count()/40);
            assert(!memcmp(ref.data(),data,bytes));
        }
    }
}
