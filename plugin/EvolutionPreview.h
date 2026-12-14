#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

namespace ui {
// One illustrative arrival repeats on the editor clock. Sway has its own
// continuous phase, independent of each arrival and of the audio transport.
struct EvolutionPreview {
    double age=0,cycles=0;
    float duration=0;
    void setDuration(float seconds) {
        if(seconds==duration) return;
        // Continuous automation should not retrigger the example every frame.
        if(duration==0 || seconds==0) age=0;
        else if(age<=duration) age*=seconds/duration;
        else age+=seconds-duration;
        duration=seconds;
    }
    bool advance(double seconds,float angle,float rate,bool frozen) {
        if(frozen || (duration==0 && angle==0)) return false;
        if(duration>0) age=std::fmod(age+seconds,duration+.65);
        if(angle>0) cycles=std::fmod(cycles+seconds*rate,1.);
        return true;
    }
    float swing(float angle) const {
        return angle*float(std::sin(2*std::numbers::pi*cycles));
    }
    float concentration() const {
        if(duration==0) return 0;
        // Hold the diffuse end briefly, then fade in the next example.
        float t=std::clamp(float(age/duration),0.f,1.f);
        float next=std::clamp(float((age-duration-.5)/.15),0.f,1.f);
        return 1-t*t*(3-2*t)+next*next*(3-2*next);
    }
};
}
