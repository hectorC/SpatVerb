void testOnset() {
    for(int fs:{44100,48000,96000}) {
        Return engine;
        engine.prepare(fs);
        Settings s;
        s.diffusion=1;s.rt=2.4f;s.high=.42f;s.low=1.1f;
        for(int lines:{16,32,64}) {
            s.lines=lines;s.texture=.37f;s.buildupMs=500;s.modulation=1;
            s.spatial=lines!=32;s.freeze=false;
            s.preMs=25;
            s.memory=0;
            engine.clear();engine.configure(s);
            double sum=0;
            for(int i=0;i<fs;i++) {
                Frame x{};x[0]=float(i==0);
                auto y=engine.tick(x[0],x);
                if(i<engine.delays()[0]+int(std::round(fs*.025))) CHECK(y==Frame{});
                for(auto v:y) sum+=v*v;
            }
            CHECK(sum>0 && sum<2);
            s.freeze=true;engine.configure(s);
            for(int i=0;i<fs/4;i++) engine.tick(0);
            double initial=engine.energy();
            for(int i=0;i<fs;i++) engine.tick(.5f,plane(1,0,0));
            CHECK(initial>0 && std::abs(10*std::log10(engine.energy()/initial))<.005);
            engine.clear();s.freeze=false;
            for(int i=0;i<fs;i++) {
                if(i%223==0) {
                    s.texture=i%2?1.f:0.f;
                    s.modulation=i%2?0.f:1.f;
                    s.buildupMs=i%2?500.f:0.f;
                    engine.configure(s);
                }
                CHECK(engine.tick(0)==Frame{});
            }
        }
        CHECK(engine.faults.load()==0);
    }
    // Each impulse must produce the same delayed buildup at any transport time.
    Return a,b;
    a.prepare(48000);b.prepare(48000);
    Settings s;s.diffusion=1;s.lines=32;s.buildupMs=440;s.texture=.4f;
    a.configure(s);b.configure(s);
    for(int t=0;t<60231;t++) b.tick(0);
    for(int t=0;t<48000;t++) CHECK(a.tick(t==0)==b.tick(t==0));
    for(int t=0;t<96000;t++) {
        if(t%127==0) {
            s.texture=(t%101)*.01f;s.modulation=t%2?1.f:0.f;s.buildupMs=float(t%501);
            s.spatial=(t/2500)%2;
            a.configure(s);
        }
        float x=.05f*std::sin(t*.063f);
        Frame in{};in[0]=x;
        for(auto v:a.tick(x,in)) CHECK(std::isfinite(v) && std::abs(v)<2.f);
    }
    CHECK(a.faults.load()==0);
    std::cout<<"Buildup, texture, feedback modulation, freeze and reset passed\n";
}
