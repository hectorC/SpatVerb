#pragma once
#include "spatial/Field.h"
#include <vector>

namespace sv {
using Position=std::array<float,3>;
struct Geometry {
    Position dimensions{12,9,5}; // metres, +X front, +Y left, +Z up
    Position source{67,50,32},listener{50,50,32}; // percent from rear, right and floor
    std::array<float,6> absorption{25,25,25,25,15,45}; // rear, front, right, left, floor, ceiling
    int order=2;
    float damping=25;
    bool operator==(const Geometry&) const = default;
};
struct RoomSettings {
    int mode=0; // Shared, Room Send, Room Insert
    Geometry geometry{};
    float earlyDb=-12,lateDb=0,memory=0,wet=100;
    bool muteEarly=false,muteLate=false;
};
inline double distance(const Position& v) {
    return std::sqrt(double(v[0])*v[0]+double(v[1])*v[1]+double(v[2])*v[2]);
}
inline Frame bearing(Position delta) {
    auto d=distance(delta);
    if(d<1.e-5) return {1}; // undefined direction at coincidence
    auto p=plane(float(delta[0]/d),float(delta[1]/d),float(delta[2]/d));
    for(int i=1;i<16;i++) p[i]/=scale(i,false);
    return p;
}

struct Image {
    Frame direction{};
    int delay=0;
    float fraction=0,pressure=0,high=0;
};
struct ImageSet {
    std::array<Image,62> paths{};
    int count=0;
    Frame direct{};
    double directMetres=0;
    void build(const Geometry& g,double fs) {
        Position size{},src{},ear{},delta{};
        for(int i=0;i<3;i++) {
            size[i]=std::clamp(g.dimensions[i],2.f,100.f);
            src[i]=std::clamp(g.source[i]*.01f*size[i],.05f,size[i]-.05f);
            ear[i]=std::clamp(g.listener[i]*.01f*size[i],.05f,size[i]-.05f);
            delta[i]=src[i]-ear[i];
        }
        double reference=distance(delta);
        directMetres=reference;
        direct=bearing(delta);
        for(float& v:direct) v/=float(std::max(1.,reference));
        count=0;
        int limit=std::clamp(g.order,1,3);
        // Integer tile indices count wall hits. The physical tile is excluded.
        for(int x=-limit;x<=limit;x++) for(int y=-limit;y<=limit;y++)
        for(int z=-limit;z<=limit;z++) {
            int bounces=std::abs(x)+std::abs(y)+std::abs(z);
            if(bounces==0 || bounces>limit) continue;
            int tile[]={x,y,z};
            double energy=1;
            for(int i=0;i<3;i++) {
                int n=tile[i];
                float offset=n%2==0?src[i]:size[i]-src[i];
                delta[i]=n*size[i]+offset-ear[i];
                for(int j=0;j<std::abs(n);j++) {
                    int wall=i*2+((n>0)^(j%2!=0));
                    energy*=1-std::clamp(g.absorption[wall]*.01,0.,1.);
                }
            }
            if(energy==0) continue;
            Image& path=paths[count++];
            double d=distance(delta);
            double samples=std::max(1.,(d-reference)*fs/343.);
            path.delay=int(samples);
            path.fraction=float(samples-path.delay);
            path.direction=bearing(delta);
            path.pressure=float(std::sqrt(energy)/std::max(1.,d));
            // The high band receives extra loss per bounce and per metre.
            path.high=float(std::pow(1.-std::clamp(g.damping*.01,0.,1.),bounces)*std::exp(-.003*d));
        }
    }
};

class Room {
    struct Sample {float raw=0,low=0;};
    std::vector<Sample> buffer;
    std::array<ImageSet,3> sets{};
    Geometry previous{};
    double rate=48000;
    float pole=0,filtered=0;
    int index=0,age=0,current=0,next=1,queued=2,fade=0,duration=1;
    bool pending=false,fresh=true,insert=false,enabled=false;
    Ramp early,late,memory,mix;
    struct Tap {int offset;float gain;};
    std::array<Tap,128> taps{};
    Sample read(int lag) const {
        if(lag>age) return {};
        int pos=index-lag;
        return buffer[pos<0?pos+int(buffer.size()):pos];
    }
    void render(const ImageSet& set,Frame& y,Frame& direct,float gain,float onset,float dry) const {
        for(int i=0;i<set.count;i++) {
            auto& p=set.paths[i];
            auto a=read(p.delay),b=read(p.delay+1);
            float full=a.raw+p.fraction*(b.raw-a.raw);
            float low=a.low+p.fraction*(b.low-a.low);
            float v=(low+p.high*(full-low))*p.pressure*gain;
            for(int j=0;j<16;j++) y[j]+=v*p.direction[j];
        }
        for(int j=0;j<16;j++) {
            y[j]+=onset*set.direct[j];
            direct[j]+=dry*set.direct[j];
        }
    }
    void startTransition() {
        std::swap(next,queued);
        pending=false;
        fade=duration;
    }
public:
    void prepare(double fs) {
        rate=fs;duration=std::max(1,int(.03*fs));
        // Third-order images span at most sqrt(4^2+1^2+1^2) * 100 metres.
        buffer.resize(int(fs*1.25)+4);
        pole=float(1-std::exp(-6.283185307179586*3500/fs));
        unsigned seed=0x245c9u;
        float power=0;
        for(int i=0;i<int(taps.size());i++) {
            seed=1664525u*seed+1013904223u;
            float ms=12+i+float(seed&65535)/65536;
            float g=(seed>>31?1.f:-1.f)*std::exp(-(ms-12)/26);
            taps[i]={int(std::round(ms*.001*fs)),g};
            power+=g*g;
        }
        for(auto& t:taps) t.gain/=std::sqrt(power);
        clear();
    }
    void clear() {
        index=age=fade=0;pending=false;filtered=0;fresh=true;enabled=insert=false;
    }
    void configure(RoomSettings p,bool hoa) {
        bool on=p.mode!=0 && !hoa;
        insert=on && p.mode==2;
        int n=fresh?0:int(rate*.02);
        early.set(on && !p.muteEarly?gain(p.earlyDb):0.f,n);
        memory.set(on && !p.muteEarly?p.memory*.01f:0.f,n);
        late.set(on?(p.muteLate?0.f:gain(p.lateDb)):1.f,n);
        mix.set(insert?p.wet*.01f:1.f,insert?n:0);
        if(on && !enabled) {
            age=fade=0;pending=false;filtered=0;
            sets[current].build(p.geometry,rate);
            previous=p.geometry;
        } else if(on && !(p.geometry==previous)) {
            // Coalesce automation into the spare bank while two taps crossfade.
            sets[queued].build(p.geometry,rate);
            previous=p.geometry;
            pending=true;
            if(!fade) startTransition();
        }
        enabled=on;fresh=false;
    }
    // Direct is kept outside wet shaping and wet trim. Send modes never return it.
    Frame process(Frame& y,float input,float dryInput,float& wetMix) {
        Frame direct{};
        float tail=late.next(),g=early.next(),m=memory.next();
        wetMix=mix.next();
        if(tail!=1) for(auto& v:y) v*=tail;
        if(!enabled && g==0) return direct;
        filtered+=pole*(input-filtered);
        buffer[index]={input,filtered};
        float onset=0;
        if(m!=0) for(auto t:taps) onset+=read(t.offset).raw*t.gain;
        float dry=insert?dryInput*(1-wetMix):0;
        float k=float(fade)/duration;
        if(!fade) k=1;
        render(sets[current],y,direct,g*k,g*m*onset*k,dry*k);
        if(fade) {
            render(sets[next],y,direct,g*(1-k),g*m*onset*(1-k),dry*(1-k));
            if(!--fade) {
                std::swap(current,next);
                if(pending) startTransition();
            }
        }
        if(++index==int(buffer.size())) index=0;
        age=std::min(age+1,int(buffer.size())-1);
        return direct;
    }
};
}
