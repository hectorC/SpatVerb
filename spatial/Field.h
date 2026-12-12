#pragma once
#include "core/Mix.h"
namespace sv {
inline float scale(int i,bool n3d) {
    return n3d || i==0 ? 1.f : i<4 ? 0.577350269f : i<9 ? 0.4472135955f : 0.377964473f;
}
// Reference ACN/SN3D plane wave, Cartesian unit vector (+X front, +Y left).
inline Frame plane(float x,float y,float z) {
    return {1,y,z,x,1.73205081f*x*y,1.73205081f*y*z,(3*z*z-1)/2,
        1.73205081f*x*z,0.8660254f*(x*x-y*y),
        0.79056942f*y*(3*x*x-y*y),3.87298335f*x*y*z,
        0.61237244f*y*(5*z*z-1),0.5f*z*(5*z*z-3),
        0.61237244f*x*(5*z*z-1),1.93649167f*z*(x*x-y*y),
        0.79056942f*x*(x*x-3*y*y)};
}
inline Frame channelTest(int sample,int rate,int width) {
    Frame out{};
    int step=rate/4, channel=sample/step, t=sample%step;
    if(channel<width && t<rate/20) {
        float window=std::sin(62.831853f*t/rate);
        out[channel]=0.01f*window*window*std::sin(2764.60154f*t/rate);
    }
    return out;
}
}
