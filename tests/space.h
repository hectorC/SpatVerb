#pragma once
using namespace sv;
static Frame n3d(float x,float y,float z) {
    auto p=plane(x,y,z);
    for(int i=0;i<maxChannels;i++) p[i]/=scale(i,false);
    return p;
}
static double power(const Frame& v,int begin,int end) {
    double e=0;
    for(int i=begin;i<end;i++) e+=v[i]*v[i];
    return e;
}
static void testSpace() {
    for(int k:{4,9,16,25,36}) {
        Shape s;s.prepare(48000);
        auto front=n3d(1,0,0),left=n3d(0,1,0),up=n3d(0,0,1);
        auto direction=[&](Space p,Frame from,Frame expected) {
            s.clear();s.configure(p,k);s.process(from);
            for(int j=0;j<k;j++) CHECK(std::abs(from[j]-expected[j])<1.e-5f);
        };
        direction({.yaw=90},front,left);
        direction({.pitch=90},front,up);
        direction({.roll=90},left,up);
        direction({.yaw=90,.pitch=-90},up,left);
        s.clear();s.configure({.yaw=179},k);
        s.configure({.yaw=-179},k);
        for(int t=0;t<4000;t++) {
            auto p=front;s.process(p);CHECK(p[3]<-1.72f);
        }
        s.clear();s.configure({},k);
        for(int t=0;t<14000;t++) {
            if(t%251==0) s.configure({.yaw=float(t%360-180),.pitch=float(t%317-165),.roll=float(t%223-93)},k);
            auto p=n3d(.36f,.48f,.8f),v=p;
            s.process(v);
            for(int l=0;l*l<k;l++) {
                int b=l*l,e=(l+1)*(l+1);
                CHECK(std::abs(power(p,b,e)-power(v,b,e))<3.e-5);
            }
        }
        auto checkMask=[&](Space p,Frame toward,Frame away) {
            s.clear();s.configure(p,k);
            double energy=0,a=0,b=0;
            for(int i=0;i<k;i++) {
                Frame v{};v[i]=1;s.process(v);
                energy+=power(v,0,k);
                double m=0,n=0;
                for(int j=0;j<k;j++) {m+=v[j]*toward[j];n+=v[j]*away[j];}
                a+=m*m;b+=n*n;
            }
            CHECK(std::abs(energy-k)<.0001);
            CHECK(a>b*1.5);
        };
        checkMask({.focus=100},front,n3d(-1,0,0));
        checkMask({.focus=100,.azimuth=90},left,n3d(0,-1,0));
        checkMask({.height=100},up,n3d(0,0,-1));
        checkMask({.spread=-100},front,up);
        checkMask({.spread=100},up,front);
        checkMask({.focus=100,.yaw=90},left,n3d(0,-1,0));
        // Aiming is silent until focus is raised. Compare diffuse-input
        // energy along the target with total field energy across all orders.
        direction({.azimuth=-147,.elevation=72},left,left);
        auto concentration=[&](Space p,Frame target) {
            s.clear();s.configure(p,k);
            double total=0,toward=0;
            for(int i=0;i<k;++i) {
                Frame v{};v[i]=1;s.process(v);
                total+=power(v,0,k);
                double dot=0;
                for(int j=0;j<k;++j) dot+=v[j]*target[j];
                toward+=dot*dot/k;
            }
            CHECK(std::abs(total-k)<.0001);
            return toward/total;
        };
        double last=0;
        for(float amount:{0.f,25.f,50.f,75.f,100.f}) {
            double now=concentration({.focus=amount,.azimuth=90},left);
            CHECK(now>last+.04 || amount==0);
            last=now;
        }
        CHECK(last>.97);
        CHECK(concentration({.height=100},up)<.65);
        for(float h:{-100.f,100.f}) for(float q:{-100.f,100.f}) {
            CHECK(concentration({.focus=100,.elevation=90,.height=h,.spread=q},up)>.97);
            CHECK(concentration({.focus=100,.azimuth=90,.height=h,.spread=q},left)>.97);
        }
        // The two vertical controls keep their individual direction of action.
        checkMask({.height=100,.spread=100},up,n3d(0,0,-1));
        checkMask({.height=-100,.spread=100},n3d(0,0,-1),up);
        checkMask({.height=100,.spread=-100},front,n3d(0,0,-1));
        s.clear();s.configure({},k);
        s.configure({.focus=100,.azimuth=90},k);
        float previous=0;
        for(int t=0;t<4000;t++){
            Frame mono{};mono[0]=1;s.process(mono);
            CHECK(mono[1]>=previous && mono[1]-previous<.001f);
            previous=mono[1];
        }
        CHECK(previous>1.5f);
        auto colour=[&](Frame src,bool enabled,bool dc){
            s.clear();s.configure({.colour=enabled,.upper=6,.lower=-12},k);
            Frame y{};
            for(int t=0;t<500;t++) {
                y=src;
                if(!dc && t%2==0) for(auto& v:y) v=-v;
                s.process(y);
            }
            if(!enabled) CHECK(src==y);
            return power(y,0,k)/power(src,0,k);
        };
        CHECK(colour(up,true,false)>2);
        CHECK(colour(n3d(0,0,-1),true,false)<.6);
        CHECK(std::abs(colour(up,true,true)-1)<.00001);
        CHECK(colour(up,false,false)==1);
        Return a,b;a.prepare(48000);b.prepare(48000);
        Settings plain;plain.width=k;
        auto shaped=plain;
        shaped.space={90,90,25,-70,50,true,5,-11,70,25,-40};
        a.configure(plain);b.configure(shaped);
        for(int t=0;t<24000;t++){
            auto x=a.tick(t==0),y=b.tick(t==0);
            if(t<912) CHECK(y==Frame{});
            for(int j=k;j<maxChannels;j++) CHECK(y[j]==0);
            if(t==12000) b.configure(plain);
            if(t>16000) CHECK(x==y);
        }
        CHECK(a.energy()==b.energy());
    }
    std::cout<<"Spatial direction, rotation, power, colour and zero residual on reset passed\n";
}
