#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace sv {
using Frame = std::array<float,16>;
inline void transform(Frame& a) {
    for(int step=1; step<16; step*=2)
        for(int start=0; start<16; start+=2*step)
            for(int j=start; j<start+step; ++j) {
                float x=a[j], y=a[j+step];
                a[j]=x+y;
                a[j+step]=x-y;
            }
    for(auto& x:a) x*=0.25f;
}
struct Ramp {
    float value{}, target{}, delta{};
    int remaining{};
    void set(float x,int count) {
        if(count==0) {value=target=x; remaining=0;}
        else if(x!=target) {target=x; remaining=count; delta=(x-value)/count;}
    }
    float next() {
        if(remaining>0) value=--remaining ? value+delta : target;
        return value;
    }
};
inline float gain(float db) {return std::pow(10.f,db/20.f);}
}
