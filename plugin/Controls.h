#pragma once
#include "PresetList.h"

namespace ui {
inline WorkspaceSession& sessionFor(Processor& p){
    if(!p.session) p.session=std::make_shared<WorkspaceSession>();
    return *p.session;
}
inline const StringArray acoustic{"Decay","Room","Materials","Position","Reflections"};
inline const StringArray creative{"Decay","Texture","Tone","Evolution","Space"};
inline const StringArray parts{"direct","early","late"};
inline const StringArray partNames{"Direct sound","Early reflections","Late reverb"};
inline const std::map<String,StringArray> sections{
    {"Decay",{"tailModel","rt","long","pre","buildup","low","high","diffuse"}},
    {"Room",{"length","width","heightM","tailModel","reference","travel","modes"}},
    {"Materials",{"rearMat","rearWall","frontMat","frontWall","rightMat","rightWall","leftMat","leftWall","floorMat","floorWall","ceilingMat","ceilingWall","wallHF"}},
    {"Position",{"sx","sy","sz","lx","ly","lz"}},
    {"Reflections",{"bounces","roomMemory"}},
    {"Texture",{"diffuse","texture","modulation","motion","speed"}},
    {"Tone",{"low","high","colour","upper","lower"}},
    {"Space",{"bias","azimuth","elevation","height","spread","yaw","pitch","roll"}},
    {"Evolution",{"expansion","startAz","focusTone","startEl","sway","swayRate","upperTime","lowerTime"}},
    {"Routing",{"memory","order","norm","size"}}
};
}

class Panel final:public AudioProcessorEditor,private Timer {
    using Box=ui::Box;
    using Row=ui::Row;
    Processor& proc;
    ui::Style style;
    ui::Model model;
    WorkspaceSession& session;
    ui::Actions actions;
    MouseCursor cursor=ui::helpCursor();
    struct Bank : Component {
        int divider=0,evolutionHeader=0;
        void paint(Graphics& g) override {
            if(evolutionHeader){
                const auto w=getWidth();
                auto group=[&](const char* name,int x,int right){
                    if(x){
                        g.setColour(ui::line);
                        g.fillRect(x,4,1,getHeight()-8);
                    }
                    g.setColour(ui::amber);
                    g.setFont(ui::type(w<430?9.5f:10.f,true,false,.06f));
                    g.drawText(name,x+2,0,right-x-4,evolutionHeader,Justification::centred);
                };
                group("EXPANSION",0,w/2);
                group("MOVEMENT",w/2,3*w/4);
                group("VERTICAL DECAY",3*w/4,w);
            }else if(divider){
                g.setColour(ui::line);
                g.fillRect(5,divider,getWidth()-10,1);
            }
        }
    } body;
    Viewport viewport;
    ui::Preview preview;
    ui::Overlay overlay;
    Component::SafePointer<Component> returnFocus;
    Row routingInput;
    std::map<String,std::unique_ptr<Row>> rows;
    std::map<String,std::unique_ptr<TextButton>> buttons;
    Label help,caption,testNote,components;
    ui::PeakMeters meters;
    ComboBox presetFilter,presetScope;
    bool fullRecall() const {return presetScope.getSelectedId()==2;}
    ui::PresetList presetList{model,[this](const ui::Values& sound){
        actions.loadSound(sound,fullRecall());
        refresh(true);
        if(activeSound){
            auto& s=activeSound->sound;
            help.setText(String(s.name)+ui::text("  ·  ")+s.description,dontSendNotification);
        }
    }};
    const ui::PresetCategory* presetPage=&ui::presetCategories[0];
    ui::PresetList::Item* activeSound=nullptr;
    ComboBox surfaces;
    String layer,warning;
    StringArray modified;
    int revision=-1,lastSolo=-1,lastWidth=-1,lastInputs=-1,lastFaults=-1;
    ui::Values previous;
    bool lastRoom=false;
    bool compact() const {return getHeight()<740;}
    int headerHeight() const {return compact()?50:62;}
    int routingHeight() const {return compact()?60:68;}
    int stripHeight() const {return compact()?82:96;}
    String& tab(){return session.tabs[int(session.creative)];}
    Colour accent() const {return ui::amber;}
    TextButton& button(const String& k){return *buttons.at(k);}
    Row& row(const String& k){return *rows.at(k);}
    void add(const String& name,std::function<void()> callback,Component* parent=nullptr){
        auto b=std::make_unique<TextButton>(name);
        b->onClick=std::move(callback);
        (parent?parent:this)->addChildComponent(*b);
        buttons.emplace(name,std::move(b));
    }
    void message(const String& s){
        (layer.isEmpty()?help:overlay.help).setText(s,dontSendNotification);
    }
    void explain(String id){
        if(id=="source" && proc.ambisonic()) id="hoa";
        auto& info=model.entries.at(id).info;
        auto note=model.active(id)?ui::text("Default · ")+model.formatted(id,true):"Requires "+ui::text(info.when)+".";
        message(ui::text(info.label)+"   "+ui::text(info.help)+"   "+note);
    }
    void changed(const String& id){
        if(id.isNotEmpty()){
            auto& e=model.entries.at(id);
            String v=id=="source" && proc.ambisonic()?"Ambisonic":model.formatted(id);
            if(id=="long") explain(id);
            else message(ui::text(e.info.label)+ui::text("  ·  ")+v);
        }
        refresh(true);
    }
    void navigate(const String& target){
        bool closing=target.isEmpty() && layer.isNotEmpty();
        if(layer.isEmpty() && target.isNotEmpty()){
            auto* focus=Component::getCurrentlyFocusedComponent();
            returnFocus=isParentOf(focus)?focus:nullptr;
        }
        layer=target;
        if(target=="Find") overlay.query.clear();
        if(target=="Presets"){
            presetScope.setSelectedId(1,dontSendNotification);
            if(auto* match=presetList.matchingSound(model)){
                presetPage=&match->category;
                int filter=presetFilter.getSelectedItemIndex();
                if(filter && filter!=(match->sound.hasRoom()?2:1))
                    presetFilter.setSelectedItemIndex(0,dontSendNotification);
            }
            presetList.resetScroll();
        }
        if(!closing){
            (target.isEmpty()?viewport:overlay.viewport).setViewPosition(0,0);
            message(target=="Presets" || target=="Creative changes" ? String() : "Click an underlined name for help.");
        }
        overlay.setVisible(layer.isNotEmpty());
        refresh(true);
        resized();
        if(closing){
            if(returnFocus && returnFocus->isShowing() && returnFocus->isEnabled()) returnFocus->grabKeyboardFocus();
            returnFocus=nullptr;
        }else if(overlay.isShowing()){
            if(target=="Find") overlay.query.grabKeyboardFocus();
            else overlay.close.grabKeyboardFocus();
        }
    }
    void workspace(bool creative){
        session.creative=creative;
        style.accent(accent());
        sendLookAndFeelChange();
        navigate({});
    }
    void jump(String id){
        auto& info=model.entries.at(id).info;
        String section(info.section);
        if(section=="Routing") navigate("Routing");
        else if(section=="Bottom toolbar") navigate({});
        else {
            if(section.contains(" / ")){
                bool creative=section.startsWith("Creative");
                if(!creative && !model.room()){
                    navigate({});
                    message("Choose a mono input and Room Simulation to edit "+ui::text(info.label)+".");
                    return;
                }
                session.creative=creative;
                tab()=section.fromFirstOccurrenceOf(" / ",false,false);
            }else if(section=="Decay" && id!="freeze") tab()="Decay";
            workspace(session.creative);
        }
        if(id=="hoa") id="source";
        auto& target=id=="source"?routingInput:row(id);
        if(target.getParentComponent()==&body && target.isVisible())
            viewport.setViewPosition(0,jmax(0,target.getY()-40));
        if(isShowing() && target.control->isEnabled() && target.control->isShowing())
            target.control->grabKeyboardFocus();
        if(!model.active(id)) message(ui::text(info.label)+" requires "+ui::text(info.when)+".");
        else explain(id);
    }
    void refresh(bool force=false){
        bool recalled=revision!=proc.recallVersion.load();
        bool dirty=force || recalled || lastWidth!=proc.activeWidth()
                       || lastInputs!=proc.getTotalNumInputChannels();
        if(recalled && revision>=0) restoreSize();
        int faults=proc.engine.faults.load();
        if(lastFaults!=faults){lastFaults=faults;dirty=true;}
        actions.sync();
        revision=session.version;
        lastWidth=proc.activeWidth();lastInputs=proc.getTotalNumInputChannels();
        for(auto& [id,e]:model.entries) if(e.param) {
            float value=e.param->getValue();
            if(previous[id]!=value){previous[id]=value;dirty=true;}
        }
        if(!dirty && lastSolo==proc.solos.load()) return;
        int allowed=proc.eligibleSolos();
        if(proc.solos.load()&~allowed) proc.solos.fetch_and(allowed);
        lastSolo=proc.solos.load();
        bool room=model.room();
        bool relayout=lastRoom!=room;
        lastRoom=room;
        if(!room && session.tabs[0]!="Decay"){session.tabs[0]="Decay";relayout=true;}
        for(auto& [id,item]:rows) item->refresh();
        routingInput.refresh();
        modified=model.modified();
        auto toggle=[&](String id,bool v){button(id).setToggleState(v,dontSendNotification);};
        toggle("Creative",session.creative);toggle("Acoustic",!session.creative);
        toggle("A",session.bank==0);toggle("B",session.bank==1);
        button("Undo").setEnabled(!session.undo.empty());
        activeSound=presetList.matchingSound(model);
        button("Presets").setButtonText(activeSound?activeSound->sound.name:"Presets");
        row("roomMode").help.setButtonText(model.spatial()?"MODEL  /  FIXED BY INPUT":"REVERB MODEL");
        button("Copy").setButtonText(session.bank?ui::text("B → A"):ui::text("A → B"));
        for(auto& t:ui::acoustic){
            if(room) button(t).setEnabled(true);
            toggle(t,tab()==t);
            button(t).setEnabled(t=="Decay" || room);
        }
        for(auto& t:ui::creative) toggle(t,tab()==t);
        button("Changes").setButtonText(modified.isEmpty()?"No creative changes":"Creative changes ("+String(modified.size())+")");
        button("Reset Creative").setEnabled(!modified.isEmpty());
        button("Output").setButtonText(String(proc.activeWidth())+ui::text(" ch · ACN / ")+model.formatted("norm"));
        int mask=model.audibleMask(lastSolo?lastSolo:allowed);
        if(room && proc.linked() && sv::RoomEstimate(proc.roomSettings().geometry).silent) mask&=1;
        static const char* summaries[]={"All silent","Direct only","Early only","Direct + early","Late only","Direct + late","Early + late","All three"};
        components.setText(summaries[mask],dontSendNotification);
        button("Clear solos").setVisible(lastSolo!=0);
        warning=model.warning();
        if(faults) warning="Audio faults: "+String(faults);
        if(layer=="Routing") overlay.caption.setText(proc.routingInfo()+(model.get("freeze")?"   /   Release Freeze to switch network.":""),dontSendNotification);
        else if(layer=="Presets"){
            auto note=fullRecall()?"Loads Channel 1 and 3rd order SN3D. Restores default levels, unmutes and releases Freeze."
                     :model.spatial()?"Room Simulation requires Channel 1 or a mono sum. Diffuse Field works with any input."
                     :"Click or use Up and Down to load a sound. This clears solos and releases Freeze. Routing stays fixed.";
            overlay.caption.setText(note,dontSendNotification);
        }
        else if(layer=="Creative changes") overlay.caption.setText(modified.isEmpty()?"All Creative controls are at their defaults.":"Select a changed control to edit it. Reset keeps decay, room, mix and routing as set.",dontSendNotification);
        else if(layer=="Find") overlay.caption.setText("Search by name or description. Select a control to go to it.",dontSendNotification);
        String hint;
        if(tab()=="Room"){
            auto geometry=proc.roomSettings().geometry;
            auto d=geometry.dimensions;
            sv::RoomEstimate estimate(geometry);
            hint=String(roundToInt(d[0]*d[1]*d[2]))+ui::text(" m³    ·    Physical decay   ")+String(estimate.seconds[1],2)+" s";
            if(model.get("travel")>.5f) hint+=ui::text("    ·    Travel   ")+ui::number(estimate.travelMs)+" ms";
        }else if(tab()=="Materials")hint="Choose Custom to edit absorption.";
        else if(tab()=="Position")hint="Drag S or L. Hold Shift to move the other marker.";
        else if(tab()=="Reflections")hint=model.get("earlyMute")?"Unmute early reflections to edit these settings.":"Times are relative to the direct sound.";
        else if(tab()=="Texture")hint=model.get("motion")?"Motion rate controls how fast diffusion changes.":"Raise Diffusion motion to adjust Motion rate.";
        else if(tab()=="Tone")hint=proc.linked()?"Physical decay is set by the room materials.":"Adjust bass and treble decay relative to the midrange.";
        else if(tab()=="Space")hint=!model.get("bias")?"Set a direction, then raise Spatial Focus."
            :std::abs(model.get("elevation"))==90?"Azimuth has no effect directly above or below.":"Positive azimuth turns left from front.";
        else if(tab()=="Evolution"){
            const bool moving=model.get("sway")>0;
            if(model.get("freeze")) hint="Freeze pauses Sway.";
            else if(moving && model.get("bias")>=75)
                hint=model.get("expansion")?"High Spatial Focus can mask Sway.":"Lower Spatial Focus and try 75% Expansion.";
            else if(!model.get("expansion"))
                hint=moving?"Raise Expansion to hear Sway more clearly.":"Raise Expansion to aim the tail.";
            else if(moving && std::abs(model.get("startEl"))==90)
                hint="Set Start elevation near 0 degrees to hear Sway.";
            else hint=moving?"The tail swings as it spreads.":"Each sound starts focused, then spreads.";
        }
        caption.setText(hint,dontSendNotification);
        preview.update(room && !session.creative && (tab()=="Room" || tab()=="Position"));
        if(relayout) resized();
        else if(layer=="Find" || layer=="Creative changes" || layer=="Presets") layoutBody(overlay.viewport,layer);
        repaint();body.repaint();
    }
    void timerCallback() override {
        refresh();
        preview.animate(layer.isEmpty());
        meters.update(proc.inPeak.exchange(0),proc.outPeak.exchange(0));
    }
    void restoreSize(){
        int w=proc.editorWidth.load(),h=proc.editorHeight.load();
        if(auto* display=Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())){
            w=jmin(w,jmax(Processor::minWidth,display->userArea.getWidth()-40));
            h=jmin(h,jmax(Processor::minHeight,display->userArea.getHeight()-80));
        }
        setSize(w,h);
    }
    void layoutBank(const String& current,const StringArray& names){
        int w=viewport.getWidth(),h=viewport.getHeight();
        body.divider=body.evolutionHeader=0;
        for(auto name:{"Space","Evolution"}){
            auto& reset=button("Reset "+String(name));
            reset.setVisible(current==name);
            reset.setBounds(caption.getRight()+5,caption.getBounds().getCentreY()-13,123,26);
        }
        auto dials=[&](StringArray ids,Box r){
            int index=0;
            for(auto& id:ids){
                auto& item=row(id);
                item.dial(true);
                auto col=Box(r.getX()+r.getWidth()*index/ids.size(),r.getY(),r.getWidth()/ids.size(),r.getHeight());
                // Give both vertical labels room at the minimum editor width.
                if(current=="Space" && ids.size()==5) {
                    constexpr int inset[]{0,9,21,14,7,0};
                    int offset=jlimit(0,21,490-r.getWidth());
                    col.setLeft(col.getX()+inset[index]*offset/21);
                    col.setRight(r.getX()+r.getWidth()*(index+1)/5+inset[index+1]*offset/21);
                }
                item.setBounds(col.withSizeKeepingCentre(col.getWidth(),jmin(col.getHeight(),ids.size()<4?158:134)));
                ++index;
            }
        };
        auto strip=[&](String id,Box b){
            auto& item=row(id);
            if(item.control==&item.slider)item.dial(false);
            item.setBounds(b);
        };
        Box r(0,0,w,h);
        if(current=="Decay"){
            int top=compact()?33:38;
            int bottom=jmin(150,(h-top)/2),split=h-bottom;
            int size=jmin(134,split-top-4);
            int left=(w-size-175)/2;
            strip("tailModel",r.removeFromTop(top));
            row("rt").dial(true);
            row("rt").setBounds(left,top,size+145,split-top);
            row("long").setBounds(left+size+138,(split+top)/2-2,42,29);
            body.divider=split-1;
            dials({"pre","buildup","low","high","diffuse"},r.removeFromBottom(jmin(133,bottom)));
        }else if(current=="Materials"){
            // Pair the active material and the editable broadband value by face.
            int pitch=jlimit(39,56,h/7);
            if(h<7*pitch)w-=viewport.getScrollBarThickness()+2;
            int mid=jmax(202,w/2);
            for(int i=0;i<6;i++){
                strip(names[2*i],{0,i*pitch,mid,pitch});
                strip(names[2*i+1],{mid,i*pitch,w-mid,pitch});
            }
            strip("wallHF",{0,6*pitch,w,pitch});
            h=jmax(h,7*pitch);
        }else if(current=="Room"){
            int rowHeight=jlimit(31,45,h/7);
            strip("tailModel",r.removeFromTop(rowHeight));
            strip("travel",r.removeFromBottom(rowHeight));
            strip("reference",r.removeFromBottom(rowHeight));
            strip("modes",r.removeFromBottom(rowHeight));
            dials({"length","width","heightM"},r);
        }else if(current=="Reflections"){
            strip("bounces",r.removeFromTop(45));
            dials({"roomMemory"},r);
        }else if(current=="Evolution"){
            body.evolutionHeader=compact()?20:25;
            r.removeFromTop(body.evolutionHeader);
            auto upper=r.removeFromTop(r.getHeight()/2);
            dials({"expansion","startAz","sway","upperTime"},upper);
            dials({"focusTone","startEl","swayRate","lowerTime"},r);
        }else{
            if(current=="Texture")strip("diffuse",r.removeFromTop(40));
            if(current=="Tone")strip("colour",r.removeFromTop(40));
            auto upper=r.removeFromTop(r.getHeight()/2);
            body.divider=r.getY();
            upper.removeFromBottom(2);r.removeFromTop(3);
            if(current=="Position"){
                dials({"sx","sy","sz"},upper);dials({"lx","ly","lz"},r);
            }else if(current=="Texture"){
                dials({"texture","modulation"},upper);dials({"motion","speed"},r);
            }else if(current=="Tone"){
                dials({"low","high"},upper);dials({"upper","lower"},r);
            }else if(current=="Space"){
                dials({"bias","azimuth","elevation"},upper);
                dials({"height","spread","yaw","pitch","roll"},r);
            }
        }
        body.setSize(w,h);
        body.repaint();
    }
    void layoutBody(Viewport& view,const String& current){
        auto& content=*view.getViewedComponent();
        auto it=ui::sections.find(current);
        StringArray names;
        if(it!=ui::sections.end()) names=it->second;
        bool list=current=="Find" || current=="Creative changes";
        int w=view.getWidth()-(list?view.getScrollBarThickness()+5:0),y=0;
        for(auto& [id,item]:rows) if(item->getParentComponent()==&content) item->setVisible(names.contains(id));
        if(&view==&viewport)return layoutBank(current,names);
        routingInput.setVisible(current=="Routing");
        if(routingInput.isVisible()){routingInput.setBounds(0,y,w,42);y+=42;}
        for(auto& id:names){
            int h=id=="memory"?52:42;
            row(id).setBounds(0,y,w,h);y+=h;
        }
        auto put=[&](const String& id,bool visible){
            auto& b=button(id);
            b.setVisible(visible);
            if(visible){b.setBounds(4,y,w-8,38);y+=38;}
        };
        testNote.setVisible(current=="Routing");
        if(testNote.isVisible()){testNote.setBounds(0,y,w,42);y+=42;}
        for(auto id:{"Run ACN test (-40 dBFS)","Stop ACN test"}) button(id).setVisible(current=="Routing");
        if(current=="Routing"){
            button("Run ACN test (-40 dBFS)").setBounds(4,y+3,w-204,30);
            button("Stop ACN test").setBounds(w-194,y+3,190,30);
            y+=36;
        }
        bool presets=current=="Presets";
        auto& undo=button("Preset undo");
        undo.setVisible(presets);
        undo.setEnabled(!session.undo.empty());
        undo.setBounds(overlay.close.getBounds().translated(-90,0));
        int xTab=0;
        for(auto& group:ui::presetCategories){
            auto& category=button(group.name);
            category.setVisible(presets);
            category.setToggleState(&group==presetPage,dontSendNotification);
            category.setBounds(xTab,0,146,34); xTab+=146;
        }
        presetScope.setVisible(presets);
        presetScope.setBounds(undo.getX()-210,undo.getY(),198,undo.getHeight());
        presetFilter.setVisible(presets);
        presetList.setVisible(presets);
        if(presetList.isVisible()){
            presetFilter.setBounds(w-181,1,178,30);
            presetList.setBounds(0,36,w,jmax(0,view.getHeight()-36));
            presetList.update(fullRecall() || !model.spatial(),presetPage,presetFilter.getSelectedItemIndex(),activeSound);
            y=presetList.getBottom();
        }
        for(auto& e:catalogue){
            String id=e.id;
            bool hit=current=="Find" || (current=="Creative changes" && modified.contains(id));
            if(hit && current=="Find"){
                auto haystack=id+" "+ui::text(e.label)+" "+ui::text(e.hostName)+" "+ui::text(e.help)+" "+e.section;
                if(String(e.section)=="Bottom toolbar")haystack+=" mix";
                if(id!="hoa")haystack+=" "+row(id).help.getButtonText();
                hit=haystack.containsIgnoreCase(overlay.query.getText().trim());
            }
            auto key="find-"+id;
            if(hit){
                auto& result=button(key);
                auto& fields=result.getProperties();
                bool active=model.active(id);
                String label=ui::text(e.label);
                String value=id=="source" && proc.ambisonic()?"Ambisonic":model.formatted(id);
                String section=ui::text(e.section);
                fields.set("active",active);
                fields.set("label",label);
                fields.set("section",section);
                fields.set("value",active?value:String("Inactive"));
                result.setButtonText(label+"   "+value+"   "+section+(active?"":"   (inactive)"));
                result.repaint();
            }
            put(key,hit);
        }
        put("Reset Creative",current=="Creative changes" && !modified.isEmpty());
        if(current=="Find" && y==0) overlay.caption.setText("No matching controls. Try a different name or description.",dontSendNotification);
        content.setSize(w,jmax(y,view.getHeight()));
    }
public:
    explicit Panel(Processor& p):AudioProcessorEditor(p),proc(p),model(p),session(ui::sessionFor(p)),actions(model,session),
        preview(model,actions,session,[this](String id){changed(id);}),
        routingInput(model,actions,"source",cursor,[this](String k){explain(k);},[this](String k){changed(k);}){
        style.accent(accent());
        setLookAndFeel(&style);
        addAndMakeVisible(viewport);viewport.setViewedComponent(&body,false);
        viewport.setScrollBarsShown(true,false);
        overlay.body.addChildComponent(testNote);
        overlay.body.addChildComponent(routingInput);
        routingInput.choice.setName("Routing input");
        routingInput.help.setName("Routing input help");
        testNote.setFont(ui::type(12));testNote.setColour(Label::textColourId,ui::amber);
        testNote.setText("ACN test clears the tail and replaces the output. Monitor quietly. Mute reverb silences the test.",dontSendNotification);
        addAndMakeVisible(preview);
        overlay.dismiss=[this]{navigate({});};
        overlay.query.onTextChange=[this]{
            if(layer=="Find"){overlay.viewport.setViewPosition(0,0);refresh(true);}
        };
        for(auto* label:{&caption,&help}){
            addAndMakeVisible(label);
            label->setFont(ui::type(12.5f));
            label->setColour(Label::textColourId,ui::muted);
        }
        caption.setName("Tab guidance");
        help.setName("Help");help.setMinimumHorizontalScale(1.f);
        help.setBorderSize(BorderSize<int>(0,4,0,6));
        addAndMakeVisible(meters);
        message(ui::text("Click an underlined name for help.  •  Shift-drag for fine control. Double-click to reset."));
        for(auto& e:catalogue){
            String id=e.id;
            add("find-"+id,[this,id]{jump(id);},&overlay.body);
            if(id=="hoa") continue;
            auto item=std::make_unique<Row>(model,actions,id,cursor,[this](String k){explain(k);},[this](String k){changed(k);});
            if(id=="source" || id=="roomMode" || id=="freeze" || String(e.section)=="Sound components"){
                addAndMakeVisible(*item->control);
                if(id=="source" || id=="roomMode"){
                    item->choice.setColour(ComboBox::textColourId,ui::amber);
                    item->help.onDark=true;
                    item->help.setButtonText(id=="source"?"INPUT":"REVERB MODEL");
                    addAndMakeVisible(item->help);
                }
                if(id.endsWith("Db")){
                    int i=ui::parts.indexOf(id.dropLastCharacters(2));
                    item->help.setButtonText(ui::partNames[i]);
                    addAndMakeVisible(item->help);
                    item->slider.setTextBoxStyle(Slider::TextBoxRight,false,74,23);
                }
                if(id.endsWith("Mute") || id.endsWith("Solo"))
                    item->toggle.setColour(TextButton::buttonOnColourId,id.endsWith("Mute")?ui::copper:ui::amber);
            }else if(String(e.section)=="Bottom toolbar"){
                addAndMakeVisible(*item->control);
                if(item->control==&item->slider){
                    item->help.setButtonText(id=="trim"?"Input":"Reverb");
                    addAndMakeVisible(item->help);
                    item->slider.setTextBoxStyle(Slider::TextBoxRight,false,70,24);
                }else item->toggle.setColour(TextButton::buttonOnColourId,ui::copper);
            }else if(String(e.section)=="Routing") overlay.body.addChildComponent(*item);
            else body.addChildComponent(*item);
            if(id=="focusTone")item->help.setButtonText(ui::text("Bass ↔ treble"));
            rows[id]=std::move(item);
        }
        add("Acoustic",[this]{workspace(false);});
        add("Creative",[this]{workspace(true);});
        for(auto& [name,group]:ui::sections) if(name!="Routing"){
            add(name,[this,name]{tab()=name;navigate({});});
            button(name).getProperties().set("tab",true);
        }
        add("Presets",[this]{navigate("Presets");});
        add("Preset undo",[this]{actions.undo();refresh(true);help.setText("Undid the last edit.",dontSendNotification);},&overlay.card);
        button("Preset undo").setButtonText("Undo");
        for(auto& group:ui::presetCategories){
            add(group.name,[this,&group]{presetPage=&group;refresh(true);},&overlay.body);
            button(group.name).getProperties().set("tab",true);
        }
        overlay.card.addChildComponent(presetScope);
        presetScope.setName("Preset recall");
        presetScope.addItemList({"Keep routing and trims","All settings"},1);
        presetScope.onChange=[this]{refresh(true);};
        overlay.body.addChildComponent(presetFilter);
        presetFilter.setName("Preset model");
        presetFilter.addItemList({"All models","Diffuse Field","Room Simulation"},1);
        presetFilter.setSelectedItemIndex(0,dontSendNotification);
        presetFilter.onChange=[this]{refresh(true);};
        overlay.body.addChildComponent(presetList);
        add("Find a control",[this]{navigate("Find");});
        add("Changes",[this]{navigate("Creative changes");});
        add("Output",[this]{navigate("Routing");});
        components.setName("Sound components");
        components.setInterceptsMouseClicks(false,false);
        components.setFont(ui::type(14,false,true));
        components.setColour(Label::textColourId,ui::amber);
        components.setBorderSize(BorderSize<int>(0));
        addAndMakeVisible(components);
        add("Clear solos",[this]{actions.solo(0);changed("");message("All solos cleared.");});
        add("Undo",[this]{actions.undo();changed("");message("Undid the last edit.");});
        for(int i=0;i<2;i++) add(i?"B":"A",[this,i]{if(session.bank!=i){actions.compare(false);changed("");}});
        add("Copy",[this]{actions.compare(true);changed("");message("Copied the current sound to the other slot.");});
        add("Clear tail",[this]{proc.command=2;message("Tail cleared. Channel test stopped.");});
        add("Run ACN test (-40 dBFS)",[this]{proc.command=1;message("ACN test replaces the output. Use Stop test or Clear tail to stop.");},&overlay.body);
        add("Stop ACN test",[this]{proc.command=2;message("Channel test stopped. Tail cleared.");},&overlay.body);
        button("Stop ACN test").setButtonText("Stop test and clear tail");
        addChildComponent(surfaces);
        surfaces.setName("All surfaces");
        surfaces.setText("All surfaces",dontSendNotification);
        surfaces.addItemList({"Reflective (8%)","Mixed (varies by surface)","Absorbent (80%)"},1);
        surfaces.onChange=[this]{
            int i=surfaces.getSelectedItemIndex();
            if(i<0) return;
            surfaces.setText("All surfaces",dontSendNotification);
            actions.surfaces(i);
            refresh(true);
            message("All six surfaces set to Custom. "+surfaces.getItemText(i)+" applied.");
        };
        for(auto name:{"Space","Evolution","Creative"}){
            auto reset=[this,name]{actions.reset(name);changed("");message(String(name)+" settings reset.");};
            auto key="Reset "+String(name);
            add(key,reset,key=="Reset Creative"?&overlay.body:nullptr);
        }
        addChildComponent(overlay);
        // setResizeLimits constrains the current bounds and can call resized().
        restoreSize();
        setResizable(true,false);
        setResizeLimits(Processor::minWidth,Processor::minHeight,Processor::maxWidth,Processor::maxHeight);
        sendLookAndFeelChange();refresh(true);
        proc.inPeak=0;proc.outPeak=0;
        startTimerHz(30);
    }
    ~Panel() override {stopTimer();actions.endDrag();viewport.setViewedComponent(nullptr,false);setLookAndFeel(nullptr);}
    bool keyPressed(const KeyPress& key) override {
        if(layer=="Presets" && presetList.isVisible() && presetList.keyPressed(key))return true;
        if(key==KeyPress::escapeKey && layer.isNotEmpty()){navigate({});return true;}
        return false;
    }
    void resized() override {
        if(getWidth()<1 || buttons.empty()) return;
        proc.editorWidth=jlimit(Processor::minWidth,Processor::maxWidth,getWidth());
        proc.editorHeight=jlimit(Processor::minHeight,Processor::maxHeight,getHeight());
        auto r=getLocalBounds().reduced(21,0);
        auto put=[&](String id,Box b){auto& c=button(id);c.setBounds(b);c.setVisible(true);};
        auto head=r.removeFromTop(headerHeight()).reduced(0,(headerHeight()-32)/2);
        put("Find a control",head.removeFromRight(139));head.removeFromRight(10);
        put("Copy",head.removeFromRight(58));
        put("B",head.removeFromRight(36));put("A",head.removeFromRight(36));
        head.removeFromRight(10);put("Undo",head.removeFromRight(34));
        head.removeFromRight(10);put("Presets",head.removeFromRight(185));
        r.removeFromTop(routingHeight());
        for(int i=0;i<4;i++){
            auto b=routeSlot(i);
            if(i<2){
                auto& item=row(i?"roomMode":"source");
                item.help.setBounds(b.removeFromTop(18));
                item.choice.setBounds(b);
            }else if(i==2) put("Output",b.withTrimmedTop(18));
            else{
                components.setBounds(b.withTrimmedTop(18));
                button("Clear solos").setBounds(b.removeFromTop(18).removeFromRight(78).expanded(0,2).translated(0,-2));
            }
        }
        auto parts=r.removeFromTop(stripHeight());
        int channel=parts.getWidth()/3;
        for(auto& id:ui::parts){
            auto b=parts.removeFromLeft(channel).reduced(0,compact()?9:14);
            if(id!="direct")b.removeFromLeft(20);
            if(id!="late")b.removeFromRight(20);
            auto& gain=row(id+"Db");
            auto top=b.removeFromTop(24);
            row(id+"Solo").toggle.setBounds(top.removeFromRight(42));top.removeFromRight(4);
            row(id+"Mute").toggle.setBounds(top.removeFromRight(42));
            gain.help.setBounds(top);
            gain.slider.setBounds(b.removeFromBottom(32));
        }
        auto workspace=r.removeFromTop(compact()?40:56).reduced(0,compact()?4:12);
        put("Acoustic",workspace.removeFromLeft(123));put("Creative",workspace.removeFromLeft(123));
        put("Changes",workspace.removeFromRight(155));
        auto nav=r.removeFromTop(compact()?32:34);
        for(auto& name:ui::acoustic) button(name).setVisible(false);
        for(auto& name:ui::creative) button(name).setVisible(false);
        const int widths[]={74,81,100,session.creative?111:85,session.creative?85:111};
        int index=0;
        for(auto& name:session.creative?ui::creative:ui::acoustic)
            put(name,nav.removeFromLeft(widths[index++]));
        auto status=r.removeFromBottom(57);
        meters.setBounds(status.removeFromRight(jlimit(302,420,r.getWidth()*37/100)));
        help.setFont(ui::type(getWidth()<920?11.5f:12.5f));
        help.setBounds(status.withTrimmedLeft(24));
        auto foot=r.removeFromBottom(48).reduced(0,9);
        put("Clear tail",foot.removeFromRight(105));foot.removeFromRight(8);
        row("freeze").toggle.setBounds(foot.removeFromRight(112));
        int gap=jlimit(12,26,getWidth()/50);
        foot.removeFromRight(gap);
        auto level=[&](String id,String mute,Box area){
            row(id).help.setBounds(area.removeFromLeft(id=="trim"?45:57));
            row(mute).toggle.setBounds(area.removeFromRight(48).reduced(0,3));
            area.removeFromRight(6);
            row(id).slider.setBounds(area);
        };
        level("trim","mute",foot.removeFromLeft((foot.getWidth()-gap)/2-6));
        foot.removeFromLeft(gap);
        level("wet","silence",foot);
        r.reduce(0,compact()?9:15);
        preview.setBounds(r.removeFromRight(int((r.getWidth()-19)*.47)));r.removeFromRight(19);
        surfaces.setVisible(tab()=="Materials");
        caption.setVisible(tab()!="Decay");
        if(caption.isVisible()){
            auto header=r.removeFromTop(compact()?31:37);
            if(tab()=="Space" || tab()=="Evolution")header.removeFromRight(128);
            if(surfaces.isVisible())surfaces.setBounds(header.removeFromRight(134).withSizeKeepingCentre(130,27));
            caption.setBounds(header);
        }
        viewport.setBounds(r);
        layoutBody(viewport,tab());
        if(overlay.isVisible()){
            overlay.setBounds(getLocalBounds());
            overlay.layout(layer);
            layoutBody(overlay.viewport,layer);
        }
    }
    Box routeSlot(int i) const {
        int w=(getWidth()-14)/4;
        return {26+w*i,headerHeight()+routingHeight()/2-19,w-30,38};
    }
    void paint(Graphics& g) override {
        using namespace ui;
        grad(g,getLocalBounds(),face,Colour(0xff292623));g.fillAll();
        auto r=getLocalBounds();
        auto band=[&](Box b,Colour first,Colour last){
            grad(g,b,first,last);g.fillRect(b);g.setColour(line);g.fillRect(b.withHeight(1));
        };
        auto head=r.removeFromTop(headerHeight());
        band(head,face,Colour(0xff2b2825));
        g.setColour(amber);float x=22;
        for(int h:{7,16,26,32,20,11,17,23,15,8}){
            g.fillRoundedRectangle(float(x),float(head.getCentreY()-h/2),2.f,float(h),1);x+=3.6f;
        }
        g.setColour(ink);g.setFont(type(24,true,false,-.035f));
        const String name=proc.getName();
        g.drawText(name,70,0,165,headerHeight(),Justification::centredLeft);
        const int versionX=70+GlyphArrangement::getStringWidthInt(g.getCurrentFont(),name)+10;
        g.setColour(muted);g.setFont(type(12,false,true));
        g.drawText("v" JucePlugin_VersionString,versionX,4,110,headerHeight(),Justification::centredLeft);
        auto routing=r.removeFromTop(routingHeight());
        band(routing,Colour(0xff191715),Colour(0xff23201c));
        for(int i=1;i<4;i++){
            auto b=routeSlot(i);
            g.setColour(line);g.fillRect(b.getX()-19,b.getY(),1,b.getHeight());
            if(i>=2){
                g.setFont(type(10.5f,true,false,.09f));g.setColour(ink);
                g.drawText(i==2?"OUTPUT":lastSolo>0?"SOLO ACTIVE":"SOUND COMPONENTS",b.removeFromTop(18),Justification::centredLeft);
            }
        }
        auto channels=r.removeFromTop(stripHeight());
        band(channels,face,Colour(0xff33302d));
        g.setColour(line);
        for(int i=1;i<3;i++)g.fillRect(21+i*((getWidth()-42)/3),channels.getY()+15,1,stripHeight()-30);
        g.fillRect(r.withHeight(1));
        g.setColour(dark);g.fillRect(0,button("Decay").getBottom()-1,getWidth(),1);
        if(warning.isNotEmpty()){
            font(g,12,true);g.setColour(amber);
            g.drawFittedText(warning,275,r.getY(),getWidth()-459,compact()?40:56,Justification::centred,2);
        }
        band(r.removeFromBottom(57),well,well);
        auto levels=r.removeFromBottom(48);
        band(levels,face,base);
        g.setColour(line);
        for(int x:{(row("mute").toggle.getRight()+row("wet").help.getX())/2,
                   (row("silence").toggle.getRight()+row("freeze").toggle.getX())/2})
            g.fillRect(x,levels.getY()+10,1,28);
        g.setColour(amber);font(g,12,true);
        g.drawEllipse(22.f,getHeight()-36.f,15.f,15.f,1.2f);
        g.drawText("?",22,getHeight()-36,15,15,Justification::centred);
    }
};
