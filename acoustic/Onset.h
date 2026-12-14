#pragma once
#include "core/Mix.h"
#include <vector>

namespace sv {
// Store the transformed input once, shared by all lines and both banks
// during a size change. Only feed-forward paths are staggered.
class Excitation {
    struct Sample {float mono; Drive hoa;};
    std::vector<Sample> history;
    int pos=0,age=0;
public:
    void prepare(double fs) {
        history.resize(int(fs*.75)+2);
        clear();
    }
    void clear() {pos=age=0;}
    void put(float mono,const Drive& hoa) {
        if(++pos==int(history.size())) pos=0;
        history[pos]={mono,hoa};
        if(age<int(history.size())) ++age;
    }
    float read(int delay,int channel,float monoGain,float hoaGain) const {
        if(delay>=age) return 0;
        int j=pos-delay;
        const auto& x=history[j<0?j+int(history.size()):j];
        return monoGain*x.mono+hoaGain*x.hoa[channel];
    }
};

class Onset {
    using Times=std::array<int,64>;
    struct Taps {Times smooth{},grain{};};
    Taps current{},next{},requested{};
    std::array<double,64> spread{},cluster{};
    Times base{};
    int count=0,duration=0,left=0;
    double rate=0;
    bool pending=false;
    Ramp grain;

    // Each tap replaces the arrival on its line. Normalise only when
    // blending different delays so coincident taps cannot double in level.
    static float blend(float x,float y,float k) {
        return (x+(y-x)*k)/std::sqrt(1-2*k*(1-k));
    }
public:
    void prepare(double fs,const Times& lengths,int lines) {
        rate=fs; count=lines; duration=int(fs*.055);
        constexpr double hits[]={35,86,159,236};
        for(int i=0;i<count;i++) {
            int group=i*4/count;
            // Coprime stride avoids a directional sweep through the ACN basis.
            double q=double((i*13)%count)/(count-1);
            spread[i]=std::sqrt(q);
            cluster[i]=std::sqrt(group/3.);
            double jitter=((i*37)%17-8)*.22;
            base[i]=std::max(0,int(std::round((hits[group]+jitter)*fs*.001))-lengths[i]);
        }
    }
    void configure(float ms,float texture,bool fresh,bool changed,float scale) {
        grain.set(texture,fresh?0:duration);
        if(!fresh && !changed) return;
        double samples=rate*.001*ms;
        for(int i=0;i<count;i++) {
            requested.smooth[i]=int(std::round(samples*spread[i]));
            requested.grain[i]=int(std::round(base[i]*scale))+int(std::round(samples*cluster[i]));
        }
        pending=!fresh;
        if(fresh) {current=requested;left=0;}
    }
    void advance() {
        if(!left && pending) {
            pending=false;
            next=requested;
            left=duration;
        }
        grain.next();
    }
    float read(const Excitation& x,int i,float monoGain,float hoaGain) const {
        auto tap=[&](int d){return x.read(d,i,monoGain,hoaGain);};
        auto arrivals=[&](const Taps& t) {
            int a=t.smooth[i],b=t.grain[i];
            if(grain.value==0 || a==b) return tap(a);
            if(grain.value==1) return tap(b);
            return blend(tap(a),tap(b),grain.value);
        };
        float u=arrivals(current);
        if(!left || (current.smooth[i]==next.smooth[i] && current.grain[i]==next.grain[i])) return u;
        return u+(arrivals(next)-u)*(1.f-float(left)/duration);
    }
    void finish() {if(left && !--left) current=next;}
};
}
