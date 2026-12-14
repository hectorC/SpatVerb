#include <juce_audio_processors/juce_audio_processors.h>
#include "acoustic/Return.h"

using namespace juce;
static bool isGainFader(const String& id){
    return id=="trim" || id=="wet" || id=="directDb" || id=="earlyDb" || id=="lateDb";
}
static float parseGain(const String& text){
    if(text.contains(String::fromUTF8("∞")) || text.containsIgnoreCase("-inf"))
        return sv::gainFloor;
    return text.replace(String::fromUTF8("−"),"-").getFloatValue();
}
struct WorkspaceSession;
class Processor final : public AudioProcessor {
    using State=AudioProcessorValueTreeState;
    static constexpr const char* materialIds[]={"rearMat","frontMat","rightMat","leftMat","floorMat","ceilingMat"};
    static State::ParameterLayout layout() {
        State::ParameterLayout list;
        auto number=[&](String id,String name,float min,float max,float initial,float centre){
            NormalisableRange<float> range(min,max,0.01f);
            range.setSkewForCentre(centre);
            AudioParameterFloatAttributes attributes;
            if(isGainFader(id))
                attributes=attributes.withStringFromValueFunction([](float v,int){
                    return v<=sv::gainFloor?String("-inf"):String(v,2);
                }).withValueFromStringFunction(parseGain);
            list.add(std::make_unique<AudioParameterFloat>(ParameterID{id,(id=="reference" || id=="modes")?13:1},name,range,initial,attributes));
        };
        number("rt","Decay RT60 (s)",0.15f,20,1.8f,2);
        number("pre","Pre-delay (ms)",0,250,0,60);
        number("trim","Input (dB)",-60,24,0,-12);
        number("wet","Wet (dB)",-60,24,-12,-12);
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"mute",1},"Mute input / keep tail",false));
        list.add(std::make_unique<AudioParameterChoice>(ParameterID{"order",1},"Output order",StringArray{"1  /  4 ch","2  /  9 ch","3  /  16 ch","4  /  25 ch","5  /  36 ch"},2));
        list.add(std::make_unique<AudioParameterChoice>(ParameterID{"norm",1},"ACN",StringArray{"SN3D","N3D"},0));
        list.add(std::make_unique<AudioParameterChoice>(ParameterID{"source",1},"Input",StringArray{"Channel 1","(L + R) / 2","Stereo pair (+/- 30 deg)"},0));
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"silence",1},"Mute wet",false));
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"hoa",2},"Ambisonic input override",false));
        number("memory","Spatial input onset (%)",0,100,35,50);
        number("diffuse","Diffusion (%)",0,100,100,50);
        number("low","Low decay ratio",.25f,2,1.1f,1);
        number("high","High decay ratio",.1f,1.5f,.42f,1);
        number("motion","Movement (%)",0,100,15,50);
        number("speed","Movement rate (Hz)",.02f,1,.15f,.2f);
        list.add(std::make_unique<AudioParameterChoice>(ParameterID{"size",2},"Network",StringArray{"16 lines","32 lines","64 lines"},1,
            AudioParameterChoiceAttributes{}.withAutomatable(false)));
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"long",2},"Extended decay (x4)",false));
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"freeze",2},"Freeze",false));
        number("bias","Spatial Focus (%)",0,100,0,50);
        number("azimuth","Azimuth (deg)",-180,180,0,0);
        number("elevation","Elevation (deg)",-90,90,0,0);
        number("height","Lower / upper (%)",-100,100,0,0);
        number("spread","Horizon / poles (%)",-100,100,0,0);
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"colour",3},"Vertical colour",false));
        number("upper","Upper highs (dB)",-12,6,0,-3);
        number("lower","Lower highs (dB)",-12,6,0,-3);
        number("yaw","Wet yaw (deg)",-180,180,0,0);
        number("pitch","Wet pitch (deg)",-180,180,0,0);
        number("roll","Wet roll (deg)",-180,180,0,0);
        list.add(std::make_unique<AudioParameterChoice>(ParameterID{"roomMode",4},"Reverb model",
            StringArray{"Diffuse Field","Room Simulation"},0,AudioParameterChoiceAttributes{}.withAutomatable(false)));
        number("directDb","Direct sound gain (dB)",-60,6,-60,-12);
        number("earlyDb","Early gain (dB)",-60,6,-12,-12);
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"earlyMute",4},"Mute early",false));
        number("lateDb","Late gain (dB)",-60,6,0,-12);
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"lateMute",4},"Mute late",false));
        number("roomMemory","Directional memory (%)",0,100,0,50);
        list.add(std::make_unique<AudioParameterChoice>(ParameterID{"bounces",4},"Reflections",
            StringArray{"First order (6)","Up to second (24)","Up to third (62)"},1));
        number("wallHF","High loss per hit (%)",0,100,25,50);
        number("length","Length X (m)",2,100,12,15);
        number("width","Width Y (m)",2,100,9,15);
        number("heightM","Height Z (m)",2,100,5,8);
        number("sx","Source X (%)",0,100,67,50);
        number("sy","Source Y (%)",0,100,50,50);
        number("sz","Source Z (%)",0,100,32,50);
        number("lx","Listener X (%)",0,100,50,50);
        number("ly","Listener Y (%)",0,100,50,50);
        number("lz","Listener Z (%)",0,100,32,50);
        number("rearWall","Rear absorption (%)",0,100,25,50);
        number("frontWall","Front absorption (%)",0,100,25,50);
        number("rightWall","Right absorption (%)",0,100,25,50);
        number("leftWall","Left absorption (%)",0,100,25,50);
        number("floorWall","Floor absorption (%)",0,100,15,50);
        number("ceilingWall","Ceiling absorption (%)",0,100,45,50);
        number("buildup","Buildup (ms)",0,500,0,130);
        number("texture","Texture / grain (%)",0,100,0,50);
        number("modulation","Delay modulation (%)",0,100,0,50);
        number("upperTime","Upper decay ratio",.25f,2,1,1);
        number("lowerTime","Lower decay ratio",.25f,2,1,1);
        number("expansion","Expansion (%)",0,100,0,50);
        number("startAz","Start azimuth (deg)",-180,180,0,0);
        number("startEl","Start elevation (deg)",-90,90,0,0);
        number("focusTone","Focus lows / highs (%)",-100,100,0,0);
        number("sway","Sway width (deg)",0,180,0,60);
        number("swayRate","Sway rate (Hz)",.01f,.5f,.08f,.1f);
        list.add(std::make_unique<AudioParameterChoice>(ParameterID{"tailModel",9},"Late decay",
            StringArray{"Manual","Physical"},0));
        StringArray names;
        for(auto& m:sv::materials) names.add(m.name);
        int wall=0;
        for(auto name:{"Rear","Front","Right","Left","Floor","Ceiling"})
            list.add(std::make_unique<AudioParameterChoice>(ParameterID{materialIds[wall++],9},String(name)+" material",names,0));
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"directMute",10},"Mute direct sound",false));
        number("reference","Reference distance (m)",.1f,10,1,1);
        list.add(std::make_unique<AudioParameterBool>(ParameterID{"travel",13},"Sound travel time",false));
        number("modes","Bass resonances (%)",0,100,50,50);
        return list;
    }
    State state{*this,nullptr,"SpatVerb",layout()};
    std::atomic<float>* raw(const char* id) {return state.getRawParameterValue(id);}
    std::atomic<float> *rt=raw("rt"), *pre=raw("pre"), *trim=raw("trim"), *wet=raw("wet"),
      *mute=raw("mute"), *order=raw("order"), *norm=raw("norm"), *source=raw("source"), *silence=raw("silence");
    int pulse=-1;
    std::atomic<float> *hoa=raw("hoa"), *memory=raw("memory"), *diffuse=raw("diffuse"),
        *low=raw("low"), *high=raw("high"), *motion=raw("motion"), *speed=raw("speed"),
        *size=raw("size"), *extended=raw("long"), *freeze=raw("freeze");
    std::atomic<float> *buildup=raw("buildup"),*texture=raw("texture"),*modulation=raw("modulation");
    std::atomic<float> *upperTime=raw("upperTime"),*lowerTime=raw("lowerTime"),*expansion=raw("expansion"),
        *startAz=raw("startAz"),*startEl=raw("startEl"),*focusTone=raw("focusTone"),
        *sway=raw("sway"),*swayRate=raw("swayRate");
    float decay() const {return rt->load()*(extended->load()>.5f?4.f:1.f);}
    std::atomic<float> *mode=raw("roomMode"),*directDb=raw("directDb"),*directMute=raw("directMute"),*earlyDb=raw("earlyDb"),
        *earlyMute=raw("earlyMute"),*lateDb=raw("lateDb"),*lateMute=raw("lateMute"),
        *directional=raw("roomMemory"),*bounces=raw("bounces"),*wallHF=raw("wallHF"),
        *length=raw("length"),*width=raw("width"),*heightM=raw("heightM"),
        *sx=raw("sx"),*sy=raw("sy"),*sz=raw("sz"),*lx=raw("lx"),*ly=raw("ly"),*lz=raw("lz"),
        *rearWall=raw("rearWall"),*frontWall=raw("frontWall"),*rightWall=raw("rightWall"),
        *leftWall=raw("leftWall"),*floorWall=raw("floorWall"),*ceilingWall=raw("ceilingWall");
    std::atomic<float> *reference=raw("reference"),*travel=raw("travel"),*modes=raw("modes");
    std::atomic<float>* tailModel=raw("tailModel");
    std::array<std::atomic<float>*,6> material=[this]{
        std::array<std::atomic<float>*,6> values{};
        for(int i=0;i<6;i++) values[i]=raw(materialIds[i]);
        return values;
    }();
public:
    // Solos are transient monitor controls. They never change gains or host state.
    std::shared_ptr<WorkspaceSession> session; // Accessed only on the message thread.
    static constexpr int minWidth=800,minHeight=650,maxWidth=1440,maxHeight=1100;
    std::atomic<int> editorWidth{980},editorHeight{780};
    std::atomic<int> solos{0}, recallVersion{0};
    int eligibleSolos() const {
        return (*directMute<.5f && *directDb>sv::gainFloor?1:0)
             | (roomMode()==1 && *earlyMute<.5f && *earlyDb>sv::gainFloor?2:0)
             | (*lateMute<.5f && *lateDb>sv::gainFloor?4:0);
    }
    sv::RoomSettings roomSettings() const {
        sv::RoomSettings result{int(mode->load()),{{*length,*width,*heightM},{*sx,*sy,*sz},{*lx,*ly,*lz},
            {*rearWall,*frontWall,*rightWall,*leftWall,*floorWall,*ceilingWall},
            1+int(bounces->load()),*wallHF},*earlyDb,*lateDb,*directional,100,*earlyMute>.5f,*lateMute>.5f};
        result.independent=true;
        result.directDb=*directDb;
        result.muteDirect=*directMute>.5f;
        result.linked=*tailModel>.5f;
        result.geometry.referenceMetres=*reference;
        result.travel=*travel>.5f;
        result.modes=*modes;
        for(int i=0;i<6;i++) result.geometry.material[i]=int(material[i]->load());
        return result;
    }
private:
    std::atomic<float> *bias=raw("bias"),
        *azimuth=raw("azimuth"),*elevation=raw("elevation"),*height=raw("height"),
        *spread=raw("spread"),*colour=raw("colour"),*upper=raw("upper"),
        *lower=raw("lower"),*yaw=raw("yaw"),*pitch=raw("pitch"),*roll=raw("roll");
    sv::StereoEncoder stereo;
    sv::Ramp gate, fold;
    bool start=true;
public:
    State& parameters() {return state;}
    bool stereoPair() const {return *hoa<.5f && *source>1.5f;}
    bool ambisonic() const {return *hoa>.5f;}
    int requestedWidth() const {return sv::channelsFor(1+std::clamp(int(order->load()),0,4));}
    int activeWidth() const {return std::min(getTotalNumOutputChannels(),requestedWidth());}
    int selectedLines() const {return 16<<std::clamp(int(size->load()),0,2);}
    int roomMode() const {return ambisonic() || stereoPair()?-1:int(mode->load());}
    String routingInfo() const {
        int k=activeWidth(),lines=sv::linesFor(k,selectedLines());
        if(ambisonic() && getTotalNumInputChannels()<k) return "Input muted. Connect a matching Ambisonic bus.";
        if(stereoPair() && getTotalNumInputChannels()<2) return "Input muted. Stereo pair needs two channels.";
        String note=String(k)+" active ACN channels   /   "+String(lines)+" lines";
        if(lines!=selectedLines()) note+=" (auto)";
        if(requestedWidth()>k) note+="   /   Limited by host bus";
        else if(stereoPair()) note+="   /   Check pins 1 and 2";
        else if(!ambisonic() && *source>.5f) note+="   /   Opposite polarities cancel";
        return note;
    }
    bool linked() const {return roomMode()>0 && *tailModel>.5f;}
    float manualDecay() const {return decay();}
    sv::Return engine;
    std::atomic<int> command{0};
    std::atomic<float> inPeak{},outPeak{};
    Processor():AudioProcessor(BusesProperties()
        .withInput("Input",AudioChannelSet::ambisonic(sv::maxOrder),true)
        .withOutput("Ambisonic output",AudioChannelSet::ambisonic(sv::maxOrder),true)) {}
    bool isBusesLayoutSupported(const BusesLayout& b)const override {
        auto in=b.getMainInputChannelSet(), out=b.getMainOutputChannelSet();
        // REAPER otherwise negotiates a 16-pin layout even on 36-channel tracks.
        // Hold the full pin map so an order change never requires reinsertion.
        if(PluginHostType().isReaper()) return in==out && out==AudioChannelSet::ambisonic(sv::maxOrder);
        int degree=out.getAmbisonicOrder();
        return degree>=1 && degree<=sv::maxOrder
            && (in==out || in==AudioChannelSet::mono() || in==AudioChannelSet::stereo());
    }
    void prepareToPlay(double rate,int) override {engine.prepare(rate); start=true; pulse=-1;command=0;}
    void reset() override {engine.clear();pulse=-1;command=0;start=true;}
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& buf,MidiBuffer&) override {
        ScopedNoDenormals guard;
        int n=getTotalNumOutputChannels(),rate=int(getSampleRate());
        int active=activeWidth();
        int cmd=command.exchange(0);
        if(cmd) {engine.clear();pulse=cmd==1?0:-1;}
        bool fieldInput=ambisonic(),pair=!fieldInput && *source>1.5f;
        bool spatial=fieldInput || pair, n3d=*norm>.5f;
        int inputs=getTotalNumInputChannels();
        auto room=roomSettings();
        const int allowed=eligibleSolos();
        int solo=solos.load(std::memory_order_relaxed);
        if(solo&~allowed) solo=solos.fetch_and(allowed,std::memory_order_relaxed)&allowed;
        if(solo) {
            room.muteDirect|=!(solo&1);
            room.muteEarly|=!(solo&2);
            room.muteLate|=!(solo&4);
        }
        engine.configure({decay(),*pre,*trim,*wet,*mute>0.5f,n3d,active,
            *diffuse*.01f,*low,*high,*motion*.01f,*speed,*freeze>.5f,spatial,*memory*.01f,
            selectedLines(),
            {*bias,*azimuth,*elevation,*height,*spread,*colour>.5f,*upper,*lower,*yaw,*pitch,*roll},
            room,*silence>.5f,*buildup,*texture*.01f,*modulation*.01f,
            {*upperTime,*lowerTime,*expansion,*startAz,*startEl,*focusTone,*sway,*swayRate}});
        int ramp=start?0:rate/50;
        gate.set(*silence>0.5f?0.f:1.f,ramp);
        fold.set(!spatial && *source>0.5f && inputs>1?0.5f:0.f,ramp);
        start=false;
        auto p=buf.getArrayOfWritePointers();
        float a=0,b=0;
        for(int i=0;i<buf.getNumSamples();++i) {
            float k=fold.next();
            float x=k>0?p[0][i]*(1-k)+p[1][i]*k:p[0][i];
            sv::Frame src{};
            if(pair && inputs>=2) {
                src=stereo.encode(p[0][i],p[1][i],active,n3d);
                a=std::max({a,std::abs(p[0][i]),std::abs(p[1][i])});
            } else if(fieldInput && inputs>=active) {
                for(int j=0;j<active;j++) {
                    src[j]=p[j][i];
                    a=std::max(a,std::abs(src[j]));
                }
            }
            if(!spatial) a=std::max(a,std::abs(x));
            bool test=pulse>=0;
            auto y=test?sv::channelTest(pulse,rate,active):engine.tick(x,src);
            if(pulse>=0 && ++pulse>=active*(rate/4)) pulse=-1;
            float g=gate.next();
            if(!test) g=1;
            for(int c=0;c<n;++c) {
                p[c][i]=c<active?y[c]*g:0.f;
                b=std::max(b,std::abs(p[c][i]));
            }
        }
        if(a>inPeak.load()) inPeak=a;
        if(b>outPeak.load()) outPeak=b;
    }
    void getStateInformation(MemoryBlock& dest) override {
        auto v=state.copyState();
        v.setProperty("schema",14,nullptr);
        v.setProperty("seed",String(sv::Return::seed),nullptr);
        v.setProperty("network","fdn-v2",nullptr);
        v.setProperty("editorWidth",editorWidth.load(),nullptr);
        v.setProperty("editorHeight",editorHeight.load(),nullptr);
        copyXmlToBinary(*v.createXml(),dest);
    }
    void setStateInformation(const void* data,int size) override {
        auto xml=getXmlFromBinary(data,size);
        if(!xml || !xml->hasTagName("SpatVerb") || xml->getStringAttribute("seed")!=String(sv::Return::seed)) return;
        int schema=xml->getIntAttribute("schema");
        if(schema<1 || schema>14 || xml->getStringAttribute("network")!=(schema==1?"static16-v1":"fdn-v2")) return;
        auto v=ValueTree::fromXml(*xml);
        if(schema==1) {
            if(v.getNumChildren()!=9) return;
            for(auto id:{"hoa","memory","diffuse","low","high","motion","speed","size","long","freeze"}) {
                String key(id);
                float value=key=="memory"?35.f:key=="low"||key=="high"?1.f:key=="speed"?.15f:0.f;
                v.appendChild(ValueTree("PARAM",{{"id",key},{"value",value}}),nullptr);
            }
        }
        // The former Envelopment control has no independent counterpart.
        // Preserve the existing Focus amount and aim in earlier sessions.
        if(schema<13) {
            auto old=v.getChildWithProperty("id","envelopment");
            if(old.isValid()) v.removeChild(old,nullptr);
        }
        if(schema<3) {
            if(v.getNumChildren()!=19) return;
            for(int i=19;i<30;i++) {
                auto* param=static_cast<RangedAudioParameter*>(getParameters()[i]);
                v.appendChild(ValueTree("PARAM",{{"id",param->paramID},
                    {"value",param->convertFrom0to1(param->getDefaultValue())}}),nullptr);
            }
        }
        if(schema<4) {
            if(v.getNumChildren()!=30) return;
            for(int i=30;i<54;i++) {
                auto* param=static_cast<RangedAudioParameter*>(getParameters()[i]);
                v.appendChild(ValueTree("PARAM",{{"id",param->paramID},
                    {"value",param->convertFrom0to1(param->getDefaultValue())}}),nullptr);
            }
        }
        // Only 0.5.0 stored a diffuser choice. Preserve its amount and tone.
        if(schema==5) {
            auto choice=v.getChildWithProperty("id","diffuser");
            if(!choice.hasType("PARAM")) return;
            v.removeChild(choice,nullptr);
        }
        if(schema<7) for(auto id:{"buildup","texture","modulation"})
            v.appendChild(ValueTree("PARAM",{{"id",id},{"value",0.f}}),nullptr);
        if(schema<8) for(int i=57;i<65;i++) {
            auto* r=static_cast<RangedAudioParameter*>(getParameters()[i]);
            v.appendChild(ValueTree("PARAM",{{"id",r->paramID},{"value",r->convertFrom0to1(r->getDefaultValue())}}),nullptr);
        }
        if(schema<9) for(int i=65;i<72;i++) {
            auto* r=static_cast<RangedAudioParameter*>(getParameters()[i]);
            v.appendChild(ValueTree("PARAM",{{"id",r->paramID},{"value",0.f}}),nullptr);
        }
        if(schema<10) {
            auto oldOrder=v.getChildWithProperty("id","order");
            if(float(oldOrder["value"])==1.f) oldOrder.setProperty("value",2.f,nullptr);
        }
        if(schema<11) {
            auto modeNode=v.getChildWithProperty("id","roomMode");
            auto wetNode=v.getChildWithProperty("id","roomWet");
            const float oldMode=modeNode["value"];
            if(!modeNode.isValid() || (oldMode!=0 && oldMode!=1 && oldMode!=2)) return;
            if(schema>=4 && !wetNode.hasProperty("value")) return;
            float mix=oldMode==2 ? float(wetNode["value"])*.01f : 1.f;
            if(!std::isfinite(mix)||mix<0||mix>1) return;
            modeNode.setProperty("value",oldMode>0?1.f:0.f,nullptr);
            if(wetNode.isValid()) v.removeChild(wetNode,nullptr);
            auto add=[&](String id,float value){
                if(!v.getChildWithProperty("id",id).isValid())
                    v.appendChild(ValueTree("PARAM",{{"id",id},{"value",value}}),nullptr);
            };
            add("directDb",mix>=1?0.f:Decibels::gainToDecibels(1.f-mix,-60.f));
            add("directMute",mix>=1?1.f:0.f);
            if(mix<1) {
                if(mix==0) v.getChildWithProperty("id","silence").setProperty("value",1.f,nullptr);
                else {
                    auto trimNode=v.getChildWithProperty("id","wet");
                    trimNode.setProperty("value",std::max(-60.f,float(trimNode["value"])+Decibels::gainToDecibels(mix)),nullptr);
                }
            }
        }
        if(schema<12) for(auto id:{"reference","travel","modes"}) {
            auto* r=state.getParameter(id);
            v.appendChild(ValueTree("PARAM",{{"id",id},{"value",r->convertFrom0to1(r->getDefaultValue())}}),nullptr);
        }
        if(schema<14) {
            // Preserve the old knob position, including the nonlinear taper,
            // so recalled values agree with existing normalized automation.
            auto entry=v.getChildWithProperty("id","expansion");
            if(!entry.hasProperty("value")) return;
            float seconds=entry["value"];
            if(!std::isfinite(seconds) || seconds<0 || seconds>5) return;
            NormalisableRange<float> old(0.f,5.f,.01f);
            old.setSkewForCentre(.8f);
            entry.setProperty("value",100.f*old.convertTo0to1(seconds),nullptr);
        }
        if(v.getNumChildren()!=getParameters().size()) return;
        for(auto* param:getParameters()) {
            auto* r=dynamic_cast<RangedAudioParameter*>(param);
            if(!r) return;
            auto entry=v.getChildWithProperty("id",r->paramID);
            auto value=entry["value"];
            auto range=r->getNormalisableRange();
            if(!entry.hasType("PARAM") || !entry.hasProperty("value") || !std::isfinite(float(value))
               || float(value)<range.start || float(value)>range.end) return;
        }
        state.replaceState(v);
        editorWidth=jlimit(minWidth,maxWidth,xml->getIntAttribute("editorWidth",980));
        editorHeight=jlimit(minHeight,maxHeight,xml->getIntAttribute("editorHeight",780));
        solos=0;
        ++recallVersion;
        command=2;
    }
    const String getName()const override{return "SpatVerb";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    double getTailLengthSeconds()const override{
        if(*freeze>.5f) return std::numeric_limits<double>::infinity();
        float longest=decay()*std::max({1.f,low->load(),high->load()});
        if(linked()) {
            auto t=sv::RoomEstimate(roomSettings().geometry).seconds;
            longest=*std::max_element(t.begin(),t.end());
        }
        double transit=roomMode()==1 && *travel>.5f?sv::RoomEstimate(roomSettings().geometry).travelMs*.001:0.;
        return transit+2.+1.6*std::min(80.f,longest*std::max(upperTime->load(),lowerTime->load()));
    }
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return "Diffuse Field";}
    void changeProgramName(int,const String&)override{}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
#include "Controls.h"
AudioProcessorEditor* Processor::createEditor(){return new Panel(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor;}


