#pragma once
#include "../acoustic/Materials.h"
#include <span>
#include <vector>

namespace ui {

// Values are in editor units. A room with zero manual seconds takes its
// decay from the geometry and materials. Hybrid rooms use a designed tail.
struct FactorySound {
    const char* name;
    const char* description;
    float seconds,preMs,bass,treble;
    struct Setting {const char* id; float value;};
    std::vector<Setting> edits;
    struct Room {
        sv::Position metres;
        std::array<int,6> materials; // rear, front, right, left, floor, ceiling
        float distance,damping,modes,earlyDb=-6;
    } room{};
    bool hasRoom() const {return room.metres[0]>0;}
    bool physical() const {return hasRoom() && seconds==0;}
    float time() const {
        if(!physical()) return seconds;
        sv::Geometry g;
        g.dimensions=room.metres;
        g.material=room.materials;
        return sv::RoomEstimate(g).seconds[1];
    }
};

inline const FactorySound physicalSounds[]={
    // Film & Dialogue
    {"Close Dialogue","Short, soft reflections for close speech",0,0,1,1,
        {{"motion",0},{"diffuse",90}},{{3.8f,3.1f,2.6f},{6,7,4,4,5,3},1.1f,15,12}},
    {"Living Room","Warm interior for conversation and Foley",0,0,1,1,
        {{"motion",3},{"diffuse",91}},{{5.8f,4.4f,2.8f},{6,4,3,4,5,3},1.7f,10,25}},
    {"Narrow Corridor","Hard side reflections for footsteps",0,0,1,1,
        {{"motion",2},{"diffuse",74},{"texture",12},{"spread",-28}},{{9,2.4f,3.1f},{3,4,3,4,3,1},2.8f,6,35}},
    {"Concrete Stairwell","Vertical reflections and a bright tail",0,0,1,1,
        {{"motion",0},{"diffuse",83},{"spread",34}},{{5,3.8f,9},{4,1,4,1,3,1},1.8f,5,45}},
    {"Parking Garage","Low ceiling and a dark, wide decay",0,0,1,1,
        {{"lateDb",3},{"diffuse",87},{"spread",-47},{"motion",4}},{{22,16,3.1f},{7,1,1,6,1,1},3,18,58,-3}},
    {"Glass Atrium","Tall public space with a clear onset",0,0,1,1,
        {{"lateDb",6},{"motion",6},{"height",18}},{{32,21,14},{6,2,3,6,3,1},4,5,14,0}},
    {"Distant Exterior","Late, muted reflections near ear level",.84f,78,.82f,.31f,
        {{"lateDb",1},{"buildup",34},{"diffuse",61},{"spread",-76},{"texture",20},{"motion",0}}},
    {"Offscreen Tension","A dark tail that lingers behind you",4.8f,42,1.43f,.25f,
        {{"lateDb",-2},{"bias",36},{"azimuth",180},{"buildup",110},{"motion",22},{"height",-20}}},

    {"Studio Dialogue","Short, dry tail for voice matching",.32f,5,.78f,.44f,
        {{"lateDb",2},{"motion",0},{"diffuse",96},{"bias",17},{"memory",53}}},
    {"Quiet Interior","Soft background for close dialogue",.66f,10,1.16f,.38f,
        {{"lateDb",2},{"motion",4},{"diffuse",92},{"buildup",16},{"spread",-19}}},
    {"Crowd Bed","Wide ambience with a clear centre",1.28f,17,.76f,.62f,
        {{"motion",12},{"buildup",40},{"spread",-54},{"memory",59}}},
    {"Distant Voices","Long, dark return for offscreen voices",3.15f,107,1.21f,.26f,
        {{"motion",10},{"buildup",94},{"diffuse",91},{"spread",-12}}},

    // Music
    {"Drum Ambience","A short room sound for drums and loops",.39f,3,.67f,.87f,
        {{"lateDb",2},{"diffuse",82},{"motion",0},{"texture",8},{"spread",-32}}},
    {"Snare Plate","Fast, dense reflections with a bright top",.94f,11,.64f,1.04f,
        {{"motion",8},{"modulation",3},{"buildup",8}}},
    {"Vocal Plate","Clear consonants and a smooth sustain",1.65f,46,.72f,.78f,
        {{"motion",21},{"speed",.23f},{"modulation",6},{"buildup",31}}},
    {"Wood Chamber","Warm early reflections for acoustic parts",0,0,1,1,
        {{"lateDb",3},{"diffuse",94},{"motion",7}},{{16,11,6},{6,3,6,4,3,3},2.4f,8,18,-3}},
    {"Surround Hall","Balanced ensemble space with a soft onset",1.9f,18,1.1f,.65f,
        {{"buildup",26},{"motion",15}}},
    {"String Hall","Long low mids and a gentle high roll-off",2.85f,28,1.23f,.56f,
        {{"buildup",62},{"motion",14},{"modulation",4},{"spread",-15}}},
    {"Synth Wash","Slow onset with audible pitch drift",5.2f,52,.91f,.89f,
        {{"lateDb",-3},{"buildup",185},{"modulation",38},{"motion",46},{"speed",.34f}}},
    {"Cathedral","Deep bass sustain for choir and organ",8.4f,71,1.32f,.49f,
        {{"lateDb",-5},{"buildup",118},{"motion",8},{"upperTime",1.16f},{"height",12}}},

    {"Live Room","Fast wall returns for a rhythm section",0,0,1,1,
        {{"lateDb",2},{"motion",3},{"diffuse",84},{"roomMemory",19}},{{7,5,3.6f},{7,3,3,6,3,7},1.6f,6,16,-3}},
    {"Scoring Stage","Broad early reflections for ensembles",0,0,1,1,
        {{"lateDb",5},{"motion",8},{"bounces",2}},{{26,18,9},{6,3,3,4,3,7},3.8f,5,9,2}},
    {"Guitar Chamber","Distinct side returns with a short tail",1.25f,9,.88f,.68f,
        {{"lateDb",-2},{"motion",7},{"diffuse",70},{"bounces",2},{"texture",11}},{{6,4,3.4f},{4,3,4,4,3,4},1.8f,10,0,-9}},
    {"Piano Hall","Sustained mids with clear note attacks",2.34f,39,.91f,.57f,
        {{"lateDb",-1},{"motion",6},{"buildup",34},{"bounces",2}},{{21,14,8},{6,3,3,3,3,4},3,8,0,-7}},

};

inline const FactorySound experimentalSounds[]={
    {"Side to Side","A focused tail sweeps across the front",4.6f,12,1,.78f,
        {{"lateDb",-4},{"expansion",89},{"sway",85},{"swayRate",.23f},{"motion",8}}},
    {"Rising Field","Starts below and decays more slowly above",6,19,1,.63f,
        {{"lateDb",-4},{"expansion",32},{"startEl",-63},{"upperTime",1.6f},{"lowerTime",.52f},{"buildup",35}}},
    {"Split Spectrum","Bright attacks on the left, diffuse bass",3.6f,6,1.1f,.97f,
        {{"lateDb",-4},{"expansion",78},{"startAz",90},{"focusTone",100},{"motion",4}}},
    {"Rear to Front","Starts behind and settles towards the front",5.8f,24,1.04f,.69f,
        {{"lateDb",-4},{"expansion",50},{"startAz",180},{"bias",35},{"buildup",34}}},
    {"Vertical Contrast","Bright overhead and darker underneath",7.5f,32,1,.9f,
        {{"lateDb",-7},{"colour",1},{"upper",4},{"lower",-11},{"spread",69},{"motion",20}}},
    {"Scattered Pulses","Sparse, grainy repeats for short sounds",2.6f,92,.81f,.82f,
        {{"lateDb",-1},{"diffuse",36},{"texture",88},{"buildup",310},{"motion",0},{"modulation",7}}},
    {"Drifting Mass","Slow pitch movement across a wide arc",14,66,1.12f,.76f,
        {{"lateDb",-6},{"motion",76},{"speed",.29f},{"modulation",55},{"buildup",290},{"expansion",73},{"sway",139},{"swayRate",.06f}}},
    {"Suspended Field","Long, gently moving layers for drones",30,45,1,.8f,
        {{"lateDb",-9},{"motion",40},{"buildup",210},{"texture",32},{"modulation",18}}},
    {"Bass Chamber","Resonant concrete cube, low focus",0,0,1,1,
        {{"diffuse",48},{"bounces",2},{"height",-43},{"motion",0},{"sx",86},{"sy",13},{"ly",19}},
        {{3,3,3},{1,1,1,1,1,1},1,26,97,-9}},
    {"Impossible Room","Tiny room opening into a long decay",18,37,1.26f,.51f,
        {{"lateDb",-7},{"buildup",240},{"upperTime",1.42f},{"lowerTime",.78f},{"motion",37},{"modulation",21}},
        {{2.8f,2.5f,2.4f},{2,4,3,2,3,4},.9f,7,0,-17}},
    {"Moving Corridor","Side echoes and a swinging low tail",6.7f,16,1.21f,.55f,
        {{"lateDb",-5},{"expansion",87},{"focusTone",-87},{"sway",110},{"swayRate",.31f},{"bounces",2},{"texture",22}},
        {{28,3,3.4f},{1,6,4,4,1,3},3.4f,6,0,-11}},
    {"Inverted Tower","High reflections, long decay below",11,64,.86f,.74f,
        {{"lateDb",-6},{"upperTime",.4f},{"lowerTime",1.75f},{"expansion",18},{"startEl",69},{"buildup",120},
         {"sz",72},{"roomMemory",33},{"bounces",2},{"motion",35}},
        {{7,6,17},{1,2,1,2,3,1},1.5f,9,0,-8}}
};
struct PresetCategory {
    const char* name;
    std::span<const FactorySound> sounds;
};
inline constexpr PresetCategory presetCategories[]={
    {"Physical",physicalSounds},
    {"Experimental",experimentalSounds}
};
}
