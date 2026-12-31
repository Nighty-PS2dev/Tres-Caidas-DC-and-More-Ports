#pragma once
#include <cstdio>
// Separate small record. Existing 103 profiles are unchanged.
struct Preferences {
    bool music,sound,reduced,swap,beams;
    bool sync(bool write){
#ifdef __PS3__
        const char *path="/dev_hdd0/game/TCPS30001/USRDIR/ajustes.dat";
#else
        const char *path="build/ajustes.dat";
#endif
        FILE *f=fopen(path,write?"wb":"rb");
        if(!f)return false;
        unsigned char mask=music|sound<<1|reduced<<2|swap<<3|beams<<4;
        unsigned char b[]={'T','C',1,mask,(unsigned char)~mask};
        bool ok=write?fwrite(b,1,5,f)==5:fread(b,1,5,f)==5 && fgetc(f)==EOF;
        if(fclose(f)||!ok||b[0]!='T'||b[1]!='C'||b[2]!=1||b[3]>31||(b[3]^b[4])!=255)return false;
        music=b[3]&1;sound=b[3]&2;reduced=b[3]&4;swap=b[3]&8;beams=b[3]&16;
        return true;
    }
};
