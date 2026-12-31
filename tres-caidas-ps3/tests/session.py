"""Run the PS3 state machine with scripted pad edges and a host framebuffer."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

source = Path("src/main.cpp").read_text(encoding="utf8")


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
    const unsigned length=sizeof(script)/sizeof(int);
    const unsigned local=length+12+35+7*20;
    for(unsigned tick=0;tick<local+12;tick++){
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
        if(tick==31){winner=round_winner;banner_t=1;round_over_t=0;}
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
            uint32_t btn=connected && tick<length?script[tick]:0;
            if(padStep>=0){
                const int actor[]={0,0,1,1,2,2,2,2,2,0,2,2};
                const int command[]={CONT_CROSS,CONT_CROSS,CONT_CROSS,CONT_CROSS,
                    CONT_CROSS,CONT_DPAD_RIGHT,CONT_START,CONT_CROSS,CONT_CROSS,0,CONT_START,CONT_START};
                btn=actor[padStep]==c?command[padStep]:0;
            }
            prev_btn[c]=0;
""")
replace("        ui_flush();", "    audio_shutdown();", """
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
                auto t0=std::chrono::steady_clock::now();
                for(int j=0;j<120;j++)compat_safe(screen,true);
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
    puts("OK settings, shop (12), quests, editor, draw, round, 35 map/mode starts, 66 portraits, 700 roulette frames, local pads and takeover");
""")
replace("    audio_shutdown();", "    return 0;", "")
source += """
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
void drawProps(const World&){}
void drawChair(const Node&){}
void drawBelt(float,float,float,float){}
void loadProps(){}
"""
with TemporaryDirectory(dir="build") as temp:
    folder = Path(temp).resolve()
    cpp = folder / "session.cpp"
    cpp.write_text(source, encoding="utf8")
    exe = folder / "session.exe"
    libs = "account profile sim world cemetery math3d mesh arena rig tiles render compat crowd fx fighter ui canvas shop scenery"
    subprocess.run(["g++", "-std=gnu++11", "-Isrc", "-O2", "-DTEST_SIMD", str(cpp),
                    *["src/"+lib+".cpp" for lib in libs.split()], "-o", str(exe)], check=True)
    # Fixture loading is relative to the working directory. Isolate save slots.
    (folder / "build").mkdir()
    import shutil
    shutil.copytree("build/fixtures", folder / "build/fixtures")
    subprocess.run([exe], cwd=folder, check=True, timeout=180)
