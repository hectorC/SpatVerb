#pragma once
#include "spatial/Field.h"
#include <numbers>

namespace sv {
// Percentages, degrees and dB at the parameter boundary. Internally N3D.
struct Space {
    float envelopment=100, bias=0, azimuth=0, elevation=0;
    float height=0, spread=0;
    bool colour=false;
    float upper=0,lower=0;
    float yaw=0,pitch=0,roll=0;
    bool operator==(const Space&) const = default;
};

class Shape {
    using Matrix=std::array<Frame,maxChannels>;
    static constexpr float rad=std::numbers::pi_v<float>/180;
    struct Axis {
        Matrix basis{},inverse{};
    };
    Axis pitchAxis{},rollAxis{};
    Matrix X{},Y{},Z{},latitude{},hemisphere{};
    Frame history{};
    float pole=0;
    int samples=0,width=0;
    Space previous{};
    bool fresh=true;
    std::array<Ramp,5> weight{};
    Ramp colourMean,colourDelta;

    struct Angle {
        Ramp angle{};
        float goal=0;
        void set(float degrees,int count) {
            if(!count) {goal=degrees;angle.set(degrees,0);return;}
            if(goal==degrees) return;
            goal=degrees;
            // Rebase before taking the shortest arc across the azimuth seam.
            angle.value=degrees+std::remainder(angle.value-degrees,360.f);
            angle.target=angle.value;
            angle.remaining=0;
            angle.set(degrees,count);
        }
    };
    Angle yaw,pitch,roll;

    static Frame multiply(const Matrix& m,const Frame& x,int k) {
        Frame y{};
        for(int i=0;i<k;++i)
            for(int j=0;j<k;++j) y[i]+=m[i][j]*x[j];
        return y;
    }
    static void turn(Frame& f,int k,float angle) {
        if(angle==0) return;
        float c=std::cos(rad*angle),s=std::sin(rad*angle);
        float cm=c,sm=s;
        int order=orderFor(k);
        for(int m=1;m<=order;m++) {
            for(int l=m;l<=order;l++) {
                int mid=l*(l+1);
                float left=f[mid-m],front=f[mid+m];
                f[mid-m]=cm*left+sm*front;
                f[mid+m]=cm*front-sm*left;
            }
            float tmp=cm*c-sm*s;
            sm=sm*c+cm*s; cm=tmp;
        }
    }
    static void turn(Frame& f,int k,float angle,const Axis& a) {
        if(angle==0) return;
        Frame t=multiply(a.inverse,f,k);
        turn(t,k,angle);
        auto y=multiply(a.basis,t,k);
        std::copy_n(y.begin(),k,f.begin());
    }
    static void axisEntry(Axis& axis,int i,int j,float v) {
        axis.basis[i][j]+=v;
        axis.inverse[j][i]+=v;
    }
    static void tidy(Matrix& m) {
        for(auto& row:m) for(auto& v:row) if(std::abs(v)<1.e-6f) v=0;
    }
    void tables() {
        // Degree 13 covers two fifth-order fields and the cubic vertical mask.
        constexpr double nodes[]={0,.4058451513773972,-.4058451513773972,.7415311855993944,
            -.7415311855993944,.9491079123427585,-.9491079123427585};
        constexpr double weights[]={.4179591836734694,.3818300505051189,.3818300505051189,
            .2797053914892766,.2797053914892766,.1294849661688697,.1294849661688697};
        X={};Y={};Z={};latitude={};hemisphere={};pitchAxis={};rollAxis={};
        for(int a=0;a<7;a++) for(int b=0;b<14;b++) {
            double az=2*std::numbers::pi*b/14;
            double r=std::sqrt(1-nodes[a]*nodes[a]);
            float x=float(r*std::cos(az)),y=float(r*std::sin(az)),z=float(nodes[a]);
            auto p=plane(x,y,z),rx=plane(x,-z,y),ry=plane(z,y,-x);
            for(int i=0;i<maxChannels;i++) for(int j=0;j<maxChannels;j++) {
                float w=float(weights[a]/28)*p[j]/(scale(i,false)*scale(j,false));
                float v=w*p[i];
                X[i][j]+=v*x;Y[i][j]+=v*y;Z[i][j]+=v*z;
                // Complementary cubic elevation masks, smooth at both poles.
                hemisphere[i][j]+=.5f*v*z*(3-z*z);
                latitude[i][j]+=v*(z*z-1.f/3);
                // Rx(+90) maps +Z to -Y, Ry(+90) maps +Z to +X.
                if(scale(i,false)==scale(j,false)) {
                    axisEntry(pitchAxis,i,j,w*rx[i]);
                    axisEntry(rollAxis,i,j,w*ry[i]);
                }
            }
        }
        for(auto m:{&X,&Y,&Z,&latitude,&hemisphere,&pitchAxis.basis,&pitchAxis.inverse,&rollAxis.basis,&rollAxis.inverse})
            tidy(*m);
    }

public:
    void prepare(double fs) {
        tables();
        samples=int(.08*fs);
        double g=std::tan(std::numbers::pi*std::min(2500./fs,.4));
        pole=float(g/(1+g));
        clear();
    }
    void clear() {history={};fresh=true;}
    void configure(const Space& p,int k) {
        if(!fresh && previous==p && k==width) return;
        int n=fresh?0:samples;
        if(k!=width) std::fill(history.begin()+4,history.end(),0.f);
        width=k;previous=p;fresh=false;
        float horizontal=p.bias*.01f*std::cos(p.elevation*rad);
        float dx=1-p.envelopment*.01f+horizontal*std::cos(p.azimuth*rad);
        float dy=horizontal*std::sin(p.azimuth*rad);
        float dz=p.height*.01f+p.bias*.01f*std::sin(p.elevation*rad);
        float q=p.spread*.01f*(p.spread<0?1.5f:3.f);
        // Bound the negative excursion of the mask and match mean power for a
        // diffuse N3D input. This is independent of the actual programme level.
        float bound=std::sqrt(dx*dx+dy*dy+dz*dz)+std::abs(p.spread*.01f);
        float strength=.98f/std::max(1.f,bound);
        dx*=strength;dy*=strength;dz*=strength;q*=strength;
        double norm=0;
        for(int i=0;i<k;i++) for(int j=0;j<k;j++) {
            float m=(i==j?1.f:0.f)+dx*X[i][j]+dy*Y[i][j]+dz*Z[i][j]+q*latitude[i][j];
            norm+=m*m;
        }
        float compensation=float(std::sqrt(k/norm));
        std::array<float,5> w{1,dx,dy,dz,q};
        for(int i=0;i<5;i++) weight[i].set(compensation*w[i],n);
        float up=p.colour?gain(p.upper):1,down=p.colour?gain(p.lower):1;
        colourMean.set(.5f*(up+down)-1,n);
        colourDelta.set(.5f*(up-down),n);
        yaw.set(p.yaw,n); pitch.set(p.pitch,n); roll.set(p.roll,n);
    }
    void split(Frame& upper,const Frame& lower,float blend) const {
        Frame difference{};
        for(int i=0;i<width;i++) difference[i]=lower[i]-upper[i];
        auto vertical=multiply(hemisphere,difference,width);
        for(int i=0;i<width;i++) upper[i]+=.5f*blend*(difference[i]-vertical[i]);
    }
    void sway(Frame& x,float angle) const {turn(x,width,angle);}
    void process(Frame& x) {
        int k=width;
        float a=weight[0].next(),b=weight[1].next(),c=weight[2].next();
        float d=weight[3].next(),e=weight[4].next();
        if(a!=1 || b!=0 || c!=0 || d!=0 || e!=0) {
            Frame source=x;
            for(int i=0;i<k;i++) {
                float sum=a*source[i];
                for(int j=0;j<k;j++)
                    sum+=source[j]*(b*X[i][j]+c*Y[i][j]+d*Z[i][j]+e*latitude[i][j]);
                x[i]=sum;
            }
        }
        // Keep the crossover warm even in bypass. No colour path re-enters the FDN.
        float mean=colourMean.next(),delta=colourDelta.next();
        Frame high{};
        for(int j=0;j<k;j++) {
            float v=(x[j]-history[j])*pole;
            high[j]=x[j]-(history[j]+v);
            history[j]+=2*v;
        }
        if(mean!=0 || delta!=0) {
            auto vertical=multiply(Z,high,k);
            for(int j=0;j<k;j++) x[j]+=mean*high[j]+delta*vertical[j];
        }
        turn(x,k,roll.angle.next(),rollAxis);
        turn(x,k,pitch.angle.next(),pitchAxis);
        turn(x,k,yaw.angle.next());
    }
};
}
