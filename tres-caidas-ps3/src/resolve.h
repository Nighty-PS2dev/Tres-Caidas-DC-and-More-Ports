#pragma once
// Four independent depth tests. Ink changes neither scene depth nor ties.
typedef float Depth4 __attribute__((vector_size(16),may_alias));
typedef unsigned Color4 __attribute__((vector_size(16),may_alias));
inline Color4 resolveInk(Depth4 shell,Depth4 scene,Color4 pixels){
    const Color4 black={0xff1d0b1f,0xff1d0b1f,0xff1d0b1f,0xff1d0b1f};
    return shell>scene?black:pixels;
}
