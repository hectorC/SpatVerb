#pragma once
#include "acoustic/Materials.h"
#include "core/Mix.h"
#include <numbers>
#include <vector>

namespace sv {
// Delay the entire mono scene. Relative reflection and tail times stay
// referenced to the direct arrival, including when the dry fader is down.
class TravelTime {
public:
    struct Sample {float direct,wet;};
private:
    std::vector<Sample> data;
    int pos=0,age=0,current=0,next=0,target=0,left=0,duration=1;
    double fs=0;
public:
    void prepare(double rate) {
        fs=rate;
        duration=std::max(1,int(fs*.03));
        data.resize(size_t(fs*.51)+2); // 100 m cube diagonal at 343 m/s
        clear();
    }
    void clear(){pos=age=current=next=target=left=0;}
    void configure(float ms,bool fresh) {
        target=std::clamp(int(std::round(ms*fs*.001)),0,int(data.size())-1);
        if(fresh) current=target;
    }
    Sample tick(Sample x) {
        if(!left && target!=current) { next=target;left=duration; }
        if(current==0 && left==0) {age=0;return x;}
        data[pos]=x;
        auto tap=[&](int d) {
            if(d>age) return Sample{};
            int i=pos-d;
            return data[i<0?i+int(data.size()):i];
        };
        Sample y=tap(current);
        if(left) {
            auto other=tap(next);
            float k=1-float(left)/duration;
            y.direct+=(other.direct-y.direct)*k;
            y.wet+=(other.wet-y.wet)*k;
            if(!--left) current=next;
        }
        if(++pos==int(data.size())) pos=0;
        if(age<int(data.size())) ++age;
        return y;
    }
};

// Low-order axial modes of a rectangular room. Each opposed pair of
// surfaces sets the damping for that axis. These filters colour the mono
// excitation of the tail, never the dry signal or individual image paths.
class AxialModes {
    struct Mode {
        // Interpolate from endpoints in double precision. Accumulating
        // tiny float steps can push a nearly lossless pole outside unity.
        struct Coefficient {
            double value=0,target=0,step=0;
            int left=0;
            void set(double v,int steps) {
                if(!steps) {value=target=v; left=0;}
                else if(target!=v) {target=v;step=(v-value)/steps;left=steps;}
            }
            double next() {
                if(left) value=--left?value+step:target;
                return value;
            }
        };
        Coefficient real,imag,drive;
        double x=0,y=0;
    };
    std::array<Mode,12> modes{};
    Ramp amount;
    double fs=48000;
    bool active=false;
public:
    void prepare(double rate) {fs=rate;clear();}
    void clear() {modes={};amount={};active=false;}
    void configure(const Geometry& g,float percent,bool fresh,bool changed) {
        int ramp=fresh?0:int(.045*fs);
        bool starting=amount.target==0;
        amount.set(percent*.01f,ramp);
        if(percent==0 || (active && !changed && !starting)) return;
        Position dimensions,source,listener;
        g.positions(dimensions,source,listener);
        for(int axis=0;axis<3;axis++) {
            double length=dimensions[axis];
            double reflection=std::sqrt((1.-g.coefficients(2*axis)[0])*(1.-g.coefficients(2*axis+1)[0]));
            // Amplitude retained per round trip, with a bounded resonance
            // time so a mode cannot ring beyond the late decay indefinitely.
            double radius=std::min(std::pow(reflection,343/(2*length*fs)),std::exp(-6.908/(.8*fs)));
            for(int n=1;n<=4;n++) {
                auto& m=modes[axis*4+n-1];
                double k=std::numbers::pi*n/length;
                double hz=171.5*n/length;
                double angle=343*k/fs;
                double coupling=std::cos(k*source[axis])*std::cos(k*listener[axis]);
                double weight=std::clamp((hz-25)/25,0.,1.)*std::clamp((220-hz)/50,0.,1.);
                // Smooth the complex pole inside the unit circle, including
                // during rapid dimension changes. Normalise the peak gain.
                int steps=active?ramp:0;
                m.real.set(radius*std::cos(angle),steps);
                m.imag.set(radius*std::sin(angle),steps);
                m.drive.set((1-radius)*2*reflection*weight*coupling*coupling,steps);
            }
        }
        active=true;
    }
    float tick(float input) {
        if(!active) return input;
        float mix=amount.next();
        if(mix==0 && amount.remaining==0){clear();return input;}
        double sum=0;
        for(auto& m:modes) {
            double a=m.real.next(),b=m.imag.next(),x=m.x;
            m.x=a*x-b*m.y+m.drive.next()*input;
            m.y=b*x+a*m.y;
            sum+=m.x;
        }
        return input+float(sum)*mix;
    }
};
}
