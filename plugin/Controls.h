#pragma once
#include "Widgets.h"

namespace ui {
inline WorkspaceSession& sessionFor(Processor& p){
    if(!p.session) p.session=std::make_shared<WorkspaceSession>();
    return *p.session;
}
inline const StringArray acoustic{"Decay","Room","Materials","Position","Reflections"};
inline const StringArray creative{"Decay","Texture","Tone","Space","Evolution"};
inline const StringArray parts{"direct","early","late"};
inline const StringArray partNames{"Direct sound","Early reflections","Late reverb"};
inline const std::map<String,StringArray> sections{
    {"Decay",{"tailModel","rt","long","pre","buildup","low","high","diffuse"}},
    {"Room",{"length","width","heightM","tailModel"}},
    {"Materials",{"rearMat","rearWall","frontMat","frontWall","rightMat","rightWall","leftMat","leftWall","floorMat","floorWall","ceilingMat","ceilingWall","wallHF"}},
    {"Position",{"sx","sy","sz","lx","ly","lz"}},
    {"Reflections",{"bounces","roomMemory"}},
    {"Texture",{"diffuse","texture","modulation","motion","speed"}},
    {"Tone",{"low","high","colour","upper","lower"}},
    {"Space",{"envelopment","bias","azimuth","elevation","height","spread","yaw","pitch","roll"}},
    {"Evolution",{"upperTime","lowerTime","expansion","startAz","startEl","focusTone","sway","swayRate"}},
    {"Routing",{"memory","order","norm","size"}},
    {"Mix",{"trim","mute","wet","silence"}}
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
    Component body;
    Viewport viewport;
    ui::Preview preview;
    ui::Overlay overlay;
    Component::SafePointer<Component> returnFocus;
    Row routingInput;
    std::map<String,std::unique_ptr<Row>> rows;
    std::map<String,std::unique_ptr<TextButton>> buttons;
    Label help,caption,testNote;
    ui::PeakMeters meters;
    Label tailPresets,surfacePresets,resets;
    String layer,warning;
    StringArray modified;
    int revision=-1,lastSolo=-1,lastWidth=-1,lastInputs=-1,lastFaults=-1;
    ui::Values previous;
    bool lastRoom=false;
    bool compact() const {return getHeight()<740;}
    int stripHeight() const {return compact()?90:100;}
    String& tab(){return session.tabs[int(session.creative)];}
    Colour accent() const {return session.creative?ui::rust:ui::green;}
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
        message(ui::text(info.help)+ui::text("     Default · ")+model.formatted(id,true));
    }
    void changed(const String& id){
        if(id.isNotEmpty()){
            auto& e=model.entries.at(id);
            String v=id=="source" && proc.ambisonic()?"Ambisonic":model.formatted(id);
            message(ui::text(e.info.label)+ui::text("  ·  ")+v);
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
        else if(section=="Mix") navigate("Mix");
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
        row("roomMode").help.setButtonText(model.spatial()?"MODEL  /  FIXED BY INPUT":"REVERB MODEL");
        button("Copy").setButtonText(session.bank?ui::text("B → A"):ui::text("A → B"));
        for(auto& t:ui::acoustic){
            if(room) button(t).setEnabled(true);
            toggle(t,tab()==t);
            button(t).setEnabled(t=="Decay" || room);
        }
        for(auto& t:ui::creative) toggle(t,tab()==t);
        button("Changes").setButtonText(modified.isEmpty()?"No creative changes":"Creative changes ("+String(modified.size())+")");
        button("Changes").setColour(TextButton::buttonColourId,modified.isEmpty()?Colours::white:Colour(0xffffefcf));
        for(auto name:{"Reflective","Mixed","Absorbent"}) button(name).setEnabled(room);
        button("Reset Creative").setEnabled(!modified.isEmpty());
        button("Output").setButtonText(String(proc.activeWidth())+ui::text(" ch · ACN / ")+model.formatted("norm"));
        int mask=model.audibleMask(lastSolo?lastSolo:allowed);
        if(room && proc.linked() && sv::RoomEstimate(proc.roomSettings().geometry).silent) mask&=1;
        static const char* summaries[]={"All silent","Direct only","Early only","Direct + early","Late only","Direct + late","Early + late","All three"};
        button("Monitor").setButtonText(String(summaries[mask])+(lastSolo?"  /  Clear solos":"  /  Mix"));
        button("Monitor").setColour(TextButton::buttonColourId,lastSolo?Colour(0xffffe2a1):Colours::white);
        button("Input").setButtonText("Input   "+(model.get("mute")?String("Muted"):model.formatted("trim")));
        button("Reverb").setButtonText("Reverb   "+(model.get("silence")?String("Muted"):model.formatted("wet")));
        warning=model.warning();
        if(faults) warning="Audio faults: "+String(faults);
        if(layer=="Routing") overlay.caption.setText(proc.routingInfo()+(model.get("freeze")?"   /   Release Freeze to switch network.":""),dontSendNotification);
        else if(layer=="Mix") overlay.caption.setText("Reverb gain adjusts early reflections and the tail together. Direct sound has its own level.",dontSendNotification);
        else if(layer=="Presets") overlay.caption.setText("Tail presets release Freeze. Surface presets set all six materials to Custom.",dontSendNotification);
        else if(layer=="Creative changes") overlay.caption.setText(modified.isEmpty()?"No creative changes.":"These settings differ from their Creative defaults. Reset keeps decay, room, mix and routing as set.",dontSendNotification);
        else if(layer=="Find") overlay.caption.setText("Search by label, help text or host parameter ID.",dontSendNotification);
        if(tab()=="Materials") caption.setText("Choose Custom to edit absorption. Gray sliders show saved values.",dontSendNotification);
        else if((tab()=="Decay"||tab()=="Tone") && proc.linked())
            caption.setText("Physical decay. Saved manual values below ("+ui::number(proc.manualDecay())+" s).",dontSendNotification);
        else if(tab()=="Position") caption.setText("X forward, Y left, Z up. Drag S or L in the room view.",dontSendNotification);
        else if(!room && !session.creative) caption.setText("Choose a mono input and Room Simulation for room controls.",dontSendNotification);
        else caption.setText(tab()+ui::text("   ·   ")+(session.creative?"Creative":"Acoustic"),dontSendNotification);
        preview.update(room && !session.creative && tab()!="Decay");
        if(relayout) resized();
        else if(layer=="Find" || layer=="Creative changes") layoutBody(overlay.viewport,layer);
        repaint();body.repaint();
    }
    void timerCallback() override {
        refresh();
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
    void layoutBody(Viewport& view,const String& current){
        auto& content=*view.getViewedComponent();
        auto it=ui::sections.find(current);
        StringArray names;
        if(it!=ui::sections.end()) names=it->second;
        int w=view.getWidth()-view.getScrollBarThickness()-5,y=0;
        if(&view==&overlay.viewport){
            routingInput.setVisible(current=="Routing");
            if(routingInput.isVisible()){routingInput.setBounds(0,y,w,37);y+=37;}
        }
        for(auto& [id,item]:rows) if(item->getParentComponent()==&content) item->setVisible(names.contains(id));
        for(auto& id:names){
            auto& item=row(id);
            auto rule=String(model.entries.at(id).info.rule);
            bool hint=rule=="motion"||rule=="bias"||rule=="sway"||rule=="expansion"||rule=="colour"||rule=="early"||rule=="spatial";
            int rowHeight=&view==&viewport?jlimit(31,37,view.getHeight()/8):37;
            int h=hint||id.endsWith("Mat")?52:rowHeight;
            item.setBounds(0,y,w,h);y+=h;
        }
        auto put=[&](const String& id,bool visible){
            auto& b=button(id);
            b.setVisible(visible);
            if(visible){b.setBounds(4,y+3,w-8,30);y+=36;}
        };
        if(&view==&viewport){
            put("Reset Space",current=="Space");
            put("Reset Evolution",current=="Evolution");
            content.setSize(w,jmax(y,view.getHeight()));
            return;
        }
        testNote.setVisible(current=="Routing");
        if(testNote.isVisible()){testNote.setBounds(0,y,w,30);y+=30;}
        for(auto id:{"Run ACN test (-40 dBFS)","Stop ACN test"}) button(id).setVisible(current=="Routing");
        if(current=="Routing"){
            button("Run ACN test (-40 dBFS)").setBounds(4,y+3,w-204,30);
            button("Stop ACN test").setBounds(w-194,y+3,190,30);
            y+=36;
        }
        auto group=[&](Label& heading,const StringArray& keys){
            heading.setVisible(current=="Presets");
            heading.setBounds(0,y,w,26);
            int width=w/keys.size(),x=0;
            for(auto& key:keys){
                button(key).setVisible(current=="Presets");
                button(key).setBounds(x+4,y+26,width-8,32);
                x+=width;
            }
            if(current=="Presets") y+=70;
        };
        group(tailPresets,{"Neutral Test","Surround Hall","Suspended Field"});
        group(surfacePresets,{"Reflective","Mixed","Absorbent"});
        group(resets,{"Preset reset Space","Preset reset Evolution"});
        for(auto& e:catalogue){
            String id=e.id;
            bool hit=current=="Find" || (current=="Creative changes" && modified.contains(id));
            if(hit && current=="Find"){
                auto haystack=id+" "+ui::text(e.label)+" "+ui::text(e.hostName)+" "+ui::text(e.help)+" "+e.section;
                hit=haystack.containsIgnoreCase(overlay.query.getText().trim());
            }
            auto key="find-"+id;
            if(hit) button(key).setButtonText(ui::text(e.label)+"     /     "+model.formatted(id)+"     /     "+e.section+
                (model.active(id)?"":"   (inactive)"));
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
        for(auto* heading:{&tailPresets,&surfacePresets,&resets}){
            overlay.body.addChildComponent(heading);
            heading->setFont(Font(FontOptions(14.f,Font::bold)));
        }
        tailPresets.setText("Tail presets",dontSendNotification);
        surfacePresets.setText("Surface presets (Room Simulation)",dontSendNotification);
        resets.setText("Reset a section",dontSendNotification);
        testNote.setFont(Font(FontOptions(13.f)));
        testNote.setText("ACN test clears the tail and replaces the output. Monitor quietly. Mute reverb silences the test.",dontSendNotification);
        addAndMakeVisible(preview);
        overlay.dismiss=[this]{navigate({});};
        overlay.query.onTextChange=[this]{
            if(layer=="Find"){overlay.viewport.setViewPosition(0,0);refresh(true);}
        };
        for(auto* label:{&caption,&help}){
            addAndMakeVisible(label);
            label->setFont(Font(FontOptions(14.f)));
            label->setColour(Label::textColourId,ui::muted);
        }
        help.setName("Help");help.setMinimumHorizontalScale(.9f);
        addAndMakeVisible(meters);
        message(ui::text("Click an underlined name for help.  •  Shift-drag for fine control. Double-click a slider to reset."));
        for(auto& e:catalogue){
            String id=e.id;
            add("find-"+id,[this,id]{jump(id);},&overlay.body);
            if(id=="hoa") continue;
            auto item=std::make_unique<Row>(model,actions,id,cursor,[this](String k){explain(k);},[this](String k){changed(k);});
            if(id=="source" || id=="roomMode" || id=="freeze" || String(e.section)=="Sound components"){
                addAndMakeVisible(*item->control);
                if(id=="source" || id=="roomMode"){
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
                    item->toggle.setColour(TextButton::buttonOnColourId,id.endsWith("Mute")?ui::rust:ui::amber);
            }else if(String(e.section)=="Mix" || String(e.section)=="Routing") overlay.body.addChildComponent(*item);
            else body.addChildComponent(*item);
            rows[id]=std::move(item);
        }
        add("Acoustic",[this]{workspace(false);});
        add("Creative",[this]{workspace(true);});
        for(auto& [name,group]:ui::sections) if(name!="Mix" && name!="Routing")
            add(name,[this,name]{tab()=name;navigate({});});
        add("Presets",[this]{navigate("Presets");});
        add("Find a control",[this]{navigate("Find");});
        add("Changes",[this]{navigate("Creative changes");});
        add("Output",[this]{navigate("Routing");});
        add("Monitor",[this]{if(proc.solos){actions.solo(0);changed("");}else navigate("Mix");});
        for(auto name:{"Input","Reverb","Mix"}) add(name,[this]{navigate("Mix");});
        add("Undo",[this]{actions.undo();changed("");message("Undid the last edit.");});
        for(int i=0;i<2;i++) add(i?"B":"A",[this,i]{if(session.bank!=i){actions.compare(false);changed("");}});
        add("Copy",[this]{actions.compare(true);changed("");message("Copied the current sound to the other slot.");});
        add("Clear tail",[this]{proc.command=2;message("Tail cleared. Channel test stopped.");});
        add("Run ACN test (-40 dBFS)",[this]{proc.command=1;message("ACN test replaces the output. Use Stop test or Clear tail to stop.");},&overlay.body);
        add("Stop ACN test",[this]{proc.command=2;message("Channel test stopped. Tail cleared.");},&overlay.body);
        button("Stop ACN test").setButtonText("Stop test and clear tail");
        int i=0;
        for(auto name:{"Neutral Test","Surround Hall","Suspended Field"}){
            add(name,[this,i,name]{actions.preset(i);navigate({});message(String(name)+" applied.");},&overlay.body);++i;
        }
        i=0;
        for(auto name:{"Reflective","Mixed","Absorbent"}){
            add(name,[this,i,name]{actions.surfaces(i);navigate({});message(String(name)+" surfaces applied.");},&overlay.body);++i;
        }
        for(auto name:{"Space","Evolution","Creative"}){
            auto reset=[this,name]{actions.reset(name);changed("");message(String(name)+" settings reset.");};
            auto key="Reset "+String(name);
            if(key=="Reset Creative") add(key,reset,&overlay.body);
            else{
                add(key,reset,&body);
                auto preset="Preset reset "+String(name);
                add(preset,reset,&overlay.body);
                button(preset).setButtonText(key);
            }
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
        if(key==KeyPress::escapeKey && layer.isNotEmpty()){navigate({});return true;}
        return false;
    }
    void resized() override {
        if(getWidth()<1 || buttons.empty()) return;
        proc.editorWidth=jlimit(Processor::minWidth,Processor::maxWidth,getWidth());
        proc.editorHeight=jlimit(Processor::minHeight,Processor::maxHeight,getHeight());
        auto r=getLocalBounds().reduced(14,0);
        auto put=[&](String id,Box b){auto& c=button(id);c.setBounds(b.reduced(3,3));c.setVisible(true);};
        auto head=r.removeFromTop(49).reduced(0,6);
        put("Find a control",head.removeFromRight(129));
        put("Copy",head.removeFromRight(70));
        put("B",head.removeFromRight(42));put("A",head.removeFromRight(42));
        put("Undo",head.removeFromRight(72));put("Presets",head.removeFromRight(90));
        auto strip=r.removeFromTop(64);strip.removeFromTop(24);strip.removeFromBottom(8);
        int w=strip.getWidth()/4;
        for(auto name:{"source","roomMode"}){
            auto slot=strip.removeFromLeft(w).reduced(4,1);
            row(name).help.setBounds(slot.getX()+1,51,slot.getWidth()-2,21);
            row(name).choice.setBounds(slot);
        }
        put("Output",strip.removeFromLeft(w));put("Monitor",strip);
        auto parts=r.removeFromTop(stripHeight());
        for(auto& id:ui::parts){
            auto b=parts.removeFromLeft(r.getWidth()/3).reduced(9,3);
            auto& gain=row(id+"Db");
            gain.help.setBounds(b.removeFromTop(compact()?22:26).removeFromLeft(126));
            gain.slider.setBounds(b.removeFromTop(compact()?30:32));
            row(id+"Mute").toggle.setBounds(b.removeFromLeft(b.getWidth()/2).reduced(3,4));
            row(id+"Solo").toggle.setBounds(b.reduced(3,4));
        }
        auto workspace=r.removeFromTop(compact()?36:44).reduced(0,compact()?1:4);
        put("Acoustic",workspace.removeFromLeft(110));put("Creative",workspace.removeFromLeft(110));
        put("Changes",workspace.removeFromRight(177));
        auto nav=r.removeFromTop(compact()?33:37);
        for(auto& name:ui::acoustic) button(name).setVisible(false);
        for(auto& name:ui::creative) button(name).setVisible(false);
        for(auto& name:session.creative?ui::creative:ui::acoustic)
            put(name,nav.removeFromLeft(jmin(132,r.getWidth()/5)));
        auto status=r.removeFromBottom(58);
        meters.setBounds(status.removeFromRight(jlimit(302,420,r.getWidth()*37/100)));
        help.setBounds(status.reduced(3,0));
        auto foot=r.removeFromBottom(41).reduced(0,2);
        put("Input",foot.removeFromLeft(145));put("Reverb",foot.removeFromLeft(145));put("Mix",foot.removeFromLeft(65));
        put("Clear tail",foot.removeFromRight(110));
        row("freeze").toggle.setBounds(foot.removeFromRight(113).reduced(4,3));
        r.reduce(0,compact()?3:5);
        preview.setBounds(r.removeFromRight(jlimit(320,552,int(r.getWidth()*.43))));r.removeFromRight(12);
        caption.setBounds(r.removeFromTop(compact()?25:36));
        viewport.setBounds(r);
        layoutBody(viewport,tab());
        if(overlay.isVisible()){
            overlay.setBounds(getLocalBounds());
            overlay.layout(layer);
            layoutBody(overlay.viewport,layer);
        }
    }
    void paint(Graphics& g) override {
        g.fillAll(Colours::white);
        ui::font(g,24,true);g.setColour(accent());
        g.drawText("SpatVerb",18,0,180,49,Justification::centredLeft);
        ui::font(g,13);g.setColour(ui::muted);
        g.drawText("0.11",127,2,60,49,Justification::centredLeft);
        g.setColour(ui::ink);g.fillRect(0,49,getWidth(),64);
        g.setColour(Colour(0xffcee1df));ui::font(g,13,true);
        int w=(getWidth()-28)/4;
        auto path=[&](String label,int i){g.drawText(label,20+i*w,52,w-6,20,Justification::centredLeft);};

        path("OUTPUT    /    ROUTING",2);path("SOUND COMPONENTS",3);
        g.setColour(ui::pale);g.fillRect(0,113,getWidth(),stripHeight());
        int width=(getWidth()-28)/3;
        for(int i=0;i<3;i++){
            auto id=ui::parts[i];
            if(i){g.setColour(ui::line);g.fillRect(14+i*width,113,1,stripHeight());}
            bool muted=model.get(id+"Mute")>.5f;
            String status=i==1 && !model.room()?"Unavailable":muted?"Muted":
                model.get(id+"Db")<=sv::gainFloor?"Off":
                lastSolo && !(lastSolo&(1<<i))?"Excluded":i==0 && model.inputOff()?"Input off":
                i>0 && model.reverbOff()?"Reverb off":lastSolo?"Solo":"On";
            g.setColour(status=="Muted"?ui::rust:status=="On"?accent():ui::muted);
            g.drawFittedText(status,145+i*width,116,width-142,compact()?22:26,Justification::centredRight,1);
        }
        if(warning.isNotEmpty()){
            ui::font(g,14,true);g.setColour(ui::rust);
            g.drawFittedText(warning,241,113+stripHeight(),getWidth()-440,compact()?36:44,Justification::centred,2);
        }
        g.setColour(ui::line);g.fillRect(0,getHeight()-99,getWidth(),1);
    }
};
