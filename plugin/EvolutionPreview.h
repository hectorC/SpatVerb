#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace ui {
// One illustrative arrival repeats on the editor clock. Sway has its own
// continuous phase, independent of each arrival and of the audio transport.
struct EvolutionPreview {
    double age=0,cycles=0;
    float duration=0,span=0,above=0,below=0;
    void setDuration(float seconds,float upper=0,float lower=0) {
        // Audition a new start immediately when enabling Expansion during a
        // long vertical decay. Keep the Sway phase continuous.
        if(duration==0 && seconds>0) age=0;
        above=upper;
        below=lower;
        duration=seconds;
        // Unequal vertical decays keep changing after expansion finishes.
        float length=upper==lower?seconds:std::max(upper,lower);
        if(length==span) return;
        if(span==0 || length==0) age=0;
        else if(age<=span) age*=length/span;
        else age+=length-span;
        span=length;
    }
    bool advance(double seconds,float angle,float rate,bool frozen) {
        if(frozen || (span==0 && angle==0)) return false;
        if(span>0) age=std::fmod(age+seconds,span+.65);
        if(angle>0) cycles=std::fmod(cycles+seconds*rate,1.);
        return true;
    }
    float swing(float angle) const {
        return angle*float(std::sin(2*std::numbers::pi*cycles));
    }
    float restart() const {
        // Hold the end briefly, then fade in the next example.
        float t=std::clamp(float((age-span-.5)/.15),0.f,1.f);
        return t*t*(3-2*t);
    }
    float concentration() const {
        if(duration==0) return 0;
        float t=std::clamp(float(age/duration),0.f,1.f);
        return 1-t*t*(3-2*t)+restart();
    }
    float verticalContrast() const {
        if(above==below) return 0;
        // Relative midrange energy. Keep the longer hemisphere visible.
        double loss=6*std::min(age,double(span))*std::abs(1/above-1/below);
        float contrast=float(1-std::pow(10.,-loss))*(1-restart());
        return above>below?contrast:-contrast;
    }
};

// A directional illustration for one arrival, independent of the audio buffer.
// Sway moves the initial focus. Space then shapes that field and blends in
// its own stationary focus. The renderer rotates the entire result last.
struct SpatialImage {
    using Direction=std::array<float,3>; // front, left, up
    static constexpr float rad=std::numbers::pi_v<float>/180;
    static Direction aim(float az,float el){
        float horizontal=std::abs(el)==90?0.f:std::cos(el*rad);
        return {horizontal*std::cos(az*rad),horizontal*std::sin(az*rad),std::sin(el*rad)};
    }
    static float lobe(const Direction& direction,const Direction& point){
        float dot=std::clamp(direction[0]*point[0]+direction[1]*point[1]+direction[2]*point[2],0.f,1.f);
        dot*=dot;dot*=dot;
        return dot*dot;
    }
    Direction start,focus;
    float expansion,vertical,blend,height,latitude,bound;
    SpatialImage(const EvolutionPreview& motion,float swing,float startAz,float startEl,float focusTone,
                 float amount,float azimuth,float elevation,float balance,float spread)
        :start(aim(startAz+swing,startEl)),focus(aim(azimuth,elevation)),
         vertical(motion.verticalContrast()),height(.0098f*balance),
         latitude(.0098f*spread*(spread<0?1.5f:3.f)),
         bound((1+std::abs(height))*(1+std::max(-latitude/3,2*latitude/3))){
        // Average the bass and treble contributions for a broadband example.
        float partial=1-std::abs(focusTone)*.01f;
        float initial=std::sin(motion.concentration()*82*rad);
        expansion=initial*initial*.5f*(1+partial*partial);
        blend=std::sin(amount*.01f*82*rad);
        blend*=blend;
    }
    float energy(const Direction& p) const {
        float z=p[2];
        float decay=1-std::abs(vertical)*.5f+vertical*z*.5f;
        float evolving=(1-expansion)*decay+expansion*lobe(start,p);
        float balance=(1+height*z)*(1+latitude*(z*z-1.f/3))/bound;
        return (1-blend)*evolving*balance+blend*lobe(focus,p);
    }
};
}
