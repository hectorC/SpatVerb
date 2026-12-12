#pragma once
#include "spatial/Field.h"
#include "spatial/Shape.h"
#include "acoustic/Room.h"
#include "acoustic/Onset.h"
#include <numeric>
#include <vector>

namespace sv {
struct Evolution {
    float upper=1,lower=1,expansion=0,azimuth=0,elevation=0,focusTone=0,sway=0,rate=.08f;
};
struct Settings {
    float rt=1.8f, preMs=0, inputDb=0, wetDb=-12;
    bool mute=false, n3d=false;
    int width=16;
    float diffusion=0, low=1, high=1, movement=0, rate=.15f;
    bool freeze=false, spatial=false;
    float memory=.35f;
    int lines=16;
    Space space{};
    RoomSettings room{};
    bool muteWet=false;
    float buildupMs=0,texture=0,modulation=0;
    Evolution evolution{};
};

struct Delay {
    std::vector<float> data;
    int pos=0;
    void init(int n) { data.assign(n,0); pos=0; }
    void push(float v) {data[pos]=v; if(++pos==int(data.size())) pos=0;}
};
struct Absorption {
    Ramp low,mid,high;
    float l=0,h=0;
    void set(double seconds,const Settings& p,int ramp,float fade) {
        auto g=[&](float t){
            double db=-3.*seconds/std::clamp(t,.15f,80.f);
            if(fade>0) db-=seconds/fade;
            return p.freeze?1.f:float(std::pow(10.,db));
        };
        low.set(g(p.rt*p.low),ramp);
        mid.set(g(p.rt),ramp);
        high.set(g(p.rt*p.high),ramp);
    }
    // Parallel bilinear one-poles. Absolute band gains avoid division by tiny loop gains.
    float process(float x,float a,float b) {
        float dl=a*(x-l), dh=b*(x-h);
        float bass=l+dl, treble=h+dh;
        l=bass+dl; h=treble+dh;
        float gl=low.next(), gm=mid.next(), gh=high.next();
        return gh*x+(gm-gh)*treble+(gl-gm)*bass;
    }
};
struct Rotation {
    double x=1,y=0,c=1,s=0;
    void advance(float& a,float& b,float depth) {
        double next=c*x-s*y;
        y=s*x+c*y; x=next;
        float sinAngle=float(y)*depth;
        float cosAngle=std::sqrt(1.f-sinAngle*sinAngle);
        float old=a;
        a=cosAngle*a-sinAngle*b;
        b=sinAngle*old+cosAngle*b;
    }
};

// Shift only the feedback read. First arrivals keep their original timing.
struct Drift {
    double x=1,y=0,c=1,s=0;
    float past=0;
    void prepare(int i,double fs) {
        double phase=i*2.399963229728653;
        double step=6.283185307179586*(.131+.0097*((i*11)%31))/fs;
        x=std::cos(phase);y=std::sin(phase);
        c=std::cos(step);s=std::sin(step);past=0;
    }
    float read(const Delay& d,int age,float r,float amount,const Delay* parent,int parentAge) {
        float before=past;past=r;
        if(amount==0) return r;
        double nx=x*c-y*s;
        y=x*s+y*c;x=nx;
        float offset=amount*float(.5+.5*y);
        int n=int(offset),size=int(d.data.size());
        float t=offset-n;
        auto at=[&](int k) {
            if(k<0) return before;
            int j=d.pos+k;
            if(j>=size) j-=size;
            if(age<size-k) return parent && parentAge>=size-k?parent->data[j]:0.f;
            return d.data[j];
        };
        // Four-point, third-order Lagrange interpolation around [n,n+1].
        float a=at(n-1),b=at(n),c1=at(n+1),e=at(n+2);
        return b+t*((c1-b)+(t-1)*(.5f*(a-2*b+c1)+(t+1)*(e-3*c1+3*b-a)/6));
    }
};

class Network {
    using Vector=std::array<float,64>;
    std::array<Delay,64> line;
    std::array<Absorption,64> loss;
    std::array<Rotation,8> rotations;
    std::array<Drift,32> drift;
    Onset onset;
    Vector inject{},sign{},observe{};
    std::array<int,64> perm{};
    int count=16,age=0,longest=0;
    double fs=48000;
    float a{},b{},norm{},outputGain{};
    Settings previous;
    float lastFade=0;
    bool fresh=true;
    Ramp depth,variation;
    void mix(Vector& v) const {
        for(int step=1;step<count;step*=2)
            for(int start=0;start<count;start+=2*step)
                for(int j=start;j<start+step;j++) {
                    float x=v[j],y=v[j+step];
                    v[j]=x+y; v[j+step]=x-y;
                }
        for(int i=0;i<count;i++) v[i]*=norm;
    }
public:
    static constexpr unsigned seed=0x5A17B001u;
    std::array<int,64> lengths{};
    void prepare(double rate,int size) {
        fs=rate;count=size;norm=1.f/std::sqrt(float(count));
        auto pole=[&](double hz) {
            double t=std::tan(3.141592653589793*std::min(hz,fs*.42)/fs);
            return float(t/(1+t));
        };
        a=pole(250); b=pole(4000);
        unsigned state=seed;
        auto random=[&](){state^=state<<13;state^=state>>17;state^=state<<5;return state;};
        constexpr int ms[]={19,23,26,29,31,34,37,41,44,47,51,54,58,63,68,73};
        // Fixed 48 kHz grids selected by tools/banks.py. Keep the legacy grid exact.
        constexpr int grid32[]={
            912,985,1093,1193,1261,1307,1423,1471,1559,1693,1717,1823,1913,2017,2051,2161,
            2221,2333,2419,2477,2573,2693,2729,2809,2917,3001,3103,3181,3259,3307,3407,3527};
        constexpr int grid64[]={
            912,947,989,1021,1061,1117,1147,1207,1229,1277,1331,1381,1409,1453,1475,1543,
            1553,1607,1663,1681,1747,1781,1831,1847,1883,1933,1997,2039,2053,2089,2137,2179,
            2243,2287,2297,2357,2381,2423,2491,2531,2549,2609,2647,2671,2707,2767,2791,2843,
            2879,2929,2971,3019,3049,3089,3119,3163,3221,3251,3299,3331,3373,3413,3463,3517};
        for(int i=0;i<count;++i) {
            int target=count==16?48*ms[i]:count==32?grid32[i]:grid64[i];
            int n=int(std::round(target*fs/48000));
            if(i) n=std::max(n,lengths[i-1]+1);
            for(;;++n) {
                bool ok=true;
                for(int j=0;j<i && ok;++j) {
                    if(std::gcd(n,lengths[j])!=1) ok=false;
                    if(count==16) for(int k=0;k<i;++k) for(int l=0;l<=k;++l)
                        if(n+lengths[j]==lengths[k]+lengths[l]) ok=false;
                }
                if(ok) break;
            }
            line[i].init(lengths[i]=n);
            perm[i]=i;
            std::swap(perm[i],perm[random()%(i+1)]);
            inject[i]=(random()&1)?norm:-norm;
            sign[i]=(random()&1)?1.f:-1.f;
            observe[i]=(random()&1)?1.f:-1.f;
        }
        longest=lengths[count-1];
        onset.prepare(fs,lengths,count);
        clear();
    }
    void clear() {
        // Age masks old slots until overwritten, including during rapid topology changes.
        age=0;fresh=true;
        for(int i=0;i<count;i++) {
            line[i].pos=0;
            loss[i].l=loss[i].h=0;
        }
        for(auto& r:rotations) r={};
        for(int i=0;i<count/2;i++) drift[i].prepare(i,fs);
    }
    // Copy filter and modulation state only. While filling the new delay
    // lines, read any older samples from the parent before it advances.
    void follow(const Network& parent,bool inherit) {
        age=0;
        drift=parent.drift; rotations=parent.rotations; onset=parent.onset;
        depth=parent.depth; variation=parent.variation;
        previous=parent.previous;lastFade=parent.lastFade;fresh=false;
        if(inherit) loss=parent.loss;
        else for(auto& d:drift) d.past=0;
        for(int i=0;i<count;i++) line[i].pos=parent.line[i].pos;
    }
    void configure(Settings p,float fade=0) {
        int ramp=fresh?0:int(fs*.08);
        if(fresh || fade!=lastFade || previous.rt!=p.rt || previous.low!=p.low || previous.high!=p.high || previous.freeze!=p.freeze)
            for(int i=0;i<count;++i) loss[i].set(lengths[i]/fs,p,(!lastFade && fade>0)?0:ramp,fade);
        outputGain=1.f/(norm*std::sqrt(float(p.width)));
        lastFade=fade;
        depth.set(p.freeze?0.f:.35f*p.movement,ramp);
        variation.set(p.freeze?0.f:float(fs*.0015)*p.modulation,ramp);
        onset.configure(p.buildupMs,p.texture,fresh,p.buildupMs!=previous.buildupMs);
        if(fresh || p.rate!=previous.rate)
            for(int i=0;i<8;i++) {
                double angle=6.283185307179586*p.rate*(.67+.093*i)/fs;
                rotations[i].c=std::cos(angle);
                rotations[i].s=std::sin(angle);
            }
        previous=p;fresh=false;
    }
    double energy() const {
        double total=0;
        for(int i=0;i<count;i++) {
            auto& d=line[i];
            for(int j=0;j<std::min(age,lengths[i]);j++) total+=double(d.data[j])*d.data[j];
        }
        return total;
    }
    Frame tick(const Excitation& excitation,float gate,const Network* parent=nullptr) {
        float amount=variation.next();
        Vector f{},y{};
        for(int i=0;i<count;i++) {
            auto& d=line[i];
            const Delay* old=parent?&parent->line[i]:nullptr;
            int valid=parent?parent->age:0;
            float r=age>=lengths[i]?d.data[d.pos]:valid>=lengths[i]?old->data[d.pos]:0.f;
            y[i]=observe[i]*r;
            if(i%2) r=drift[i/2].read(d,age,r,amount,old,valid);
            f[i]=loss[i].process(r,a,b);
        }
        mix(f);
        float mod=depth.next();
        if(mod!=0) for(int i=0;i<8;i++) rotations[i].advance(f[i],f[count-1-i],mod);
        onset.advance();
        // First K Hadamard rows are the observation basis. Its transpose injects HOA.
        for(int i=0;i<count;i++) {
            float u=onset.read(excitation,i,inject[i],observe[i]*norm)*gate;
            line[i].push(u+sign[i]*f[perm[i]]);
        }
        onset.finish();
        if(age<longest) ++age;
        mix(y);
        Frame out{};
        for(int i=0;i<std::min(count,maxChannels);i++) out[i]=y[i]*outputGain;
        return out;
    }
};
}
