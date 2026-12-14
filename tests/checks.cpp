#include "acoustic/Return.h"
#include <iostream>
#include <limits>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace sv;
#define CHECK(x) do { if(!(x)){std::cerr<<__LINE__<<" failed: "<<#x<<'\n';std::exit(1);} }while(0)
#include "space.h"
#include "room.h"
#include "materials.h"
#include "physical.h"
#include "onset.h"
#include "evolve.h"
void balancedTest() {
    for(int rate:{44100,48000,96000,192000}) {
        Diffuser d;
        d.prepare(rate);
        Diffuser::Send impulse{};
        impulse[0]=1;
        impulse[16]=-.5f;
        double power=0,early=0;
        int delay=rate/4;
        for(int i=0;i<delay+rate/40+300;i++) {
            d.put(i==0?impulse:Diffuser::Send{});
            auto y=d.get(delay,0,0,1,17);
            if(i<delay) CHECK(y==Diffuser::Send{});
            if(i==delay) CHECK(y[0]!=0);
            if(i>=delay+rate/40) CHECK(std::abs(y[0])<1.e-6);
            CHECK(y[16]==-.5f*y[0] && y[1]==0);
            power+=y[0]*y[0];
            if(i<delay+rate/200) early+=y[0]*y[0];
        }
        CHECK(std::abs(power-1)<1.e-5 && early>.1 && early<.95);
        d.put(impulse);
        CHECK(d.get(0,0,0,0,17)==impulse);
        d.clear();
        for(int i=0;i<rate/40+100;i++) {
            d.put({});
            CHECK(d.get(0,0,0,1,17)==Diffuser::Send{});
        }
    }
}
void freezeTest(int seconds) {
    for(int n:{16,32,64}) {
        Return r;r.prepare(48000);
        Settings p;
        p.lines=n;p.low=1.1f;p.high=.65f;p.movement=.6f;
        r.configure(p);
        for(int t=0;t<12000;t++) r.tick(t==0);
        p.freeze=true;r.configure(p);
        for(int t=0;t<9600;t++) r.tick(0);
        double start=r.energy();
        CHECK(start>0);
        for(int t=0;t<48000*seconds;t++) r.tick(.5f);
        double drift=10*std::log10(r.energy()/start);
        std::cout<<n<<" lines, "<<seconds<<" s freeze drift "<<drift<<" dB"<<std::endl;
        CHECK(std::abs(drift)<.1 && !r.faults.load());
        p.freeze=false;p.mute=true;p.rt=.4f;r.configure(p);
        for(int t=0;t<96000;t++) r.tick(0);
        CHECK(r.energy()<start*1e-12);
        r.clear();CHECK(r.energy()==0);
    }
}
void extended() {
    Return r;
    r.prepare(48000);
    Settings p;
    p.lines=32;p.rt=80;
    r.configure(p);
    for(int t=0;t<48000;t++) r.tick(t==0);
    double start=r.energy();
    for(int t=0;t<48000*40;t++) r.tick(0);
    double db=10*std::log10(r.energy()/start);
    std::cout<<"80 s flat decay, stored energy change over 40 s: "<<db<<" dB"<<std::endl;
    CHECK(std::abs(db+30)<.3);
    r.clear();
    p.rt=2;p.diffusion=.85f;p.movement=.15f;p.high=.65f;
    std::ofstream file("results/v2/freeze.f32",std::ios::binary);
    CHECK(file);
    for(int t=0;t<12*48000;t++) {
        if(t%48000==0) {
            p.freeze=t>=48000 && t<8*48000;
            r.configure(p);
        }
        float x=0;
        if(t<48000) for(double hz:{196.,293.665,369.994,493.883}) {
            double window=std::sin(3.141592653589793*t/48000);
            x+=float(.05*window*window*std::sin(6.283185307179586*hz*t/48000));
        }
        auto y=r.tick(x);
        for(float sign:{1.f,-1.f}) {
            float sample=.5f*(y[0]+.70710678f*(y[3]+sign*y[1]));
            file.write(reinterpret_cast<char*>(&sample),sizeof(sample));
        }
    }
    CHECK(file && !r.faults.load());
}
int main(int argc,char** argv){
    if(argc>1 && std::string(argv[1])=="extended"){extended();return 0;}
    if(argc>1){freezeTest(600);return 0;}
    freezeTest(2);
    balancedTest();
    testOnset();
    evolutionTest();
    materialsTest();
    physicalRoomTest();
    testSpace();
    testRoom();
    for(int n:{16,32,64}) for(int k:{4,9,16,25,36}) {
        Return r;r.prepare(48000);
        Settings p;
        p.lines=n;p.spatial=true;p.width=k;p.diffusion=1;
        p.movement=.3f;p.low=1.2f;p.high=.55f;
        for(int c=0;c<k;c++){
            r.clear();r.configure(p);
            double power=0;
            for(int t=0;t<6500;t++){
                Frame src{};src[c]=t==0;
                auto y=r.tick(0,src);
                for(int i=0;i<maxChannels;i++){
                    if(t<912 || i>=k) CHECK(y[i]==0);
                    power+=y[i]*y[i];
                }
            }
            CHECK(power>1.e-6);
        }
        for(int t=0;t<48000;t++){
            if(t%1601==0){
                p.diffusion=(t/1601)%7<4?1.f:0.f;
                p.lines=16<<((t/1601)%3);
                p.high=t%2?.1f:1.5f;p.low=t%2?2.f:.25f;
                p.rt=t%2?80.f:.15f;p.preMs=t%2?250.f:0.f;
                r.configure(p);
            }
            auto y=r.tick(0,plane(0,1,0));
            for(float v:y) CHECK(std::isfinite(v) && std::abs(v)<100);
        }
        CHECK(!r.faults.load());
    }
    for(int c=0;c<maxChannels;c++){
        Drive x{};x[c]=1;
        auto y=x;transform(y);transform(y);
        CHECK(y[c]==64);
        y[c]=1;CHECK(x==y);
        auto pulse=channelTest(12000*c+500,48000,maxChannels);
        for(int i=0;i<maxChannels;i++) CHECK((pulse[i]!=0)==(i==c));
    }
    CHECK(plane(1,0,0)[3]==1 && plane(-1,0,0)[3]==-1 && plane(0,1,0)[1]==1 && plane(0,0,1)[2]==1);
    for(auto p:{plane(1,0,0),plane(0.6f,0,0.8f),plane(0,0,1)}) for(int n=0;n<=maxOrder;n++) {
        double power=0;
        for(int j=n*n;j<(n+1)*(n+1);j++) power+=p[j]*p[j];
        CHECK(std::abs(power-1)<1.e-5);
    }
    for(int rate:{44100,48000,96000}) for(int width:{4,9,16,25,36}) for(float pre:{0.f,13.f,250.f}) {
        Return a,b;a.prepare(rate);b.prepare(rate);
        Settings p;p.width=width;p.preMs=pre;
        a.configure(p);p.n3d=true;b.configure(p);
        int onset=a.lengths[0]+int(std::round(rate*double(pre)/1000));
        for(int t=0;t<rate;t++){
            if(t%127==0)b.configure(p);
            auto x=a.tick(t==0),y=b.tick(t==0);
            for(int j=0;j<maxChannels;++j) {
                if(j>=width || t<onset) CHECK(x[j]==0 && y[j]==0);
                if(j<width && t==onset) CHECK(x[j]!=0);
                CHECK(std::abs(x[j]/scale(j,false)-y[j])<1.e-6f);
            }
        }
        a.clear();a.configure({});
        for(int j=0;j<rate/10;j++) CHECK(a.tick(0)==Frame{});
    }
    Return r;r.prepare(48000);
    Settings s;
    r.configure(s);
    r.tick(std::numeric_limits<float>::quiet_NaN());
    CHECK(r.faults==1);
    for(int i=0;i<480000;i++){
        if(i%257==0){
            s.rt=i%2?20.f:.15f;s.preMs=i%3?0.f:250.f;s.inputDb=12;
            r.configure(s);
        }
        auto y=r.tick(i<96000?(i%7?4.f:-4.f):0.f);
        for(float v:y) {CHECK(std::isfinite(v)); if(i>470000) CHECK(std::abs(v)<1.e-6f);}
    }
    CHECK(r.faults==1);
    std::cout<<"Transforms, directions, gates, normalization, reset and stress passed\n";
}
