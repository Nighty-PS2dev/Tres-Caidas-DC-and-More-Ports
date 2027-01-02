"""Run the PS3 state machine with scripted pad edges and a host framebuffer."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

import sys
revision=next((n for n in (114,115,116,117,118,119) if "--base"+str(n) in sys.argv),120)
src=Path("src" if revision==120 else f"build/base{revision+1}/src")
if "--base120" in sys.argv: src=Path("build/base121/src")
source = (src/"main.cpp").read_text(encoding="utf8")
if "--fixed-draw" in sys.argv and revision==120:
    # Hold the initial map constant across revisions for image comparison.
    source=source.replace("if(press&CONT_TRIANGLE)stageIndex=(stageIndex+1+rand()%6)%7;",
                          "if(press&CONT_TRIANGLE)stageIndex=rand()%7;")


def replace(start, end, body):
    global source
    i = source.index(start)
    source = source[:i] + body + source[source.index(end, i):]


replace("#include <io/pad.h>", '#include "render.h"', """
#include <cassert>
#include <chrono>
#include <cstdint>
using u32=uint32_t;
#define RSX_COMPAT
""")
source = source.replace('#include "gpu.h"', '')
source = source.replace('if(compat_prepare_fighter(', 'if(!getenv("TC_SERIAL") && compat_prepare_fighter(')
replace("    /* PS3 init */", "    int fps_frames", """
    assert(compat_init());
    bool accelerated=false,choosing=false;
    unsigned last_ms=17,fps_t0=17,layerSize=0;
""")
source = source.replace("    padData pdata[3];","").replace("    memset(pdata, 0, sizeof(pdata));","")
replace("    while (!finished)", "        /* --- input", """
    const int script[]={
        CONT_R1,CONT_DPAD_DOWN,CONT_CROSS,CONT_CIRCLE,
        CONT_SQUARE,CONT_DPAD_DOWN,CONT_CIRCLE,
        CONT_TRIANGLE,CONT_DPAD_DOWN,CONT_R1,CONT_CIRCLE,
        CONT_CROSS,CONT_SQUARE,CONT_CROSS,CONT_START,CONT_TRIANGLE,
        CONT_CROSS,0,0,0,0,CONT_CROSS,0,0,0,0,0,0,0,0,0,0,0,0
    };
    const unsigned length=sizeof(script)/sizeof(int)+32;
    const unsigned local=length+12+35+7*20;
    int previousMap=-1;
    for(unsigned tick=0;tick<local+12;tick++){
        using Clock=std::chrono::steady_clock;
        auto frameStart=Clock::now(),stageStart=frameStart,crowdStart=frameStart,
             crowdEnd=frameStart,actorStart=frameStart,hudStart=frameStart;
        int padStep=int(tick)-int(local);
        if(padStep==0){
            mode=M_LOBBY;
            for(int i=0;i<3;i++){slots[i]={-1,i,0,0};ctrls[i].cur=i;}
        }
        if(padStep==9){
            starter_slot=starter_ctrl=0;
            start_game(0,tiles);
            assert(nply==2);
        }
        if(tick>=length && tick<length+12){
            mode=M_LOBBY;
            account.open(1);
            account.row=tick-length;
        }
        if(tick>=length+12 && tick<length+47){
            unsigned index=tick-length-12;
            account.page=0;
            gm_mode=index%5;
            stageIndex=index/5;
            start_game(1,tiles);
            assert(mode==M_GAME && nply==3 && tiles.stage==stageIndex);
            assert(cameraCut);
        }
        if(tick<local && tick>=length+47 && (tick-length-47)%20==0){
            gm_mode=GM_RONDAS;
            stageIndex=(tick-length-47)/20;
            start_game(1,tiles);
        }
        unsigned now=17+100*tick+(tick>=3?700:0);
        float frame_dt=.1f;
        if(tick==65 && getenv("TC_RESULTS"))previousMap=stageIndex;
        if(tick==64){
            assert(round_over_t==0 && alive_left==3 && winner==-1);
            assert(plys[round_winner].wins==1);
            winner=round_winner;banner_t=1;
        }
        if(tick==30){
            assert(mode==M_GAME && nply==3);
            for(int p=0;p<3;p++){
                plys[p].sim.y=-11;
                plys[p].sim.grounded=0;
            }
        }
""")
replace("        padInfo pinfo", "            ctrls[c].connected", """
        struct {int status[3];} pinfo={{1,0,0}};
        if(padStep>=0){
            pinfo.status[1]=padStep<10;
            pinfo.status[2]=1;
        }
        for(int c=0;c<3;c++){
            int connected=pinfo.status[c];
            st=&myst[c];
            uint32_t btn=connected && tick<sizeof(script)/sizeof(int)?script[tick]:0;
            if(padStep>=0){
                const int actor[]={0,0,1,1,2,2,2,2,2,0,2,2};
                const int command[]={CONT_CROSS,CONT_CROSS,CONT_CROSS,CONT_CROSS,
                    CONT_CROSS,CONT_DPAD_RIGHT,CONT_START,CONT_CROSS,CONT_CROSS,0,CONT_START,CONT_START};
                btn=actor[padStep]==c?command[padStep]:0;
            }
            if(tick==65 && c==starter_ctrl && getenv("TC_RESULTS")){
                btn=*getenv("TC_RESULTS")=='x'?CONT_CROSS:CONT_SQUARE;
            }
            prev_btn[c]=0;
""")
replace("        ui_flush();", "    audio_shutdown();", """
        if(tick==65 && getenv("TC_RESULTS")){
            bool replay=*getenv("TC_RESULTS")=='x';
            assert(mode==M_MODESEL && draw.active==replay && ms_row==gm_mode);
            assert(replay ? (stageIndex!=previousMap && unsigned(stageIndex)<7) : stageIndex==previousMap);
            printf("Results OK: replay=%d, map %d -> %d\\n",replay,previousMap,stageIndex);
            return 0;
        }
        if(getenv("TC_COMPARE") && tick<length+47){
            static unsigned pixels[912*684];
            compat_safe(pixels,lobby);
            printf("screen %d %d %d %lld\\n",tick,mode,int(vestidor),
                   (long long)std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-frameStart).count());
        }
        if(tick>=length+47 && tick<local){
            static unsigned frame[912*684];
            auto scaleStart=Clock::now();
            compat_safe(frame,false);
            auto stop=Clock::now();
            if(getenv("TC_COMPARE")){
                unsigned hash=2166136261u;
                for(unsigned pixel:frame)hash=(hash^pixel)*16777619u;
                printf("frame %08x\\n",hash);
            }
            auto us=[](Clock::time_point a,Clock::time_point b){
                return (int)std::chrono::duration_cast<std::chrono::microseconds>(b-a).count();
            };
            assert(mode==M_GAME && nply==3);
            printf("combat %d %d %d %d %d %d %d %d %d %d\\n",stageIndex,
                 int((tick-length-47)%20),us(frameStart,stageStart),us(stageStart,crowdStart),
                 us(crowdStart,crowdEnd),us(crowdEnd,actorStart),us(actorStart,hudStart),
                 us(hudStart,scaleStart),us(scaleStart,stop),us(frameStart,stop));
        }
        if(padStep==6)assert(mode==M_LOBBY && slots[2].claimed==-1 && slots[2].ch==2);
        if(padStep==8){
            assert(mode==M_LOBBY);
            for(int i=0;i<3;i++)assert(slot_of(i)==i);
            start_game(0,tiles);
            assert(nply==3 && plys[2].ctrl==2);
            slots[2].claimed=-1;
        }
        if(padStep==10)assert(mode==M_GAME && plys[1].ctrl==2 && slot_of(2)==1);
        if(padStep==11)assert(mode==M_LOBBY);
        if(tick==3){
            assert(account.badge()==3);
            for(unsigned j=0;j<sizeof(art::sprites)/sizeof(art::sprites[0]);j++){
                const auto &s=art::sprites[j];
                assert(s.w>0 && s.h>0 && (s.offset+s.w*s.h)*4<=art::bytes);
            }
            for(int id:art::portraits)assert(id>=0 && id<art::fonts[0]);
            for(int id:art::prizeArt)assert(id>=0 && id<art::fonts[0]);
        }
        if(tick<24 || tick==29 || tick==30 || tick==31 ||
           (tick>=length+12 && tick<length+47 && (tick-length-12)%5==0) ||
           (tick>=length+47 && (tick-length-47)%20==19)){
            static unsigned screen[912*684];
            compat_safe(screen,lobby);
            if(tick==3){
                assert(lobbyLayer);
                FILE *wide=fopen("../wide113.bgra","wb");assert(wide);
                for(int y=0;y<684;y++){
                    fwrite(art::lobbySides+y*152,4,152,wide);
                    fwrite(screen+y*912,4,912,wide);
                    fwrite(art::lobbySides+(684+y)*152,4,152,wide);
                }
                fclose(wide);
                static unsigned comparison[912*684],sides[2*152*684];
                for(int star=0;star<6;star++)for(unsigned age=0;age<=700;age+=5){
                    art::lobbyPlate(safePaper,screens::layers,screens::count,star,age,screens::skins,false);
                    memcpy(sides,art::lobbySides,sizeof(sides));
                    art::lobbyPlate(comparison,screens::layers,screens::count,star,age,screens::skins,true);
                    assert(!memcmp(comparison,safePaper,sizeof(comparison)));
                    assert(!memcmp(sides,art::lobbySides,sizeof(sides)));
                }
                for(int pass=0;pass<2;pass++){
                    auto begin=std::chrono::steady_clock::now();
                    for(int j=0;j<120;j++)
                        art::lobbyPlate(safePaper,screens::layers,screens::count,j%6,j*6,screens::skins,!pass);
                    printf("plate %d %.2f us/frame\\n",pass,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/120);
                }
                auto t0=std::chrono::steady_clock::now();
                if(lobbyLayer){
                    // The real UI callback writes on the safe-output grid;
                    // restoring the backing paper before each run exercises
                    // the callback without accumulating a previous frame.
                    for(int j=0;j<120;j++){
                        preparePaper(-3);
                        lobbyLayer(safePaper);
                        compat_safe(screen,true);
                    }
                }else{
                    for(int j=0;j<120;j++)compat_safe(screen,true);
                }
                auto dt=std::chrono::steady_clock::now()-t0;
                printf("compat_safe lobby 120 frames %.3f ms total\\n",
                       std::chrono::duration<double,std::milli>(dt).count());
            }
            char file[48];
            snprintf(file,sizeof(file),"../shot%02d.bgra",tick);
            FILE *out=fopen(file,"wb");
            assert(out && fwrite(screen,sizeof(screen),1,out)==1);
            fclose(out);
        }
        if(tick>=30 && tick<63)assert(round_over_t>0);
        if(tick==63)assert(round_over_t==0 && alive_left==3);
        if(tick==0)assert(option==0);
        if(tick==2)assert(!sound);
        if(tick==4)assert(shop && (photo.skin==3 || photo.skin==7));
        if(tick==5)assert(shop && photo.skin==2);
        if(tick==8)assert(account.page==3);
        if(tick==9)assert(account.page==4);
        if(tick==11)assert(mode==M_CHARSEL);
        if(tick==13)assert(mode==M_LOBBY && slots[0].fest==1);
        if(tick==14)assert(mode==M_MODESEL);
        if(tick==15)assert(draw.active);
        if(tick==30){
            int wins=0,live=0;
            for(int p=0;p<3;p++){wins+=plys[p].wins;live+=!plys[p].elim;}
            assert(wins==1 && live==1 && round_over_t>0);
            assert(plys[round_winner].sim.y==12 && !plys[round_winner].sim.out);
            Preferences settings={};
            assert(settings.sync(false) && !settings.sound && settings.music && settings.beams);
            printf("simultaneous falls: winner %d, one round credited\\n",round_winner);
        }
    }
    for(int ch=0;ch<6;ch++)for(int skin=0;skin<11;skin++){
        static unsigned guarded[640*480+2];
        guarded[0]=guarded[640*480+1]=0xdeadbeef;
        r_set_framebuffer(guarded+1);
        memset(r_fb(),0,640*480*4);
        art::image(art::portrait(ch,skin),5,7,65,65);
        int visible=0;
        for(int k=0;k<640*480;k++)visible+=!!r_fb()[k];
        assert(visible>300 && visible<=65*65);
        art::image(art::portrait(ch,skin),-40,-40,65,65);
        art::image(art::portrait(ch,skin),614,462,65,65);
        assert(guarded[0]==0xdeadbeef && guarded[640*480+1]==0xdeadbeef);
        r_set_framebuffer(nullptr);
    }
    for(int page=2;page<=5;page++){
        account.open(page);
        int n=page<=3?12:page==4?8:2;
        for(int j=0;j<n;j++){
            assert(account.row==j);
            account.draw(0);
            account.move(0,1);
        }
        assert(!account.row);
    }
    for(int stage=0;stage<7;stage++){
        stageIndex=stage;
        draw.start(stage,false);
        for(int frame=0;frame<100;frame++){
            draw.t=frame*.089f;
            screens::roulette(draw);
        }
        assert(draw.order[draw.turns%7]==stage);
        assert(r_fb()[240*640+320]!=0);
    }
    auto capture0108=[&](const char *path){
        const int passes=getenv("TC_VEST_LONG") && account.page==6?80:getenv("TC_COMPARE")?12:1;
        for(int pass=0;pass<passes;pass++){
        auto captureStart=std::chrono::steady_clock::now();
        int stage=account.page==6?-5:-3;
        screens::prepare(false,0,false,0,0,true);
        if(lobbyLayer && account.page!=6){preparePaper(stage);lobbyLayer(safePaper);}
        compat_begin(stage);
        if(account.page==6){
            int ch=account.dressChar;
            int item=account.dressCat==1?account.row:account.dressCat==2?11+account.row:account.data.skin[ch];
            int skin=item<11?item:account.data.skin[ch];
            fighter_build_ext(&vestPhoto,ch,skin);
            vestDetail=DetailAnim{};
            if(item>=11)fighter_party(&vestPhoto,.016f,item-11,0);
            else{
                vestPhoto.blinkT=99;
                for(int k=0;k<26;k++){vestPhoto.t=.34f;fighter_menu(&vestPhoto,.06f,0,0,0);}
                vestPhoto.nodes[N_ROOT].rot.y=.14f;
                rig_update(vestPhoto.nodes,F_NODE_COUNT);
            }
            if(account.dressCat>=0){
                vestPhoto.nodes[N_ROOT].scl=v3(1,1,1);
                rig_update(vestPhoto.nodes,F_NODE_COUNT);
            }
            Camera captureCam;
            float left=account.dressCat<0?51.1875f:25.59375f;
            float width=account.dressCat<0?256.f:185.59375f;
            float top=74.796875f,height=280.40625f,bottom=top+height;
            float b=tanf(30.f*(float)M_PI/360.f),aspect=640.f/480.f;
            float R=fmaxf(40.f,fminf(height,width*1.5f));
            float A=2.62f*480.f/(2.f*b*R);
            float C=(left+width*.5f)/640.f*2.f-1.f;
            float L=1.f-2.f*bottom/480.f;
            float sb=sinf(.075f),cb=cosf(.075f);
            captureCam.eye=v3(-C*b*aspect*A,sb*A-L*b*A*cb,cb*A+L*b*A*sb);
            captureCam.center=v3(captureCam.eye.x,captureCam.eye.y-sb*A,captureCam.eye.z-cb*A);
            captureCam.fovy=30.f*(float)M_PI/180.f;
            r_set_camera(&captureCam);
            r_dressing(ch);
            compat_draw(vestPhoto,0,.7f,captureCam.eye);
        }
        account.draw(3);
        if(pass==passes-1 && account.page==6 && account.dressCat<0){
            FILE *raw=fopen("../vest-640.bgra","wb");
            assert(raw && fwrite(r_fb(),4,640*480,raw)==640*480);
            fclose(raw);
        }
        static unsigned output[912*684];
        compat_safe(output,true);
        if(getenv("TC_COMPARE")){
            auto elapsed=std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now()-captureStart).count();
            unsigned hash=2166136261u;
            for(unsigned pixel:output)hash=(hash^pixel)*16777619u;
            printf("capture %s %lld %08x\\n",path,(long long)elapsed,hash);
        }
        if(pass+1<passes)continue;
        FILE *f=fopen(path,"wb");
        assert(f && fwrite(output,sizeof(output),1,f)==1);
        fclose(f);
        }
    };
    account.data.reset();
    account.open(6,0);
    capture0108("../shot-vestidor.bgra");
    account.dressCat=1;
    account.row=4;
    capture0108("../shot-vestidor-trajes.bgra");
    account.data.reset();
    account.open(2);
    account.data.tier=3;
    account.data.claimed[0]=1;
    account.available=account.data.collect(false);
    account.row=2;
    capture0108("../shot-free.bgra");
    account.page=3;
    capture0108("../shot-locked.bgra");
    account.page=2;
    account.data.tier=12;
    account.data.gold=1;
    account.row=3;
    account.passCast=3;
    account.data.claimed[0]|=1u<<3;
    account.data.parties|=1u<<3;
    capture0108("../shot-pase-recompensa.bgra");
    account.data.reset();
    account.open(4);
    account.row=1;
    capture0108("../shot-misiones.bgra");
    account.row=7;
    capture0108("../shot-last.bgra");
    account.open(5);
    account.modal=true;
    capture0108("../shot-gold.bgra");
    puts("OK settings, shop (12), quests, editor, draw, round, 35 map/mode starts, 66 portraits, 700 roulette frames, local pads and takeover");
""")
replace("    audio_shutdown();", "    return 0;", "")
source += """
const char *scale_status(){return "PPU+DMA";}
void scale_report(char*,unsigned){}
void scale_work(char*,unsigned){}
void font_init(){}
void font_begin(){}
void font_text(float x,float y,uint32_t,const char *s){
    if(x<0 || x+12*strlen(s)>640 || y<0 || y+24>480){
        fprintf(stderr,"text bounds %g %g %s\\n",x,y,s);
        abort();
    }
}
void audio_init(){}
void audio_sfx(int,int,float){}
void audio_effects(bool){}
void audio_music(int,float){}
void audio_crowd(float){}

"""
for anchor,mark in [("r_budget_begin(90000);","stageStart"),
                    ("drawCrowd(stageIndex","crowdStart"),
                    ("if(!lobby && !reduced && prefs.beams)","crowdEnd"),
                    ("auto drawModel=compat_draw;","actorStart"),
                    ("unsigned uiStart=meter.now();","hudStart")]:
    assert source.count(anchor)==1
    source=source.replace(anchor,mark+"=Clock::now();"+anchor)
# Use the native props implementation, with the embedded words converted
# to host byte order. Keep the fixture and any profile writes under build.
import sys
from array import array
season=array("I",Path("assets/season.bin").read_bytes())
if sys.byteorder=="little":
    season.byteswap()
Path("build/season113.bin").write_bytes(season.tobytes())
props=(src/"props.cpp").read_text(encoding="utf8").replace("assets/season.bin","build/season113.bin")
props=props.replace(".section .rodata",".section .rdata$season")
with TemporaryDirectory(dir="build") as temp:
    folder = Path(temp).resolve()
    cpp = folder / "session.cpp"
    cpp.write_text(source, encoding="utf8")
    exe = Path({114:"build/ref115.exe",115:"build/ref116b.exe",116:"build/ref117c.exe",117:"build/ref118.exe",118:"build/ref119.exe",119:"build/ref120.exe",120:"build/session120.exe"}[revision]).resolve()
    if "--base120" in sys.argv: exe=Path("build/session_base120.exe").resolve()
    control="--crowd118" in sys.argv
    if control:
        assert revision==120
        exe=Path("build/isolated119.exe").resolve()
    simulate="--cell121" in sys.argv
    if simulate:
        exe=Path("build/session_cell121.exe").resolve()
        # Select only the new projection block, keeping the host PPU worker.
        body=(src/"compat.cpp").read_text()
        key="#ifdef __PS3__\n    // Only the main producer"
        assert key in body
        body=body.replace(key,"#if 1\n    // Only the main producer")
        (folder/"compat.cpp").write_text("""
#include "skin_dma.h"
#include <cstring>
#include <cassert>
static unsigned calls;
struct Check { ~Check(){assert(calls>0);} } check;
bool cell_skin_enabled(){return true;}
bool cell_project(const skin::Point *v,unsigned count,const skin::Job &job,void *out){
    ++calls;
    for(unsigned i=0;i<count;i++){
        auto p=skin::project(v[i],job.clip[v[i].bone]);
        memcpy((char*)out+16*i,&p,16);
    }
    return true;
}
""" + body)
    def unit(lib):
        if simulate and lib=="compat":return str(folder/"compat.cpp")
        if simulate and lib=="crowd":return "tests/crowd121.cpp"
        base=Path("build/base119/src") if control and lib=="crowd" else src
        return str(base/(lib+".cpp"))
    prop=folder/"props.cpp"
    prop.write_text(props,encoding="utf8")
    libs = "account profile sim world cemetery math3d mesh arena rig tiles render compat crowd fx fighter ui canvas shop scenery"
    if "--run" not in sys.argv:
        subprocess.run(["g++", "-static", "-pthread", "-std=gnu++11", "-I"+str(src), "-O2", "-DTEST_SIMD", str(cpp), str(prop),
                    *[unit(lib) for lib in libs.split()], "-o", str(exe)], check=True)
    # Fixture loading is relative to the working directory. Isolate save slots.
    (folder / "build").mkdir()
    import shutil
    # Immutable local assets. Save slots remain private to this session.
    import os
    def fixture(src,dst):
        try:os.link(src,dst)
        except OSError:shutil.copy2(src,dst)
    shutil.copytree("build/fixtures", folder / "build/fixtures",copy_function=fixture)
    if "--compile" in sys.argv: sys.exit()
    subprocess.run([exe], cwd=folder, check=True, timeout=180)
