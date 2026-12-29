#pragma once
#include "core.hpp"
namespace valley::melt {
inline float centre(float d){
    return 16.f+.039f*(d-382)+7.81f*sinf((d-387)*.103f)+2.36f*sinf((d-382)*.19f)-11*smooth(455,506,d);
}
inline float half(float d){
    return 4.78f+.89f*sinf((d-418)*.213f)+.54f*cosf((d-371)*.316f)+2.74f*smooth(399,381,d);
}
inline float level(float d){
    return -1.45f+.046f*(d-373)+1.03f*smooth(374,386,d)+3.36f*smooth(384,400,d)
           +5.82f*smooth(402,415,d)+2.47f*smooth(415,420,d)+4.52f*smooth(422,434,d)
           +1.45f*smooth(435,447,d)+2.78f*smooth(520,552,d);
}
inline float grade(float d){return (level(d+.44f)-level(d-.44f))/.88f;}
inline float cut(float terrain,float d,float s,float q){
    if(d<359||d>567)return terrain;
    float delta=fabsf(s-centre(d));
    if(delta>36)return terrain;
    float radius=half(d);
    float carve=smooth(359,381,d)*smooth(567,538,d)*smooth(33,10,delta);
    float bed=level(d)-1.94f+min(14.f,delta*delta*1.77f/(radius*radius));
    float side=level(d)+1.13f+.592f*(delta-radius);
    float bank=mix(bed,side,smooth(radius*.98f,radius*1.98f,delta));
    bank+=q*(.67f+smooth(5,18,delta)*3.42f);
    return mix(terrain,bank,carve);
}
}

