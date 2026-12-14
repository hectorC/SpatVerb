#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace sv {
using Position=std::array<float,3>;
using Bands=std::array<float,3>; // low, mid, high
// Illustrative energy absorption, shared by the image paths and room estimate.
// Slot 0 uses the individual broadband absorption slider instead.
struct Material {
    const char* name;
    Bands absorption;
};
inline constexpr Material materials[]={
    {"Custom",{}},
    {"Concrete",{.02f,.035f,.06f}},
    {"Glass",{.20f,.055f,.035f}},
    {"Wood",{.16f,.10f,.08f}},
    {"Plaster",{.09f,.065f,.07f}},
    {"Carpet",{.06f,.32f,.68f}},
    {"Curtain",{.12f,.54f,.76f}},
    {"Acoustic panel",{.42f,.78f,.88f}}
};

struct Geometry {
    Position dimensions{12,9,5}; // metres, +X front, +Y left, +Z up
    Position source{67,50,32},listener{50,50,32}; // percent from rear, right and floor
    std::array<float,6> absorption{25,25,25,25,15,45}; // rear, front, right, left, floor, ceiling
    int order=2;
    float damping=25;
    std::array<int,6> material{};
    float referenceMetres=1;
    float attenuation(double metres) const {
        double ref=std::clamp(double(referenceMetres),.1,10.);
        return float(ref/std::max(ref,metres));
    }
    bool operator==(const Geometry&) const = default;
    Bands coefficients(int wall) const {
        int i=material[wall];
        if(i>0 && i<int(std::size(materials))) return materials[i].absorption;
        float a=float(std::clamp(absorption[wall]*.01,0.,1.));
        return {a,a,a};
    }
    void positions(Position& size,Position& src,Position& ear) const {
        for(int i=0;i<3;i++) {
            size[i]=std::clamp(dimensions[i],2.f,100.f);
            src[i]=std::clamp(source[i]*.01f*size[i],.05f,size[i]-.05f);
            ear[i]=std::clamp(listener[i]*.01f*size[i],.05f,size[i]-.05f);
        }
    }
};

struct RoomEstimate {
    Bands seconds{},send{};
    float preMs=0,buildupMs=0,scale=1,travelMs=0;
    bool silent=false;
    explicit RoomEstimate(const Geometry& g) {
        Position size,src,ear;
        g.positions(size,src,ear);
        double volume=double(size[0])*size[1]*size[2];
        double area=0,direct2=0,extra=1.e9;
        std::array<double,3> energy{};
        for(int axis=0;axis<3;axis++) {
            double d=src[axis]-ear[axis];
            direct2+=d*d;
            double face=volume/size[axis];
            for(int side=0;side<2;side++) {
                auto a=g.coefficients(2*axis+side);
                area+=face;
                for(int b=0;b<3;b++) energy[b]+=face*(1.-a[b]);
                if(a[1]<1) {
                    // Squared image distance minus squared direct distance.
                    double wall=side?size[axis]:0;
                    extra=std::min(extra,4*(src[axis]-wall)*(ear[axis]-wall));
                }
            }
        }
        silent=energy[1]==0;
        double path=4*volume/area;
        double hf=1-std::clamp(g.damping*.01,0.,1.);
        // Match the extra high-frequency pressure loss of an average image hit.
        energy[2]*=hf*hf*std::exp(-.006*path);
        for(int b=0;b<3;b++) {
            double reflected=std::clamp(energy[b]/area,0.,1.);
            // Eyring estimate with finite design limits at both endpoints.
            double loss=-std::log(std::clamp(reflected,1.e-12,1.-1.e-12));
            seconds[b]=float(std::clamp(.161*volume/(area*loss),.15,20.));
            // Approximate two bounces of pressure loss ahead of the feedback.
            send[b]=float(reflected*std::min(1.4,4./path));
        }
        double first=silent?0:std::sqrt(direct2+extra)-std::sqrt(direct2);
        travelMs=float(std::sqrt(direct2)*1000/343);
        // One mean free flight sets the shortest loop in compact rooms.
        // Keep enough delay diversity in the smallest rooms. Start the tail
        // between early bounces, accounting for the loop's own transit time.
        scale=float(std::clamp(path*1000/(343*19),.24,1.));
        preMs=float(std::clamp((first+.5*path)*1000/343-19*scale,0.,700.));
        buildupMs=float(path*1000/343);
    }
};
}
