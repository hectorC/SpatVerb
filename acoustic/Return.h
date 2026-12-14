#pragma once
#include "acoustic/EvolvingTail.h"
#include "acoustic/Balanced.h"
#include <atomic>

namespace sv {
// One common FIR for all ACN channels preserves the spatial ratios of each arrival.
class Diffuser {
    // Signed one-based positions from the seed 19 experiment at 48 kHz.
    static constexpr int pattern[]={
        1,-12,-19,-32,36,43,56,57,68,75,81,94,104,111,-115,-125,135,-139,148,-160,
        162,176,182,-188,199,-204,-211,221,232,238,246,253,263,-268,-278,284,-293,-302,
        -307,-320,-322,-329,-342,345,-357,367,-370,380,389,399,-405,-413,-421,428,433,
        448,455,-459,467,-478,-488,493,499,-505,517,-522,533,543,551,-557,-562,574,
        -578,-588,-594,607,-609,623,-627,-636,-644,-650,-663,671,-679,-684,696,701,709,
        717,725,729,743,-749,754,761,776,777,-791,799,-805,-810,-820,-830,833,-844,-852,
        -861,871,877,883,-890,-901,-905,-913,926,-933,937,945,-953,-964,-969,979,989,
        993,-1008,-1010,-1021,1032,1033,1047,1053,1059,1068,1074,-1086,1095,-1097,
        -1105,-1118,-1124,-1136,-1141,-1146,1160,-1168,-1173,1181,1190,1199};
public:
    // Slot zero carries the shared return, slots 1..36 carry ACN during mode crossfades.
    using Send=std::array<float,1+maxChannels>;
private:
    std::vector<Send> buffer;
    Balanced<1+maxChannels> balanced;
    Balanced<1> compact;
    Ramp compactMix;
    float correlation=0;
    double kernelRate=0;
    int pos=0,age=0;
    const Send& read(int lag) const {
        static constexpr Send zero{};
        if(lag>=age) return zero;
        int j=pos-lag;
        return buffer[j<0?j+int(buffer.size()):j];
    }
public:
    void prepare(double fs) {
        if(fs!=kernelRate) {
            auto full=balancedKernel(fs,pattern);
            auto shortIR=balancedKernel(fs*.24,pattern);
            balanced.prepare(full);
            compact.prepare(shortIR);
            correlation=std::inner_product(shortIR.begin(),shortIR.end(),full.begin(),0.f);
            kernelRate=fs;
        }
        buffer.resize(int(fs*.7)+2);
        clear();
    }
    void clear(){pos=0;age=0;balanced.clear();compact.clear();compactMix={};}
    void scale(float factor,bool fresh) {
        compactMix.set(std::clamp((1-factor)/.76f,0.f,1.f),fresh?0:int(kernelRate*.045));
    }
    void put(const Send& x) {
        if(++pos==int(buffer.size())) pos=0;
        if(age<int(buffer.size())) ++age;
        buffer[pos]=x;
    }
    Send get(int lag,int pending,float fade,float amount,int n) {
        Send y=read(lag);
        if(fade>0) {
            const auto& alt=read(pending);
            for(int j=0;j<n;j++) y[j]+=(alt[j]-y[j])*fade;
        }
        bool wasCompact=compactMix.value>0;
        float k=compactMix.next();
        if(wasCompact && k==0) compact.clear();
        float dry=1-amount;
        float g=1/std::sqrt(dry*dry+amount*amount+2*dry*amount*balanced.first());
        for(int j=0;j<n;j++) {
            float wet=balanced.tick(j,y[j]);
            if(j==0 && k>0) {
                // Only mono Physical rooms use the shorter kernel. Normalise
                // both the kernel blend and the user diffusion control.
                float shortWet=compact.tick(0,y[0]);
                float h=1/std::sqrt(1-2*k*(1-k)*(1-correlation));
                wet=h*(wet*(1-k)+shortWet*k);
                float first=h*((1-k)*balanced.first()+k*compact.first());
                float norm=1/std::sqrt(dry*dry+amount*amount+2*dry*amount*first);
                y[j]=(dry*y[j]+amount*wet)*norm;
            }else y[j]=(dry*y[j]+amount*wet)*g;
        }
        return y;
    }
};

class Return {
    std::vector<EvolvingTail> rooms;
    Diffuser diffuser;
    Excitation send;
    Shape shape;
    Room room;
    Ramp dryInput,wetGate,fieldMono,fieldSpatial;
    const Frame front=bearing({1,0,0});
    std::vector<Frame> reflections;
    std::array<Ramp,maxChannels> level,encode;
    Ramp input,wet,density,spatial,memory,injection;
    int lag=0,pending=0,desired=0,fade=0,duration=1;
    int active=0,other=0,cross=0,crossLength=1,index=0,filled=0,hoaHistory=0;
    double fs=48000;
    bool fresh=true;
    float safe(float v) {
        if(std::isfinite(v) && std::abs(v)<=1.e8f) return v;
        ++faults;return 0;
    }
public:
    static constexpr unsigned seed=Network::seed;
    std::array<int,16> lengths{};
    std::atomic<int> faults{0};
    void prepare(double rate) {
        fs=rate;
        duration=int(fs*.025);crossLength=int(fs*.25);
        rooms.resize(3);
        for(int i=0;i<3;i++) rooms[i].prepare(rate,16<<i);
        std::copy_n(rooms[0].lengths().begin(),16,lengths.begin());
        diffuser.prepare(rate);
        send.prepare(rate);
        shape.prepare(rate);
        room.prepare(rate);
        reflections.resize(lengths[0]);
        clear();
    }
    void clear() {
        for(auto& room:rooms) room.clear();
        diffuser.clear();
        send.clear();
        shape.clear();
        room.clear();
        index=filled=cross=hoaHistory=0;
        fresh=true;
    }
    double energy() const {return rooms[active].energy();}
    const auto& delays() const {return rooms[active].lengths();}
    void configure(Settings p) {
        shape.configure(p.space,p.width);
        room.configure(p.room,p.spatial);
        bool linked=p.room.linked && p.room.mode!=0 && !p.spatial;
        if(linked) {
            const auto& model=room.model();
            p.rt=model.seconds[1];
            p.low=model.seconds[0]/p.rt;
            p.high=model.seconds[2]/p.rt;
            p.preMs=model.preMs;
            p.buildupMs=model.buildupMs;
            p.timeScale=model.scale;
        }
        diffuser.scale(p.timeScale,fresh);
        float inputGain=p.mute?0.f:faderGain(p.inputDb);
        dryInput.set(inputGain,fresh?0:int(fs*.015));
        // Match the positioned path's fade when switching reverb models.
        int directRamp=fresh?0:int(fs*.02);
        fieldMono.set(!p.spatial && p.room.mode==0?p.room.directGain():0.f,directRamp);
        fieldSpatial.set(p.spatial?p.room.directGain():0.f,directRamp);
        wetGate.set(p.muteWet?0.f:1.f,fresh?0:int(fs*.02));
        int slow=fresh?0:int(fs*.08),fast=fresh?0:int(fs*.015);
        p.lines=linesFor(p.width,p.lines);
        int target=p.lines==64?2:p.lines==32?1:0;
        if(fresh) active=target;
        else if(target!=active && !cross && !p.freeze) {
            other=target;
            rooms[other].clear();
            cross=crossLength;
        }
        rooms[active].configure(p);
        if(cross) rooms[other].configure(p);
        input.set(p.freeze?0.f:inputGain,fast);
        injection.set(p.freeze?0.f:1.f,fast);
        wet.set(faderGain(p.wetDb),fast);
        spatial.set(p.spatial?1.f:0.f,fast);
        density.set(p.diffusion,slow);
        memory.set(p.memory,slow);
        for(int i=0;i<maxChannels;++i) {
            level[i].set(i<p.width?scale(i,p.n3d):0.f,fast);
            // A unit plane wave has N3D norm sqrt(K).
            encode[i].set(i<p.width?(1.f/std::sqrt(float(p.width)))/scale(i,p.n3d):0.f,fast);
        }
        desired=std::clamp(int(std::round(fs*p.preMs/1000)),0,int(fs*(linked?.7:.25)+.5));
        if(fresh) {lag=pending=desired; fade=0;}
        fresh=false;
    }
    Frame tick(float x,const Frame& channels={}) {
        float in=input.next(), blend=spatial.next(),gate=injection.next();
        Diffuser::Send src{};
        x=safe(x);
        float dry=dryInput.next();
        // Capture input mute and gain at emission. Freeze stops the wet
        // excitation independently, while direct sound keeps playing.
        auto arrived=room.propagate({x*dry,x*in*(1-blend)});
        src[0]=arrived.wet;
        for(int j=0;j<maxChannels;j++) src[1+j]=safe(channels[j])*in*blend*encode[j].next();
        auto late=src;
        late[0]=room.lateInput(src[0]);
        diffuser.put(late);
        if(!fade && lag!=desired) {pending=desired; fade=duration;}
        float amount=density.next();
        if(blend>0) hoaHistory=int(fs*.28)+256;
        int n=hoaHistory>0?1+maxChannels:1;
        if(hoaHistory>0) --hoaHistory;
        auto u=diffuser.get(lag,pending,fade?1.f-float(fade)/duration:0.f,amount,n);
        if(fade && !--fade) lag=pending;
        Drive excitation{};
        Frame early{};
        if(filled==int(reflections.size())) early=reflections[index];
        else ++filled;
        float mem=memory.next();
        for(int i=0;i<maxChannels;i++) {
            float v=n>1?u[1+i]*gate:0;
            reflections[index][i]=v;
            excitation[i]=v;
        }
        if(++index==int(reflections.size())) index=0;
        if(n>1) transform(excitation);
        send.put(u[0],excitation);
        auto y=rooms[active].tick(send,gate,shape);
        if(cross) {
            auto next=rooms[other].tick(send,gate,shape);
            float k=1-float(cross)/crossLength;
            for(int i=0;i<maxChannels;i++) y[i]+=(next[i]-y[i])*k;
            if(!--cross) active=other;
        }
        for(int i=0;i<maxChannels;++i) y[i]+=early[i]*mem;
        float mix=1;
        auto direct=room.process(y,src[0],arrived.direct,mix);
        float mono=x*dry*fieldMono.next(),spatialGain=dry*fieldSpatial.next();
        shape.process(y);
        float w=wet.next()*mix*wetGate.next();
        for(int i=0;i<maxChannels;++i) {
            float factor=level[i].next();
            y[i]=y[i]*(w*factor)+(direct[i]+mono*front[i])*factor;
            // StereoEncoder and incoming ACN already use the output normalization.
            if(spatialGain!=0) y[i]+=safe(channels[i])*spatialGain;
            if(!std::isfinite(y[i])) {++faults;clear();return {};}
        }
        return y;
    }
};
}
