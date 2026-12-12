#pragma once
#include "acoustic/Network.h"

namespace sv {
// Three phase-aligned paths, all outside the dry and image-source branches.
// Only the primary network runs with neutral settings.
class EvolvingTail {
    Network upper,lower,shortTail;
    Ramp split,focus,bass,treble,width,rate;
    std::array<Ramp,maxChannels> direction{};
    Frame low{};
    double fs=48000,phase=0;
    float pole=0,lastTime=0;
    bool fresh=true,divide=false,expand=false;
    int channels=16;
public:
    const auto& lengths() const {return upper.lengths;}
    double energy() const {
        return upper.energy()+(divide?lower.energy():0)+(expand?shortTail.energy():0);
    }
    void prepare(double sampleRate,int size) {
        fs=sampleRate;
        for(auto* n:{&upper,&lower,&shortTail}) n->prepare(fs,size);
        double c=std::tan(std::numbers::pi*1500/fs);
        pole=float(c/(1+c));
        clear();
    }
    void clear() {
        upper.clear();lower.clear();shortTail.clear();
        phase=0;low={};fresh=true;divide=expand=false;
    }
    void configure(Settings p) {
        auto e=p.evolution;
        int samples=fresh?0:int(.12*fs);
        float rt=p.rt;
        bool separate=e.upper!=e.lower;
        split.set(separate?1.f:0.f,samples);
        if(separate && !divide) {
            if(!fresh) lower.follow(upper,true);
            divide=true;
        }
        if(divide) {
            p.rt=rt*e.lower;
            lower.configure(p);
        }
        focus.set(e.expansion>0?1.f:0.f,samples);
        if(e.expansion>0) {
            lastTime=e.expansion;
            if(!expand) {
                if(!fresh) {
                    shortTail.clear();
                    shortTail.follow(upper,false);
                }
                low={};expand=true;
            }
        }
        if(expand) {
            // Additional 20 dB of attenuation per expansion interval. Every
            // note has its own focused part even during continuous playback.
            p.rt=rt*std::min(e.upper,e.lower);
            shortTail.configure(p,lastTime);
            float az=e.azimuth*std::numbers::pi_v<float>/180;
            float el=e.elevation*std::numbers::pi_v<float>/180;
            auto point=plane(std::cos(az)*std::cos(el),std::sin(az)*std::cos(el),std::sin(el));
            for(int i=0;i<maxChannels;i++) direction[i].set(point[i]/scale(i,false),samples);
            bass.set(1-std::max(0.f,e.focusTone*.01f),samples);
            treble.set(1+std::min(0.f,e.focusTone*.01f),samples);
        }
        width.set(e.sway,samples);
        rate.set(p.freeze?0.f:e.rate,samples);
        p.rt=rt*e.upper;
        upper.configure(p);
        channels=p.width;
        fresh=false;
    }
    Frame tick(const Excitation& input,float gate,const Shape& shape) {
        Frame bottom{};
        float mix=split.next();
        if(divide) bottom=lower.tick(input,gate,&upper);
        auto y=upper.tick(input,gate);
        if(divide) {
            shape.split(y,bottom,mix);
            if(mix==0) divide=false;
        }
        float f=focus.next();
        if(expand) {
            auto early=shortTail.tick(input,gate);
            float lo=bass.next(),hi=treble.next();
            for(int i=0;i<maxChannels;i++) {
                float delta=(early[i]-low[i])*pole;
                early[i]=hi*early[i]+(lo-hi)*(low[i]+delta);
                low[i]+=2*delta;
                // Replace the coherent part with the same W signal encoded
                // at the starting direction. W itself remains unchanged.
                float aim=direction[i].next();
                if(i<channels) y[i]+=f*(aim*early[0]-early[i]);
            }
            if(f==0) expand=false;
        }
        float swing=width.next(),hz=rate.next();
        if(swing!=0) {
            shape.sway(y,swing*float(std::sin(phase)));
            phase+=2*std::numbers::pi*hz/fs;
            if(phase>=2*std::numbers::pi) phase-=2*std::numbers::pi;
        }
        return y;
    }
};
}
