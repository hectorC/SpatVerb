#pragma once
#include "ParameterInfo.h"
#include "FactoryPresets.h"
#include <map>
#include <deque>

// The editor reads host parameters without touching the running engine.
// The monitor mask is local to the processor, never a host parameter.
namespace ui {
using Values=std::map<String,float>;
inline String text(const char* s) {return String::fromUTF8(s);}
inline String number(float v) {
    String s(v,2);
    return s.trimCharactersAtEnd("0").trimCharactersAtEnd(".");
}
inline String valueWithUnit(const String& id,float value,const String& unit){
    if(isGainFader(id) && value<=sv::gainFloor) return text("−∞ dB");
    return number(value)+" "+unit;
}
inline int bit(const String& id) {return id.startsWith("direct")?1:id.startsWith("early")?2:4;}
struct Entry {
    const ParameterInfo& info;
    RangedAudioParameter* param;
    std::atomic<float>* raw;
    // Factory sounds and A/B share the same boundaries. Keep session routing,
    // master trims and global mutes intact when auditioning another space.
    bool sound() const {
        String id(info.id);
        return param && id!="source" && id!="hoa" && id!="order" && id!="norm"
                     && id!="trim" && id!="wet" && id!="mute" && id!="silence";
    }
    bool compare() const {return sound() && String(info.id)!="freeze";}
    bool creative() const {return String(info.section).startsWith("Creative");}
    bool modified() const {
        return param && param->convertFrom0to1(param->getValue())!=param->convertFrom0to1(param->getDefaultValue());
    }
};
class Model {
public:
    Processor& proc;
    std::map<String,Entry> entries;
    explicit Model(Processor& p):proc(p) {
        auto& state=p.parameters();
        for(auto& info:catalogue) {
            bool solo=String(info.id).endsWith("Solo");
            auto* param=solo?nullptr:state.getParameter(info.id);
            jassert(solo || param);
            entries.emplace(info.id,Entry{info,param,solo?nullptr:state.getRawParameterValue(info.id)});
        }
    }
    float get(const String& id) const {
        auto* raw=entries.at(id).raw;
        return raw?raw->load():float((proc.solos.load()&bit(id))!=0);
    }
    bool room() const {return proc.roomMode()==1;}
    bool spatial() const {return proc.roomMode()<0;}
    bool active(const String& id) const {
        String rule(entries.at(id).info.rule);
        if(rule=="mono") return !spatial();
        if(rule=="spatial") return spatial();
        if(rule=="room") return room();
        if(rule=="physical") return proc.linked();
        if(rule=="manual") return !proc.linked();
        if(rule=="custom") return room() && get(id.dropLastCharacters(4)+"Mat")==0;
        if(rule=="early") return room() && !get("earlyMute");
        if(rule=="solo") return (proc.eligibleSolos()&bit(id))!=0;
        if(rule=="horizontal") return std::abs(get("elevation"))<90;
        if(rule=="colour" || rule=="motion" || rule=="sway" || rule=="expansion") return get(rule)>0;
        return true;
    }
    String formatted(const String& id,bool factory=false) const {
        auto& e=entries.at(id);
        auto* p=e.param;
        if(!p) return !factory && get(id)?"On":"Off";
        float v=factory?p->convertFrom0to1(p->getDefaultValue()):get(id);
        if(!factory && ((id=="roomMode" && spatial()) || (id=="tailModel" && !room()))) v=0;
        if(auto* c=dynamic_cast<AudioParameterChoice*>(p)) return c->choices[int(v)];
        if(p->isBoolean()) return v>.5f?"On":"Off";
        return valueWithUnit(id,v,text(e.info.unit));
    }
    Values soundValues(const FactorySound& sound) const {
        Values v;
        for(auto& [id,e]:entries) if(e.sound()) v[id]=e.param->getDefaultValue();
        auto assign=[&](const String& id,float value){
            auto* p=entries.at(id).param;
            v.at(id)=p->convertTo0to1(value);
            jassert(std::abs(p->convertFrom0to1(v.at(id))-value)<.006f);
        };
        assign("roomMode",sound.hasRoom()?1.f:0.f);
        assign("tailModel",sound.physical()?1.f:0.f);
        if(!sound.physical()){
            bool extended=sound.seconds>20;
            assign("rt",extended?sound.seconds/4:sound.seconds);
            assign("long",extended?1.f:0.f);
            assign("pre",sound.preMs);
            assign("low",sound.bass);
            assign("high",sound.treble);
            if(sound.seconds>=10) assign("size",2);
        }
        if(sound.hasRoom()){
            const auto& room=sound.room;
            assign("length",room.metres[0]);assign("width",room.metres[1]);assign("heightM",room.metres[2]);
            assign("sx",50+100*room.distance/room.metres[0]);
            assign("sz",140/room.metres[2]);assign("lz",140/room.metres[2]);
            size_t wall=0;
            for(auto id:{"rearMat","frontMat","rightMat","leftMat","floorMat","ceilingMat"})
                assign(id,float(room.materials[wall++]));
            assign("wallHF",room.damping);
            assign("modes",room.modes);
            assign("earlyDb",room.earlyDb);
        }
        for(auto [id,value]:sound.edits) assign(id,value);
        return v;
    }
    bool matches(const Values& values) const {
        for(auto& [id,v]:values){
            auto* p=entries.at(id).param;
            if(p->convertFrom0to1(p->getValue())!=p->convertFrom0to1(v)) return false;
        }
        return true;
    }
    Values comparison() const {
        Values v;
        for(auto& [id,e]:entries) if(e.compare()) v[id]=e.param->getValue();
        return v;
    }
    StringArray modified() const {
        StringArray result;
        for(auto& [id,e]:entries) if(e.creative() && e.modified()) result.add(id);
        return result;
    }
    bool inputOff() const {return get("mute") || get("trim")<=sv::gainFloor;}
    bool reverbOff() const {return get("silence") || get("wet")<=sv::gainFloor;}
    int audibleMask(int selected) const {
        // With no new input, existing reflections and the tail can still play out.
        if(inputOff()) selected&=~1;
        if(reverbOff()) selected&=~6;
        return selected;
    }
    String warning() const {
        if((proc.ambisonic() && proc.getTotalNumInputChannels()<proc.activeWidth()) ||
           (proc.stereoPair() && proc.getTotalNumInputChannels()<2)) return proc.routingInfo();
        if(proc.activeWidth()<proc.requestedWidth()) return "Host bus limits the output to "+String(proc.activeWidth())+" channels.";
        int solo=proc.solos.load()&proc.eligibleSolos();
        int live=audibleMask(solo?solo:proc.eligibleSolos());
        if(!live && solo) return "Solo is silent. Check the levels and mutes below.";
        if(live && !(live&1) && proc.linked() && sv::RoomEstimate(proc.roomSettings().geometry).silent)
            return "All surfaces absorb 100%. Check Materials.";
        return {};
    }
};
struct Edit {
    Values before;
    int solos=-1;
    int bank=-1;
    Values other;
};
}
struct WorkspaceSession {
    int version=-1,bank=0;
    ui::Values other;
    std::deque<ui::Edit> undo;
    bool creative=false,side=false;
    String tabs[2]={"Decay","Decay"};
};

namespace ui {
// Record only the parameters touched by a gesture. Transport automation on
// unrelated controls must survive Undo, comparisons and preset changes.
class Actions {
    Model& model;
    WorkspaceSession& session;
    Edit pending;
    StringArray dragging;
    void history(Edit change) {
        if(change.before.empty() && change.solos<0 && change.bank<0) return;
        if(session.undo.size()>=100) session.undo.pop_front();
        session.undo.push_back(std::move(change));
    }
    void set(const String& id,float normalized,bool gesture=true) {
        auto* p=model.entries.at(id).param;
        // Compare snapped physical values. Near the bottom of a gain fader,
        // a valid 0.01 dB step can be smaller than 1e-7 in host coordinates.
        if(p->convertFrom0to1(p->getValue())==p->convertFrom0to1(normalized)) return;
        pending.before.emplace(id,p->getValue());
        if(gesture) p->beginChangeGesture();
        p->setValueNotifyingHost(normalized);
        if(gesture) p->endChangeGesture();
    }
    void finish(bool modelChanged=false) {
        int slots=model.proc.solos.load();
        int allowed=modelChanged?0:model.proc.eligibleSolos();
        if(slots&~allowed) {
            pending.solos=slots;
            model.proc.solos.fetch_and(allowed);
        }
        history(std::move(pending));
        pending={};
    }
public:
    Actions(Model& m,WorkspaceSession& s):model(m),session(s){sync();}
    ~Actions(){endDrag();}
    void sync(){
        if(session.version==model.proc.recallVersion.load()) return;
        session.version=model.proc.recallVersion.load();
        session.bank=0;
        session.other=model.comparison();
        session.undo.clear();
        pending={};
    }
    bool busy() const {return !dragging.isEmpty();}
    void startDrag(StringArray ids){
        endDrag();
        dragging=ids;
        for(auto& id:ids) model.entries.at(id).param->beginChangeGesture();
    }
    void endDrag(){
        if(!busy()) return;
        for(auto& id:dragging) model.entries.at(id).param->endChangeGesture();
        dragging.clear();
        finish();
    }
    void write(const String& id,float value){
        auto* p=model.entries.at(id).param;
        if(!p || !model.active(id)) return;
        if(busy() && !dragging.contains(id)) return;
        bool wasRoom=model.room();
        set(id,p->convertTo0to1(value),!busy());
        if(!busy()) finish(wasRoom!=model.room());
    }
    void input(int i) {
        bool wasRoom=model.room();
        if(i<3) set("source",i*.5f);
        set("hoa",i==3?1.f:0.f);
        finish(wasRoom!=model.room());
    }
    void solo(int mask){
        pending.solos=model.proc.solos.exchange(mask&model.proc.eligibleSolos());
        finish();
    }
    void loadSound(const Values& v,bool fullRecall){
        if(!fullRecall && model.spatial() && v.at("roomMode")>0) return;
        int solos=model.proc.solos.exchange(0);
        if(solos) pending.solos=solos;
        for(auto& [id,value]:v) set(id,value);
        if(fullRecall){
            for(auto& [id,e]:model.entries)
                if(e.param && !e.sound()) set(id,e.param->getDefaultValue());
        }
        finish();
    }
    void surfaces(int index) {
        for(auto& [id,e]:model.entries) {
            if(id.endsWith("Mat")) set(id,0);
            if(id.endsWith("Wall") || id=="wallHF") set(id,index==1?e.param->getDefaultValue():index==0?.08f:.8f);
        }
        finish();
    }
    void reset(const String& group) {
        for(auto& [id,e]:model.entries) {
            bool space=String(e.info.section)=="Creative / Space";
            if((group=="Creative" && e.creative()) || (group=="Space" && space)
                || (group=="Evolution" && String(e.info.section)=="Creative / Evolution"))
                set(id,e.param->getDefaultValue());
        }
        finish();
    }
    void compare(bool copy){
        pending.bank=session.bank; pending.other=session.other;
        session.other=model.comparison();
        if(!copy) {
            session.bank=1-session.bank;
            for(auto& [id,v]:pending.other) set(id,v);
        }
        finish();
    }
    void undo(){
        if(session.undo.empty() || busy()) return;
        auto last=std::move(session.undo.back());
        session.undo.pop_back();
        for(auto& [id,v]:last.before) set(id,v);
        if(last.solos>=0) model.proc.solos=last.solos&model.proc.eligibleSolos();
        if(last.bank>=0) {session.bank=last.bank; session.other=std::move(last.other);}
        pending={};
    }
};
}
