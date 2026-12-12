#pragma once
static void testRoom() {
    using namespace sv;
    Geometry g;
    g.dimensions={10,8,6};g.source={70,50,50};g.listener={50,50,50};
    g.absorption.fill(0);
    ImageSet set;
    for(int i=1;i<=3;i++) {
        g.order=i; set.build(g,48000);
        CHECK(set.count==(i==1?6:i==2?24:62));
        for(int j=0;j<set.count;j++) {
            auto& p=set.paths[j];
            CHECK(p.delay>=1 && p.fraction>=0 && p.fraction<1);
        }
    }
    for(int wall=0;wall<6;wall++) {
        g.absorption.fill(100);
        g.absorption[wall]=75;
        set.build(g,48000);
        CHECK(set.count==1);
        auto& p=set.paths[0];
        double d=wall==0?12:wall==1?8:wall<4?std::sqrt(68.):std::sqrt(40.);
        int acn=wall<2?3:wall<4?1:2;
        CHECK(p.direction[acn]*(wall%2==0?-1:1)>1);
        CHECK(std::abs(p.delay+p.fraction-(d-2)*48000/343)<.001);
        CHECK(std::abs(p.pressure-.5/d)<1.e-6);
    }
    g.absorption.fill(100);g.absorption[1]=75;
    Settings s;s.room.mode=1;s.room.geometry=g;
    s.room.muteLate=true;s.room.earlyDb=s.wetDb=0;
    for(int rate:{44100,48000,96000}) for(int width:{4,9,16,25,36}) {
        s.width=width;
        Return r;r.prepare(rate);r.configure(s);
        // x=7 reflected in x=10 arrives from x=13. Listener at x=5.
        int onset=int(6.*rate/343.);
        double integral=0;
        for(int j=0;j<rate/10;j++) {
            auto y=r.tick(j==0);
            if(j<onset) CHECK(y==Frame{});
            if(j==onset) CHECK(y[0]>0);
            CHECK(std::abs(y[3]-y[0])<1.e-6);
            for(int c=width;c<maxChannels;c++) CHECK(y[c]==0);
            integral+=y[0];
        }
        CHECK(std::abs(integral-.0625)<1.e-5);
        r.clear();r.configure(s);
        for(int j=0;j<rate/10;j++) CHECK(r.tick(0)==Frame{});
    }
    Return r;r.prepare(48000);
    auto first=[&](){r.clear();r.configure(s);return r.tick(1);};
    s.room.mode=2;s.room.wet=0;s.space.yaw=90;
    auto dry=first();
    CHECK(std::abs(dry[0]-.5f)<1.e-6 && std::abs(dry[3]-.5f)<1.e-6 && dry[1]==0);
    for(int i=0;i<8000;i++) CHECK(r.tick(0)==Frame{});
    s.room.wet=50;CHECK(std::abs(first()[0]-.25f)<1.e-6);
    s.room.wet=100;CHECK(first()==Frame{});
    s.room.mode=1;s.room.wet=0;CHECK(first()==Frame{});
    s.room.geometry.absorption.fill(100);CHECK(first()==Frame{});
    for(int i=0;i<10000;i++) CHECK(r.tick(0)==Frame{});
    s.room.memory=100;CHECK(first()==Frame{});
    double sum=0;
    for(int i=1;i<10000;i++) {
        auto y=r.tick(0);
        if(i<576 || i>6720) CHECK(y==Frame{});
        sum+=y[0]*y[0];
    }
    CHECK(std::abs(sum-.25)<.0001);
    s.room.mode=2;s.room.geometry.source=s.room.geometry.listener;
    CHECK(first()[0]==1);
    s.spatial=true;
    CHECK(first()==Frame{}); // HOA can never activate dry passthrough
    s.spatial=false;s.room.mode=1;s.room.memory=0;s.room.geometry.absorption.fill(10);
    s.room.geometry.source={100,0,0};s.room.geometry.listener={0,100,100};
    s.room.geometry.dimensions={100,100,100};
    CHECK(first()==Frame{});
    for(int i=0;i<100000;i++) {
        if(i%127==0 && i>62000) {
            s.room.geometry.source[0]=float(i%101);
            s.room.geometry.listener[1]=float(100-i%101);
            s.room.geometry.order=1+i%3;
            r.configure(s);
        }
        auto y=r.tick(.01f);
        for(float x:y) CHECK(std::isfinite(x) && std::abs(x)<5.f);
    }
    CHECK(!r.faults.load());
    std::cout<<"Room images, gain, timing, memory, send rejection, insert endpoints and automation passed\n";
}
