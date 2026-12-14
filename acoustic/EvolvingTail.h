#pragma once
#include "acoustic/Network.h"

namespace sv {
// Each active decay has a phase-aligned focus path when expansion is on.
// Only the primary network runs with neutral settings.
class EvolvingTail {
    Network upper,lower,shortTail,shortLower;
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
        return upper.energy()+(divide?lower.energy():0)+(expand?shortTail.energy()+(divide?shortLower.energy():0):0);
    }
    void prepare(double sampleRate,int size) {
        fs=sampleRate;
        for(auto* n:{&upper,&lower,&shortTail,&shortLower}) n->prepare(fs,size);
        double c=std::tan(std::numbers::pi*1500/fs);
        pole=float(c/(1+c));
        clear();
    }
    void clear() {
        upper.clear();lower.clear();shortTail.clear();shortLower.clear();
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
            if(expand) shortLower.follow(shortTail,true);
            divide=true;
        }
        if(divide) {
            p.rt=rt*e.lower;
            lower.configure(p);
        }
        float seconds=e.expansionSeconds(rt);
        focus.set(seconds>0?1.f:0.f,samples);
        if(seconds>0) {
            lastTime=seconds;
            if(!expand) {
                if(!fresh) {
                    shortTail.clear();
                    shortTail.follow(upper,false);
                    if(divide) {
                        shortLower.clear();
                        shortLower.follow(lower,false);
                    }
                }
                low={};expand=true;
            }
        }
        if(expand) {
            // Match both decay envelopes. The shorter hemisphere must not
            // determine how quickly the longer one loses its direction.
            if(divide) {
                p.rt=rt*e.lower;
                shortLower.configure(p,lastTime);
            }
            p.rt=rt*e.upper;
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
        if(divide) shape.split(y,bottom,mix);
        float f=focus.next();
        if(expand) {
            if(divide) bottom=shortLower.tick(input,gate,&shortTail);
            auto early=shortTail.tick(input,gate);
            if(divide) shape.split(early,bottom,mix);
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
        if(mix==0) divide=false;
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
