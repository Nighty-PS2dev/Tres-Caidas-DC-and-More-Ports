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
        CONT_TRIANGLE,CONT_DPAD_RIGHT,CONT_DPAD_RIGHT,CONT_CIRCLE,
        CONT_CROSS,CONT_SQUARE,CONT_CROSS,CONT_START,CONT_TRIANGLE,
        CONT_CROSS,0,0,0,0,CONT_CROSS,0,0,0,0,0,0,0,0,0,0,0,0
    };
    const unsigned length=sizeof(script)/sizeof(int);
    for(unsigned tick=0;tick<length+12+35;tick++){
        if(tick>=length && tick<length+12){
            mode=M_LOBBY;
            account.open(1);
            account.row=tick-length;
        }
        if(tick>=length+12){
            unsigned index=tick-length-12;
            account.page=0;
            gm_mode=index%5;
            stageIndex=index/5;
            start_game(1,tiles);
            assert(mode==M_GAME && nply==3 && tiles.stage==stageIndex);
            assert(cameraCut);
        }
        unsigned now=17+100*tick;
        float frame_dt=.1f;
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
        for(int c=0;c<3;c++){
            int connected=pinfo.status[c];
            st=&myst[c];
            uint32_t btn=connected && tick<length?script[tick]:0;
            prev_btn[c]=0;
""")
replace("        ui_flush();", "    audio_shutdown();", """
        if(tick==0)assert(option==0);
        if(tick==2)assert(!sound);
        if(tick==4)assert(shop && (photo.skin==3 || photo.skin==7));
        if(tick==5)assert(shop && photo.skin==2);
        if(tick==9)assert(account.page==4);
        if(tick==11)assert(mode==M_CHARSEL);
        if(tick==13)assert(mode==M_LOBBY && slots[0].fest==1);
        if(tick==14)assert(mode==M_MODESEL);
        if(tick==15)assert(draw.active);
        if(tick==30){
            int wins=0,live=0;
            for(int p=0;p<3;p++){wins+=plys[p].wins;live+=!plys[p].elim;}
            assert(wins==1 && live==1 && round_over_t>0);
            printf("simultaneous falls: winner %d, one round credited\\n",round_winner);
        }
    }
    puts("OK settings, shop (12), quests, editor, draw, round, 35 map/mode starts");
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
    libs = "account profile sim world cemetery math3d mesh arena rig tiles render compat crowd fx fighter ui"
    subprocess.run(["g++", "-std=gnu++11", "-Isrc", "-O2", "-DTEST_SIMD", str(cpp),
                    *["src/"+lib+".cpp" for lib in libs.split()], "-o", str(exe)], check=True)
    # Fixture loading is relative to the working directory. Isolate save slots.
    (folder / "build").mkdir()
    import shutil
    shutil.copytree("build/fixtures", folder / "build/fixtures")
    subprocess.run([exe], cwd=folder, check=True, timeout=60)
