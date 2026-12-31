#pragma once
#include <cstdio>
namespace vestdata {
constexpr unsigned vertices=25344, atlasOffset=vertices*16, atlasBytes=512*864*4;
constexpr unsigned cardsOffset=atlasOffset+atlasBytes, cardPixels=153*120;
inline FILE *open(){
#ifdef __PS3__
    return fopen("/dev_hdd0/game/TCPS30001/USRDIR/vest.bin","rb");
#else
    return fopen("build/fixtures/vest.bin","rb");
#endif
}
}
