#include "acoustic/Return.h"
#include <fstream>
#include <iostream>
#include <chrono>
#include <memory>
#include <string>
#include <stdexcept>
using namespace sv;
using Clock=std::chrono::steady_clock;
void bench(bool quality=false,bool spatial=false,bool room=false,bool onset=false,bool evolve=false,bool formats=false) {
    Settings settings;
    if(formats) std::cout<<"order,";
    if(quality) std::cout<<"lines,input,";
    std::cout<<"rate,block,instances,p99_ms,worst_ms,checksum\n";
    for(int mode=0;mode<(formats?2*maxOrder:quality?6:1);mode++){
    if(quality) {
        settings.lines=16<<(mode/2);
        if(formats) {
            settings.width=channelsFor(1+mode/2);
            settings.lines=linesFor(settings.width,32);
        }
        settings.spatial=mode%2; settings.diffusion=1; settings.low=1.1f;
        settings.high=.42f; settings.movement=.15f;
        if(evolve) settings.evolution={1.5f,.65f,.65f,60,15,55,70,.13f};
        if(onset) {settings.buildupMs=210;settings.texture=.32f;settings.modulation=.18f;}
        if(spatial) settings.space={80,80,90,30,25,-20,true,3,-9,45,30,-60};
        if(room) {
            settings.spatial=false;
            settings.room.mode=1;
            settings.room.linked=true;
            settings.room.geometry.material={1,2,3,4,5,6};
            settings.room.memory=100;
            settings.room.geometry.order=mode%2?3:1;
        }
    }
    for(int rate:{44100,48000,96000}) for(int block:{0,32,64,127,128,257,512,1024,2048})
    for(int instances:{1,4,8}) {
        if(quality && (rate!=48000 || block!=128)) continue;
        if(formats && instances>1) continue;
        std::vector<Return> rooms(instances);
        for(auto& room:rooms) room.prepare(rate);
        std::vector<double> times;
        double checksum=0;
        int runs=block<=128?1000:200;
        for(int n=-100;n<runs;++n) {
            auto start=Clock::now();
            for(auto& room:rooms) {
                room.configure(settings);
                for(int j=0;j<block;++j) checksum+=room.tick(j==0?0.01f:0.f,j==0?plane(.36f,.48f,.8f):Frame{})[j%settings.width];
            }
            auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            if(n>=0) times.push_back(ms);
        }
        std::sort(times.begin(),times.end());
        if(formats) std::cout<<orderFor(settings.width)<<',';
        if(quality) std::cout<<settings.lines<<','<<(room?(mode%2?"room3":"room1"):settings.spatial?"HOA":"mono")<<',';
        std::cout<<rate<<','<<block<<','<<instances<<','<<times[runs*99/100-1]<<','<<times.back()<<','<<checksum<<'\n';
    }
    }
}
int main(int argc,char** argv) try {
    if(argc==2 && std::string(argv[1])=="format-profile") {bench(true,false,false,false,false,true);return 0;}
    if(argc==2 && std::string(argv[1])=="evolve-profile") {bench(true,false,false,false,true);return 0;}
    if(argc==2 && std::string(argv[1])=="onset-profile") {bench(true,false,false,true);return 0;}
    if(argc==2 && std::string(argv[1])=="room-profile") {bench(true,true,true);return 0;}
    if(argc==2 && std::string(argv[1])=="space-profile") {bench(true,true);return 0;}
    if(argc==2 && std::string(argv[1])=="profile") {bench(true);return 0;}
    if(argc==2 && std::string(argv[1])=="bench") {bench();return 0;}
    Settings s;
    if(argc>=17 && std::string(argv[argc-8])=="--materials") {
        s.room.linked=std::stoi(argv[argc-7])!=0;
        for(int i=0;i<6;i++) {
            int m=std::stoi(argv[argc-6+i]);
            if(m<0 || m>=int(std::size(materials))) throw std::runtime_error("Unknown material");
            s.room.geometry.material[i]=m;
        }
        argc-=8;
    }
    if(argc>=10 && std::string(argv[argc-9])=="--evolve") {
        auto read=[&](int offset,float lo,float hi){
            float v=std::stof(argv[argc-9+offset]);
            if(!(v>=lo && v<=hi)) throw std::runtime_error("Invalid evolution setting");
            return v;
        };
        s.evolution={read(1,.25f,2),read(2,.25f,2),read(3,0,5),read(4,-180,180),
                     read(5,-90,90),read(6,-100,100),read(7,0,180),read(8,.01f,.5f)};
        argc-=9;
    }
    if(argc>=5 && std::string(argv[argc-4])=="--onset") {
        s.buildupMs=std::stof(argv[argc-3]);
        s.texture=std::stof(argv[argc-2]);
        s.modulation=std::stof(argv[argc-1]);
        if(!(s.buildupMs>=0 && s.buildupMs<=500 && s.texture>=0 && s.texture<=1 &&
             s.modulation>=0 && s.modulation<=1)) throw std::runtime_error("Invalid onset setting");
        argc-=4;
    }
    if(argc!=9 && argc!=17 && argc!=29 && argc!=53) throw std::runtime_error("probe in.f32 out.f32 rate rt preMs wetDb width block [lines diffusion low high motion speed hoa memory [envelopment bias az el height spread colour upper lower yaw pitch roll [24 room parameters]]] [--onset ms texture modulation] [--evolve upper lower seconds az el tone width rate] [--materials link rear front right left floor ceiling] | bench");
    std::ifstream in(argv[1],std::ios::binary);
    int rate=std::stoi(argv[3]),block=std::stoi(argv[8]);
    s.rt=std::stof(argv[4]);s.preMs=std::stof(argv[5]);s.wetDb=std::stof(argv[6]);s.width=std::stoi(argv[7]);
    if(argc>=17) {
        s.lines=std::stoi(argv[9]);s.diffusion=std::stof(argv[10]);
        s.low=std::stof(argv[11]);s.high=std::stof(argv[12]);s.movement=std::stof(argv[13]);
        s.rate=std::stof(argv[14]);s.spatial=std::stoi(argv[15])!=0;s.memory=std::stof(argv[16]);
    }
    if(argc>=29) {
        auto arg=[&](int i,float lo,float hi) {
            float v=std::stof(argv[i]);
            if(!(v>=lo && v<=hi)) throw std::runtime_error("Invalid spatial setting");
            return v;
        };
        s.space={arg(17,0,100),arg(18,0,100),arg(19,-180,180),arg(20,-90,90),arg(21,-100,100),arg(22,-100,100),
            arg(23,0,1)>.5f,arg(24,-12,6),arg(25,-12,6),arg(26,-180,180),arg(27,-180,180),arg(28,-180,180)};
        if(argc==53) {
            auto& p=s.room;
            p.mode=int(arg(29,0,2));p.wet=arg(30,0,100);
            p.earlyDb=arg(31,-60,6);p.muteEarly=arg(32,0,1)>.5f;
            p.lateDb=arg(33,-60,6);p.muteLate=arg(34,0,1)>.5f;
            p.memory=arg(35,0,100);
            auto& g=p.geometry;
            g.order=int(arg(36,1,3));g.damping=arg(37,0,100);
            for(int j=0;j<3;j++) {
                g.dimensions[j]=arg(38+j,2,100);
                g.source[j]=arg(41+j,0,100);g.listener[j]=arg(44+j,0,100);
            }
            for(int j=0;j<6;j++) g.absorption[j]=arg(47+j,0,100);
        }
    }
    if(!in || rate<8000 || rate>384000 || block<1 || block>65536 ||
       !(s.rt>=.15f && s.rt<=80 && s.preMs>=0 && s.preMs<=250 && s.wetDb>=-60 && s.wetDb<=12)
       || !(s.diffusion>=0 && s.diffusion<=1 && s.low>=.25 && s.low<=2 && s.high>=.1f && s.high<=1.5f &&
         s.movement>=0 && s.movement<=1 && s.rate>=.02f && s.rate<=1 && s.memory>=0 && s.memory<=1)
       || (s.lines!=16 && s.lines!=32 && s.lines!=64)
       || (s.width!=channelsFor(orderFor(s.width)))) throw std::runtime_error("Invalid input or settings");
    std::ofstream out(argv[2],std::ios::binary);
    s.lines=linesFor(s.width,s.lines);
    Return reverb;
    reverb.prepare(rate);
    reverb.configure(s);
    if(s.room.linked && s.room.mode && !s.spatial) {
        RoomEstimate estimate(s.room.geometry);
        std::cout<<"{\"bands\":["<<estimate.seconds[0]<<","<<estimate.seconds[1]<<","<<estimate.seconds[2]
                 <<"],\"pre\":"<<estimate.preMs<<",\"buildup\":"<<estimate.buildupMs<<"}\n";
    }
    std::cout<<"{\"seed\":"<<Return::seed<<",\"samples\":[";
    for(int i=0;i<s.lines;++i) std::cout<<(i?",":"")<<reverb.delays()[i];
    std::cout<<"]}\n";
    int channels=s.spatial?s.width:1;
    std::vector<float> data(block*channels);
    while(in.read(reinterpret_cast<char*>(data.data()),data.size()*sizeof(float)) || in.gcount()) {
        if(in.gcount()%(channels*sizeof(float))) throw std::runtime_error("Incomplete frame");
        reverb.configure(s);
        for(int i=0;i<int(in.gcount()/sizeof(float));i+=channels){
            Frame src{};
            if(s.spatial) std::copy_n(&data[i],channels,src.begin());
            Frame y=reverb.tick(data[i],src);
            out.write(reinterpret_cast<const char*>(y.data()),s.width*sizeof(float));
        }
    }
    out.flush();
    return !out || in.bad() || reverb.faults.load()!=0;
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}

