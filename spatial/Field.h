#pragma once
#include "core/Mix.h"
namespace sv {
inline float scale(int i,bool n3d) {
    return n3d || i==0 ? 1.f : i<4 ? 0.577350269f : i<9 ? 0.4472135955f : i<16 ? 0.377964473f : i<25 ? 1.f/3 : 0.301511345f;
}
// Reference ACN/SN3D plane wave, Cartesian unit vector (+X front, +Y left).
inline Frame plane(float x,float y,float z) {
    Frame p{1,y,z,x,1.73205081f*x*y,1.73205081f*y*z,(3*z*z-1)/2,
        1.73205081f*x*z,0.8660254f*(x*x-y*y),
        0.79056942f*y*(3*x*x-y*y),3.87298335f*x*y*z,
        0.61237244f*y*(5*z*z-1),0.5f*z*(5*z*z-3),
        0.61237244f*x*(5*z*z-1),1.93649167f*z*(x*x-y*y),
        0.79056942f*x*(x*x-3*y*y)};
    // SN3D associated Legendre recurrence without the Condon-Shortley phase.
    for(int l=4;l<=maxOrder;l++) {
        int mid=l*(l+1),last=l*(l-1),before=(l-2)*(l-1);
        for(int m=1-l;m<l;m++) {
            float num=(2*l-1)*z*p[last+m];
            if(std::abs(m)<l-1)
                num-=std::sqrt(float((l-1)*(l-1)-m*m))*p[before+m];
            p[mid+m]=num/std::sqrt(float(l*l-m*m));
        }
        float d=std::sqrt(float(2*l-1)/(2*l));
        p[mid-l]=d*(x*p[last-l+1]+y*p[last+l-1]);
        p[mid+l]=d*(x*p[last+l-1]-y*p[last-l+1]);
    }
    return p;
}

// Equal-power pair of virtual sources, 30 degrees left and right.
struct StereoEncoder {
    Frame left=plane(.866025404f,.5f,0),right=plane(.866025404f,-.5f,0);
    Frame encode(float l,float r,int width,bool n3d) const {
        Frame v{};
        for(int i=0;i<width;i++)
            v[i]=.707106781f*(left[i]*l+right[i]*r)/(n3d?scale(i,false):1.f);
        return v;
    }
};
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
