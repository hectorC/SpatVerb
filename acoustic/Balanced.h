#pragma once
#include "core/Mix.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

namespace sv {
// Radix-2 transform shared by the offline kernel design and streaming FIR.
// Tables and all delay storage are allocated in prepare().
template<class T> class DiffusionFFT {
    using Bin=std::complex<T>;
    std::vector<Bin> roots;
    std::vector<int> reversal;
public:
    void prepare(int n) {
        roots.resize(n/2);
        reversal.resize(n);
        for(int i=0;i<n/2;++i)
            roots[i]=std::polar(T(1),T(-2*std::numbers::pi*i/n));
        for(int i=0;i<n;++i)
            reversal[i]=(reversal[i/2]>>1)|((i&1)*(n/2));
    }
    void run(Bin* x,bool inverse=false) const {
        int n=int(reversal.size());
        for(int i=0;i<n;i++) if(i<reversal[i]) std::swap(x[i],x[reversal[i]]);
        for(int m=1;m<n;m*=2) {
            int step=n/(2*m);
            for(int i=0;i<n;i+=2*m) for(int j=0;j<m;j++) {
                auto w=roots[j*step];
                auto v=x[i+j+m]*(inverse?std::conj(w):w);
                x[i+j+m]=x[i+j]-v;
                x[i+j]+=v;
            }
        }
        if(inverse) for(int i=0;i<n;i++) x[i]*=T(1)/n;
    }
};

// Reproduce audition B at 48 kHz. At other rates project the same seeded
// arrivals onto a flat magnitude response at the native sample rate.
inline std::vector<float> balancedKernel(double fs,const int (&pattern)[150]) {
    int length=int(std::round(fs*.025));
    int fade=int(std::round(fs/480.));
    int size=int(std::bit_ceil(unsigned(length*6)));
    DiffusionFFT<double> fft;
    fft.prepare(size);
    std::vector<std::complex<double>> x(size);
    double power=0;
    for(int tap:pattern) power+=std::exp(-(std::abs(tap)-1)/300.);
    for(int tap:pattern) {
        int i=std::abs(tap)-1;
        int j=std::min(length-1,int(std::round(i*fs/48000)));
        x[j]+=.85*std::copysign(std::exp(-i/600.),tap)/std::sqrt(power);
    }
    x[0]+=.15;
    std::vector<double> taper(fade);
    for(int i=0;i<fade;++i) {
        double c=std::cos(.5*std::numbers::pi*i/(fade-1));
        taper[i]=c*c;
    }
    for(int iteration=0;iteration<90;iteration++) {
        fft.run(x.data());
        for(auto& v:x) v/=std::max(1.e-9,std::abs(v));
        fft.run(x.data(),true);
        for(int i=0;i<length;i++) x[i]=x[i].real();
        for(int i=0;i<fade;i++) x[length-fade+i]*=taper[i];
        std::fill(x.begin()+length,x.end(),0.);
    }
    power=0;
    for(int i=0;i<length;i++) power+=std::norm(x[i]);
    std::vector<float> kernel(length);
    for(int i=0;i<length;i++) kernel[i]=float(x[i].real()/std::sqrt(power));
    return kernel;
}

template<int channelsCount> class Balanced {
    // The first block runs directly. Its duration pays for the next
    // overlap-add block, so no latency or host block alignment is needed.
    static constexpr int block=64;
    using Spectrum=std::array<std::complex<float>,2*block>;
    DiffusionFFT<float> fft;
    std::vector<Spectrum> filters;
    std::array<float,block> head{};
    struct Channel {
        std::array<float,2*block> recent{};
        std::array<float,block> tail{},overlap{};
        std::vector<Spectrum> history;
        int cursor=0,valid=0,remaining=0,offset=0;
        void clear() {
            valid=remaining=cursor=offset=0;
            recent.fill(0);tail.fill(0);overlap.fill(0);
        }
    };
    std::array<Channel,channelsCount> channels;
    void advance(Channel& c) const {
        auto& current=c.history[c.cursor];
        for(int j=0;j<block;j++) {
            current[j]=c.recent[block-1-j];
            current[j+block]=0;
        }
        fft.run(current.data());
        Spectrum sum{};
        int count=int(filters.size());
        c.valid=std::min(count,c.valid+1);
        int index=c.cursor;
        for(int k=0;k<c.valid;k++) {
            auto& input=c.history[index];
            for(int j=0;j<2*block;++j) sum[j]+=input[j]*filters[k][j];
            if(--index<0) index=count-1;
        }
        if(++c.cursor==count) c.cursor=0;
        fft.run(sum.data(),true);
        for(int j=0;j<block;j++) {
            c.tail[j]=sum[j].real()+c.overlap[j];
            c.overlap[j]=sum[j+block].real();
        }
    }
public:
    void prepare(const std::vector<float>& h) {
        fft.prepare(2*block);
        // Compact-room kernels at low sample rates can fit in the head.
        head.fill(0);
        std::copy_n(h.begin(),std::min(h.size(),size_t(block)),head.begin());
        filters.assign(std::max(size_t(1),(h.size()-1)/block),{});
        for(size_t i=block;i<h.size();i++) filters[i/block-1][i%block]=h[i];
        for(auto& f:filters) fft.run(f.data());
        for(auto& c:channels) c.history.resize(filters.size());
        clear();
    }
    float first() const {return head[0];}
    void clear(){for(auto& c:channels)c.clear();}
    float tick(int index,float input) {
        Channel& c=channels[index];
        if(input!=0) c.remaining=int(filters.size()+2)*block;
        else if(!c.remaining) return 0;
        int pos=block-1-c.offset;
        c.recent[pos]=c.recent[pos+block]=input;
        float value=c.tail[c.offset];
        for(int j=0;j<block;j++) value+=head[j]*c.recent[pos+j];
        if(++c.offset==block) {
            c.offset=0;
            advance(c);
        }
        if(!--c.remaining) c.clear();
        return value;
    }
};
}
