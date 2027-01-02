"""Feed the two font renderers identical host FreeType masks, including clipping."""
from pathlib import Path
from PIL import ImageFont
import subprocess,struct
font=ImageFont.truetype("assets/font.ttf",20,layout_engine=ImageFont.Layout.BASIC)
with open("build/glyph121.bin","wb") as data:
    for c in range(32,256):
        mask=font.getmask(chr(c),mode="L")
        data.write(struct.pack("<II",*mask.size)+bytes(mask))
code=r"""
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include "blend.h"
#define FONT_ADV_PX 12
unsigned fb[640*480],reference[640*480];
unsigned *r_fb(){return fb;}
const unsigned char font_ttf[]={0},font_ttf_end[]={0};
struct Glyph {struct {unsigned width,rows,pitch;unsigned char buffer[4096];} bitmap;};
using FT_GlyphSlot=Glyph*;
struct Face {FT_GlyphSlot glyph;};
using FT_Face=Face*;
using FT_Library=int;
#define FT_Init_FreeType(x) 0
#define FT_New_Memory_Face(...) 0
#define FT_Set_Pixel_Sizes(...)
#define FT_LOAD_RENDER 0
FILE *data;
int FT_Load_Char(Face *&face,unsigned,int){
    static Glyph glyph;
    static Face f={&glyph};
    face=&f;
    auto &b=glyph.bitmap;
    assert(fread(&b.width,4,1,data)==1 && fread(&b.rows,4,1,data)==1);
    b.pitch=b.width;
    unsigned n=b.width*b.rows;
    assert(n<=4096 && fread(b.buffer,1,n,data)==n);
    return 0;
}
"""
for name,src in [("old",subprocess.check_output(["git","show","48625cc:tres-caidas-ps3/src/font.cpp"]).decode()),("current",Path("src/font.cpp").read_text())]:
    code+="namespace "+name+" {\n"+src[src.index("#define ATLAS_W"):].replace("extern const unsigned char font_ttf[];","").replace("extern const unsigned char font_ttf_end[];","")+"\n}\n"
code+=r"""
int main(){
    data=fopen("build/glyph121.bin","rb");assert(data);
    old::font_init();rewind(data);current::font_init();fclose(data);
    unsigned visits=0;
    for(auto &glyph:current::spans)for(auto s:glyph)visits+=s.end-s.begin;
    for(int mode=0;mode<2;mode++){
        memset(fb,0x67,sizeof(fb));
        for(int i=1;i<256;i++){
            char test[]={char(i),char(i),0};
            for(int clip=-1;clip<=1;clip++){
                int x=(i%16)*36+clip*70,y=(i/16)*30+clip*14;
                (mode?current::font_text:old::font_text)(x,y,0x88332211,test);
            }
        }
        if(!mode)memcpy(reference,fb,sizeof(fb));
        else assert(!memcmp(reference,fb,sizeof(fb)));
    }
    printf("Same clipped text, %u vs %d atlas visits\n",visits,224*12*24);
}
"""
Path("build/font121.cpp").write_text(code)
subprocess.run(["g++","-std=c++11","-O2","-Isrc","build/font121.cpp","-o","build/font121.exe"],check=True)
subprocess.run(["build/font121.exe"],check=True)
