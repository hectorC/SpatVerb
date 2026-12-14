// Geometry, timing and resonance checks for the native Room controls.
void physicalRoomTest() {
    using namespace sv;
    Geometry cube;
    cube.dimensions.fill(2);
    cube.material.fill(1);
    RoomEstimate small(cube);
    CHECK(small.scale<.25f && small.travelMs>.98f && small.travelMs<1.f);
    auto larger=cube;
    larger.dimensions.fill(6);
    CHECK(RoomEstimate(larger).scale>small.scale*2);

    // Physical room modes are coupled to both positions. Put source and
    // listener near the end of a single reflective axis, then at its node.
    auto axial=cube;
    axial.material={1,1,0,0,0,0};
    axial.absorption.fill(100);
    axial.source[0]=axial.listener[0]=5;
    auto response=[](Geometry g,double hz) {
        AxialModes modes;
        modes.prepare(48000);
        modes.configure(g,100,true,true);
        double real=0,imag=0;
        for(int t=0;t<48000;t++) {
            double y=modes.tick(t==0?1.f:0.f);
            double phase=t*2*std::numbers::pi*hz/48000;
            real+=y*std::cos(phase);imag+=y*std::sin(phase);
        }
        return std::hypot(real,imag);
    };
    CHECK(response(axial,85.75)>1.8 && response(axial,110)<1.1);
    axial.listener[0]=50;
    CHECK(response(axial,85.75)<1.05);
    axial.listener[0]=5;axial.dimensions[0]=2.5;
    CHECK(response(axial,68.6)>1.8 && response(axial,85.75)<1.1);

    Settings p;
    p.room.mode=1;p.room.independent=true;p.room.muteDirect=false;
    p.room.geometry=cube;
    p.lines=32;p.diffusion=1;
    ImageSet images;
    images.build(cube,48000);
    float full=images.paths[0].pressure;
    CHECK(images.direct[0]==1 && full>0);
    auto near=cube;
    near.referenceMetres=.17f;
    images.build(near,48000);
    CHECK(std::abs(images.direct[0]-.5f)<1.e-5f);
    CHECK(std::abs(images.paths[0].pressure/full-.17f)<1.e-5f);

    for(int fs:{44100,48000,96000}) {
        Return a,b;
        a.prepare(fs);b.prepare(fs);
        for(bool physical:{false,true}) {
            p.room.linked=physical;
            p.room.travel=false;
            a.clear();a.configure(p);
            p.room.travel=true;
            b.clear();b.configure(p);
            // The entire response moves together, even with direct enabled.
            int samples=int(std::round(.34*fs/343));
            for(int t=0;t<samples;t++) CHECK(b.tick(t==0)==Frame{});
            for(int t=0;t<fs/10;t++) {
                auto x=a.tick(t==0);
                if(!t) CHECK(x[0]==1);
                CHECK(b.tick(0)==x);
            }
        }
        p.room.travel=false;
        p.room.muteEarly=p.room.muteDirect=true;
        p.room.linked=true;
        a.clear();a.configure(p);
        int onset=a.delays()[0]+int(std::round(small.preMs*.001*fs));
        CHECK(onset>fs*.004 && onset<fs*.005);
        for(int i=0;i<onset;i++) CHECK(a.tick(i==0)==Frame{});
        CHECK(a.tick(0)!=Frame{});
        // Freeze must preserve energy on the shorter loops, even when
        // the user changes the room dimensions during the hold.
        p.freeze=true;
        a.configure(p);
        for(int t=0;t<fs/5;t++) a.tick(0);
        double held=a.energy();
        p.room.geometry=larger;
        a.configure(p);
        for(int t=0;t<fs/4;t++) a.tick(.1f);
        CHECK(held>0 && std::abs(10*std::log10(a.energy()/held))<.005);
        p.freeze=false;
        a.configure(p);
        for(int t=0;t<fs/10;t++) a.tick(0);
        CHECK(a.delays()[0]>2*onset);
        p.room.geometry=cube;
        p.room.linked=false;
        b.clear();b.configure(p);
        CHECK(b.delays()[0]==int(std::round(fs*.019)));
        // Manual and Diffuse Field share the original timing and sound.
        Settings field=p;field.room={};
        a.clear();a.configure(field);
        for(int i=0;i<fs/10;i++) CHECK(a.tick(i==0)==b.tick(i==0));
        p.room.muteEarly=p.room.muteDirect=false;

        // A long path at the far corners of a 100 m cube fits the buffer.
        TravelTime t;t.prepare(fs);
        float ms=float(std::sqrt(3.)*99.9*1000/343);
        t.configure(ms,true);
        int d=int(std::round(ms*.001*fs));
        for(int i=0;i<d;i++) CHECK(t.tick({float(i==0),0}).direct==0);
        CHECK(t.tick({0,0}).direct==1);

        auto muted=p;
        muted.room.travel=true;
        muted.room.geometry.dimensions.fill(100);
        muted.room.geometry.listener.fill(0);
        muted.room.geometry.source.fill(100);
        muted.mute=true;
        a.clear();a.configure(muted);
        CHECK(a.tick(1)==Frame{});
        muted.mute=false;
        a.configure(muted);
        for(int i=0;i<d+fs/12;i++) CHECK(a.tick(0)==Frame{});
    }
    // Exercise the compact FIR when it is shorter than one FFT block.
    Return narrow;
    narrow.prepare(8000);
    p.room.linked=true;
    narrow.configure(p);
    for(int t=0;t<8000;t++) {
        auto y=narrow.tick(t==0);
        for(float v:y) CHECK(std::isfinite(v));
    }
    CHECK(!narrow.faults.load());
    std::cout<<"Physical timing, distance, axial modes and travel time passed\n";
}
