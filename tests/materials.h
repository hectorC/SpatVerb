void materialsTest() {
    Geometry g;
    g.dimensions={6,6,6};
    g.absorption.fill(20);
    RoomEstimate cube(g);
    CHECK(std::abs(cube.seconds[1]+.161/std::log(.8))<1.e-5);
    g.dimensions={12,12,12};
    CHECK(std::abs(RoomEstimate(g).seconds[1]-2*cube.seconds[1])<1.e-5);
    g.dimensions={12,9,5};
    g.absorption.fill(0);
    CHECK(RoomEstimate(g).seconds[1]==20.f);
    g.absorption[0]=75;
    auto rear=RoomEstimate(g);
    std::swap(g.absorption[0],g.absorption[4]);
    CHECK(RoomEstimate(g).seconds[1]<rear.seconds[1]);
    g.absorption.fill(100);
    CHECK(RoomEstimate(g).silent);
    g.material[3]=6;
    ImageSet images;
    images.build(g,48000);
    CHECK(images.count==1);
    CHECK(std::abs(images.paths[0].bass-std::sqrt(.88/.46))<1.e-5);
    CHECK(images.paths[0].high<.75f*std::sqrt(.24f/.46f));
    CHECK(!RoomEstimate(g).silent);
    for(int rate:{44100,48000,96000}) {
        Return a,b;
        a.prepare(rate);b.prepare(rate);
        Settings p;
        p.room.mode=1;p.room.linked=true;p.room.memory=100;
        p.room.geometry.absorption.fill(100);
        a.configure(p);
        p.room.mode=2;p.room.wet=50;
        b.configure(p);
        for(int i=0;i<rate/4;i++) {
            CHECK(a.tick(i==0)==Frame{});
            auto direct=b.tick(i==0);
            if(i==0) CHECK(direct[0]>0);
            else CHECK(direct==Frame{});
        }
        // Only the far front wall reflects. The late send must wait for
        // that image even when the required delay exceeds 250 ms.
        a.clear();
        p.room.mode=1;p.room.memory=0;p.room.muteEarly=true;
        auto& distant=p.room.geometry;
        distant.dimensions.fill(100);
        distant.source=distant.listener={1,50,50};
        distant.absorption[1]=10;
        RoomEstimate far(distant);
        CHECK(far.preMs>500);
        a.configure(p);
        int start=a.delays()[0]+int(std::round(rate*double(far.preMs)/1000));
        for(int i=0;i<start;i++) CHECK(a.tick(i==0)==Frame{});
        CHECK(a.tick(0)!=Frame{});
        p.room.muteEarly=false;
        p.room.geometry=g;
        p.spatial=true;
        a.clear();b.clear();
        a.configure(p);
        p.room={};
        b.configure(p);
        for(int i=0;i<rate/8;i++) {
            Frame x{};x[3]=float(i==0);
            CHECK(a.tick(0,x)==b.tick(0,x));
        }
        p.spatial=false;p.room.mode=1;
        for(int i=0;i<rate;i++) {
            if(i%251==0) {
                auto& room=p.room.geometry;
                room.dimensions.fill(i%2?100.f:2.f);
                room.material.fill((i/251)%8);
                room.source[0]=float(i%101);
                p.room.linked=i%5!=0;
                p.freeze=i>rate/3 && i<rate/2;
                a.configure(p);
            }
            for(float v:a.tick(i%101==0?.25f:0.f)) CHECK(std::isfinite(v));
        }
        CHECK(a.faults==0);
    }
}
