#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace sv {
inline constexpr int maxOrder=5;
inline constexpr int channelsFor(int order) {return (order+1)*(order+1);}
inline constexpr int maxChannels=channelsFor(maxOrder);
inline constexpr int orderFor(int k) {return k<=4?1:k<=9?2:k<=16?3:k<=25?4:5;}
inline constexpr int linesFor(int width,int selected) {
    return std::max(selected,width>32?64:width>16?32:16);
}
using Frame=std::array<float,maxChannels>;
using Drive=std::array<float,64>;
// The leading N outputs equal an N-point Hadamard transform when the input
// fits in N slots. Each bank supplies its own 1/sqrt(N) normalization.
inline void transform(Drive& a) {
    for(int step=1; step<64; step*=2)
        for(int start=0; start<64; start+=2*step)
            for(int j=start; j<start+step; ++j) {
                float x=a[j], y=a[j+step];
                a[j]=x+y;
                a[j+step]=x-y;
            }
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
// The bottom step of each level fader is silence. EQ cuts remain finite.
inline constexpr float gainFloor=-60.f;
inline float faderGain(float db) {return db<=gainFloor?0.f:gain(db);}
}
