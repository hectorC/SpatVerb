void evolutionTest() {
    Evolution timing{1.36f,.74f,50};
    CHECK(std::abs(timing.expansionSeconds(1)-.68f)<1.e-6f);
    std::swap(timing.upper,timing.lower);
    CHECK(std::abs(timing.expansionSeconds(2)-1.36f)<1.e-6f);
    CHECK(timing.expansionSeconds(80)==40);
    CHECK(timing.expansionSeconds(.05f)==.075f);
    timing.expansionPercent=0;
    CHECK(timing.expansionSeconds(2)==0);

    // Compare opposing virtual cardioids a quarter of the way through
    // each tail. The focus should scale with time even for unequal decays.
    auto contrast=[](float rt,float above,float below,float percent){
        Return tail;tail.prepare(48000);
        Settings p;p.lines=32;p.rt=rt;p.diffusion=1;p.low=1.1f;p.high=.42f;
        p.evolution={above,below,percent,90};
        tail.configure(p);
        double left=0,right=0;
        auto span=rt*std::max(above,below)*48000;
        for(int i=0;i<912+.29f*span;i++) {
            auto y=tail.tick(i==0);
            if(i<912+.21f*span) continue;
            left+=(y[0]+y[1])*(y[0]+y[1]);
            right+=(y[0]-y[1])*(y[0]-y[1]);
        }
        return 10*std::log10(left/right);
    };
    for(float rt:{.4f,2.4f}) {
        double neutral=contrast(rt,1,1,0);
        double fast=contrast(rt,1,1,25);
        double medium=contrast(rt,1,1,50);
        double slow=contrast(rt,1,1,100);
        CHECK(std::abs(neutral)<1.5 && fast>neutral+1 && medium>fast+2 && slow>medium+3);
        CHECK(medium>5 && medium<10);
    }
    CHECK(contrast(1,1.36f,.74f,100)>10);
    CHECK(contrast(1,.74f,1.36f,100)>10);
    for(int width:{4,9,16,25,36}) {
        Return ref,changed;
        ref.prepare(48000);changed.prepare(48000);
        Settings p;
        p.diffusion=1;p.lines=32;p.width=width;p.rt=2.4f;p.movement=.15f;
        ref.configure(p);
        p.evolution={1,1,65,90,0,0,0,.08f};
        changed.configure(p);
        double early=0,error=0;
        for(int i=0;i<12000;i++) {
            auto a=ref.tick(i==0),b=changed.tick(i==0);
            CHECK(a[0]==b[0]);
            if(i<912) CHECK(b==Frame{});
            for(int j=width;j<maxChannels;j++) CHECK(b[j]==0);
            if(i>=912 && i<1800) {
                early+=b[0]*b[0];
                error+=(b[1]-b[0])*(b[1]-b[0])+b[2]*b[2]+b[3]*b[3];
            }
        }
        CHECK(early>0 && error<early*.01);
        for(int sign:{1,-1}) {
            changed.clear();
            p.evolution={sign>0?1.6f:.55f,sign>0?.55f:1.6f};
            changed.configure(p);
            double up=0,down=0;
            for(int i=0;i<55000;i++) {
                auto b=changed.tick(i==0);
                if(i<35000) continue;
                up+=(b[0]+b[2])*(b[0]+b[2]);
                down+=(b[0]-b[2])*(b[0]-b[2]);
            }
            CHECK(sign>0?up>down*1.5:down>up*1.5);
        }
    }
    Return r;
    r.prepare(44100);
    Settings p;
    p.spatial=true;p.lines=64;p.rt=8;p.modulation=.18f;p.movement=.25f;
    p.buildupMs=210;p.texture=.3f;p.diffusion=1;
    for(int i=0;i<90000;i++) {
        if(i%701==0) {
            p.width=channelsFor(1+(i/701)%5);
            p.evolution=i/701%3?Evolution{1.7f,.25f,60,65,30,-90,75,.17f}:Evolution{};
            r.configure(p);
        }
        Frame input{};
        input[i%p.width]=.02f;
        for(float v:r.tick(0,input)) CHECK(std::isfinite(v) && std::abs(v)<1);
    }
    p.evolution={1.7f,.25f,60,65,30,-90,75,.17f};
    p.freeze=true;
    r.configure(p);
    for(int t=0;t<20000;t++) r.tick(0);
    double initial=r.energy();
    for(int t=0;t<44100;t++) r.tick(1);
    CHECK(initial>0 && std::abs(10*std::log10(r.energy()/initial))<.005);
    r.clear();p.freeze=false;r.configure(p);
    for(int t=0;t<44100;t++) CHECK(r.tick(0)==Frame{});
    CHECK(!r.faults.load());
    std::cout<<"Vertical decay, expansion, automation and freeze passed\n";
}
