#pragma once
#include "Workspace.h"

#include "Readouts.h"

namespace ui {
inline MouseCursor helpCursor(){
    Image img(Image::ARGB,22,22,true);
    Graphics g(img);
    g.setColour(dark);g.fillEllipse(1.f,1.f,19.f,19.f);
    g.setColour(Colours::white);font(g,16,true);
    g.drawText("?",0,0,21,21,Justification::centred);
    return MouseCursor(img,10,10);
}
struct Help : TextButton {
    bool dim=false,onDark=false,modified=false;
    Help(const String& id,const String& name,const MouseCursor& cursor,Handler explain){
        setName("help-"+id);setTitle("Help for "+name);setButtonText(name);
        setMouseCursor(cursor);
        onClick=[id,explain]{explain(id);};
    }
    void paintButton(Graphics& g,bool over,bool) override {
        bool small=getProperties().contains("dial");
        auto name=getButtonText();
        float size=onDark?10.5f:small?(getWidth()<=100?11.5f:12.f):getWidth()<70?12.f:13.5f;
        g.setFont(type(size,true,false,onDark?.09f:0));
        auto bounds=getLocalBounds().reduced(1,0);
        bool dot=modified && !onDark;
        int w=jmin(bounds.getWidth()-(dot?8:0),GlyphArrangement::getStringWidthInt(g.getCurrentFont(),name)+1);
        if(small) bounds.setX(jmin((getWidth()-w)/2,getWidth()-w-(dot?7:0)));
        bounds.setWidth(w);
        g.setColour(over||hasKeyboardFocus(false)?amber:dim?muted:ink);
        g.drawFittedText(name,bounds,Justification::centredLeft,1,.85f);
        g.setColour(muted.withAlpha(.55f));
        for(int x=bounds.getX();x<bounds.getRight();x+=3) g.fillRect(x,getHeight()/2+(onDark?7:10),1,1);
        if(dot){
            g.setColour(dim?muted:amber);
            g.fillEllipse(float(bounds.getRight()+2),getHeight()*.5f-2,4.f,4.f);
        }
    }
};

// This taper belongs to the editor only. DAW automation keeps the original parameter range.
struct ParameterSlider final : Slider {
    bool level=false,mutedPath=false;
    float startX=0,lastX=0,startY=0,lastY=0,travel=0;
    double wheelRemainder=0;
    ParameterSlider(){
        setWantsKeyboardFocus(true);
        setSliderSnapsToMousePosition(false);
        setVelocityModeParameters(1,1,0,false);
    }
    double proportionOfLengthToValue(double x) override {
        if(!level) return Slider::proportionOfLengthToValue(x);
        if(x<.24) return jmap(x,0.,.24,getMinimum(),-24.);
        if(x<.45) return jmap(x,.24,.45,-24.,-12.);
        if(x<.78) return jmap(x,.45,.78,-12.,0.);
        return jmap(x,.78,1.,0.,getMaximum());
    }
    double valueToProportionOfLength(double x) override {
        if(!level) return Slider::valueToProportionOfLength(x);
        if(x< -24.) return jmap(x,getMinimum(),-24.,0.,.24);
        if(x< -12.) return jmap(x,-24.,-12.,.24,.45);
        if(x<0.) return jmap(x,-12.,0.,.45,.78);
        return jmap(x,0.,getMaximum(),.78,1.);
    }
    double parse(String input,const String& unit) const {
        input=input.trim().replace(text("−"),"-").replaceCharacter(',','.');
        if(input.endsWithIgnoreCase(unit)) input=input.dropLastCharacters(unit.length()).trimEnd();
        if(level && (input.equalsIgnoreCase("-inf") || input==text("-∞"))) return getMinimum();
        auto digits=(input.startsWithChar('+') || input.startsWithChar('-'))?input.substring(1):input;
        if(!digits.containsAnyOf("0123456789") || !digits.containsOnly("0123456789.")
            || digits.indexOfChar('.')!=digits.lastIndexOfChar('.')) return getValue();
        double v=input.getDoubleValue();
        return v>=getMinimum()-.00001 && v<=getMaximum()+.00001?v:getValue();
    }
    void mouseDown(const MouseEvent& e) override {
        if(!isEnabled() || !e.mods.isLeftButtonDown()) return;
        startX=lastX=e.position.x;startY=lastY=e.position.y;
        travel=0;
        // Keep small toolbar faders usable even at the minimum editor width.
        int minimum=getName()=="trim" || getName()=="wet"?128:1;
        int length=isRotary()?190:roundToInt(getPositionOfValue(getMaximum())-getPositionOfValue(getMinimum()));
        setMouseDragSensitivity(jmax(minimum,length));
        Slider::mouseDown(e);
    }
    void mouseDrag(const MouseEvent& e) override {
        travel+=(e.position.x-lastX+(isRotary()?lastY-e.position.y:0))*(e.mods.isShiftDown()?.1f:1.f);
        lastX=e.position.x;lastY=e.position.y;
        Slider::mouseDrag(e.withNewPosition(Point<float>{startX+travel,startY}));
    }
    void nudge(int steps,bool fine){
        double step=level?(fine?.1:.5):jmax(getInterval(),(getMaximum()-getMinimum())*(fine?.001:.01));
        double v=jlimit(getMinimum(),getMaximum(),getValue()+step*steps);
        if(v!=getValue()){
            ScopedDragNotification gesture(*this);
            setValue(v,sendNotificationSync);
        }
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel) override {
        // An unfocused fader must never hijack scrolling through a long list.
        if(!isEnabled() || !hasKeyboardFocus(false) || e.mods.isAnyMouseButtonDown()){
            Component::mouseWheelMove(e,wheel);
            return;
        }
        if(wheel.isInertial || wheel.deltaY==0) return;
        double motion=wheel.deltaY*(wheel.isReversed?-1.:1.);
        if(motion*wheelRemainder<0) wheelRemainder=0;
        wheelRemainder+=wheel.isSmooth?motion*10:(motion>0?1:-1);
        int steps=int(wheelRemainder);
        wheelRemainder-=steps;
        if(steps) nudge(jlimit(-4,4,steps),e.mods.isShiftDown());
    }
    bool keyPressed(const KeyPress& key) override {
        if(!isEnabled()) return false;
        int k=key.getKeyCode();
        if(k==KeyPress::returnKey){showTextBox();return true;}
        if(k!=KeyPress::leftKey && k!=KeyPress::rightKey && k!=KeyPress::upKey && k!=KeyPress::downKey)
            return Slider::keyPressed(key);
        nudge(k==KeyPress::leftKey || k==KeyPress::downKey?-1:1,key.getModifiers().isShiftDown());
        return true;
    }
    void paint(Graphics& g) override {
        Slider::paint(g);
        if(level && std::abs(getPositionOfValue(0)-getPositionOfValue(getValue()))>9){
            int x=roundToInt(getPositionOfValue(0));
            g.setColour(isEnabled()?muted:line);
            g.fillRect(x,getHeight()/2-10,1,20);
        }
        if(hasKeyboardFocus(false)){
            g.setColour(amber);
            g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.6f),4.f,1.2f);
        }
    }
};
// Peak of the active channels, before input trim and after the final mix respectively.
struct PeakMeters final : Component {
    struct Channel {
        float level=-100,peak=-100,hold=0;
        bool over=false;
        void update(float amplitude,float dt){
            float db=Decibels::gainToDecibels(amplitude,-100.f);
            level=jmax(db,level-30.f*dt);
            hold=jmax(0.f,hold-dt);
            if(db>=peak){peak=db;hold=1.f;}
            else if(hold==0) peak=jmax(level,peak-24.f*dt);
            over|=amplitude>=1.f;
        }
    } input,output;
    double previousTime=0;
    PeakMeters(){
        setName("Peak meters");
        setTitle("Input and output sample peaks in dBFS. Click to clear peak holds and overloads.");
        setMouseCursor(MouseCursor::PointingHandCursor);
    }
    void update(float in,float out){
        double now=Time::getMillisecondCounterHiRes();
        float elapsed=float((now-previousTime)*.001);
        previousTime=now;
        if(in==0 && out==0 && input.peak<=-100 && output.peak<=-100) return;
        input.update(in,elapsed);output.update(out,elapsed);
        repaint();
    }
    void mouseDown(const MouseEvent&) override {
        for(auto* c:{&input,&output}){c->over=false;c->peak=c->level;c->hold=0;}
        repaint();
    }
    void paint(Graphics& g) override {
        g.setColour(line);g.fillRect(0,6,1,getHeight()-12);
        const int start=45,end=getWidth()-58;
        auto x=[&](float db){return jmap(jlimit(-60.f,0.f,db),-60.f,0.f,float(start),float(end));};
        auto red=Colour(0xffbb382c);
        auto bar=[&](const Channel& c,const String& label,int y){
            g.setFont(type(10.5f,true));g.setColour(ink);
            g.drawText(label,9,y-9,33,18,Justification::centredLeft);
            for(int i=start;i<end;i+=5){
                auto active=i>=x(-1)?red:i>=x(-6)?Colour(0xffffd28c):amber;
                g.setColour(i<x(c.level)?active:line);
                g.fillRect(i,y-3,jmin(4,end-i),6);
            }
            if(c.peak> -60){
                g.setColour(ink);g.fillRect(roundToInt(x(c.peak))-1,y-6,2,12);
            }
            g.setColour(c.over?red:line);g.fillRoundedRectangle(float(end+5),float(y-4),5.f,8.f,1.f);
            g.setColour(c.over?red:ink);g.setFont(type(11.5f,false,true));
            g.drawText(c.peak<=-100?text("−∞"):String(c.peak,1),end+12,y-9,45,18,Justification::centredRight);
        };
        bar(input,"IN",14);bar(output,"OUT",30);
        g.setFont(type(10.5f,false,true));g.setColour(muted);
        for(auto db:{-60,-48,-36,-24,-12,-6,0})
            g.drawText(String(db),roundToInt(x(float(db)))-12,41,24,14,Justification::centred);
        g.drawText("dBFS",end+12,41,45,14,Justification::centredRight);
    }
};

struct Row : Component {
    Model& model;
    Actions& actions;
    const String id;
    Help help;
    ParameterSlider slider;
    ComboBox choice;
    TextButton toggle;
    Component* control=nullptr;
    Handler changed;
    bool dialMode=false;
    Row(Model& m,Actions& a,const String& key,const MouseCursor& cursor,Handler explain,Handler change)
        :model(m),actions(a),id(key),help(id,text(m.entries.at(id).info.label),cursor,explain),changed(change){
        auto& e=model.entries.at(id);
        auto* p=e.param;
        addAndMakeVisible(help);
        if(id.endsWith("Mat"))help.setButtonText(text(e.info.label).upToFirstOccurrenceOf(" ",false,false));
        if(id.endsWith("Wall")){
            help.setButtonText("Absorb");
        }
        if(id=="source" || dynamic_cast<AudioParameterChoice*>(p)){
            control=&choice;
            choice.setScrollWheelEnabled(false);
            if(id=="source") choice.addItemList({"Channel 1","Mono sum (L + R) / 2",text("Stereo pair ±30°"),"Ambisonic"},1);
            else choice.addItemList(static_cast<AudioParameterChoice*>(p)->choices,1);
            choice.onChange=[this]{
                int i=choice.getSelectedItemIndex();
                if(i<0) return;
                if(id=="source") actions.input(i); else actions.write(id,float(i));
                changed(id);
            };
        }else if(!p || p->isBoolean()){
            control=&toggle;
            toggle.onClick=[this]{
                if(id.endsWith("Solo")) actions.solo(model.proc.solos.load()^bit(id));
                else actions.write(id,1-model.get(id));
                changed(id);
            };
        }else{
            control=&slider;
            slider.level=isGainFader(id);
            auto range=p->getNormalisableRange();
            slider.setNormalisableRange({range.start,range.end,.01,range.skew,range.symmetricSkew});
            slider.setSliderStyle(Slider::LinearHorizontal);
            slider.setTextBoxStyle(Slider::TextBoxRight,false,id.endsWith("Wall")?62:83,24);
            slider.setDoubleClickReturnValue(true,p->convertFrom0to1(p->getDefaultValue()),ModifierKeys());
            slider.textFromValueFunction=[this,unit=text(e.info.unit)](double v){if(id=="rt")return String(v,2)+" s";
                if(unit==text("×"))return number(float(v))+unit;
                return valueWithUnit(id,float(v),unit);};
            slider.valueFromTextFunction=[this,unit=text(e.info.unit)](const String& v){
                return slider.parse(v,unit);
            };
            slider.updateText();
            slider.onDragStart=[this]{actions.startDrag({id});};
            slider.onValueChange=[this]{actions.write(id,float(slider.getValue()));changed(id);};
            slider.onDragEnd=[this]{actions.endDrag();changed(id);};
        }
        if(id=="tailModel") choice.setColour(ComboBox::textColourId,amber);
        control->setName(id);control->setTitle(text(e.info.label));control->setDescription(text(e.info.help));
        addAndMakeVisible(*control);
        refresh();
    }
    void refresh(){
        bool enabled=model.active(id);
        bool edited=model.entries.at(id).modified();
        if(id=="source" && model.proc.ambisonic()) edited=true;
        if(help.modified!=edited || help.dim!=(!enabled)){
            help.modified=edited;help.dim=!enabled;help.repaint();
        }
        float value=model.get(id);
        if(control==&choice){
            if(id=="source" && model.proc.ambisonic()) value=3;
            if((id=="tailModel" || id=="roomMode") && !enabled) value=0;
            choice.setSelectedItemIndex(int(value),dontSendNotification);
        }else if(control==&slider){
            if(!slider.isMouseButtonDown()) slider.setValue(value,dontSendNotification);
            if(slider.level){
                bool mutedNow=id=="trim"?model.get("mute")>0:id=="wet"?model.get("silence")>0:
                    model.get(id.dropLastCharacters(2)+"Mute")>0 || (id=="directDb"?model.inputOff():model.reverbOff());
                if(mutedNow!=slider.mutedPath){
                    slider.mutedPath=mutedNow;
                    for(auto colour:{Slider::thumbColourId,Slider::trackColourId}){
                        if(mutedNow) slider.setColour(colour,muted);
                        else slider.removeColour(colour);
                    }
                    slider.repaint();
                }
            }
            const int solos=model.proc.solos.load();
            bool excluded=id.endsWith("Db") && solos && !(solos&bit(id));
            slider.setAlpha(!enabled?.6f:excluded || slider.mutedPath?.55f:1.f);
        }else{
            // JUCE ignores setToggleState while a button is disabled.
            if(toggle.getToggleState()!=(value>.5f)) {
                toggle.setEnabled(true);
                toggle.setToggleState(value>.5f,dontSendNotification);
            }
            if(id=="freeze") toggle.setButtonText(value?"Tail frozen":"Freeze tail");
            else if(id.endsWith("Mute")) toggle.setButtonText("Mute");
            else if(id.endsWith("Solo")) toggle.setButtonText("Solo");
            else toggle.setButtonText(value?"On":"Off");
        }
        control->setEnabled(enabled);
    }
    void dial(bool use){
        if(use==dialMode) return;
        dialMode=use;
        slider.setSliderStyle(use?Slider::RotaryHorizontalVerticalDrag:Slider::LinearHorizontal);
        slider.setColour(Slider::textBoxBackgroundColourId,use?Colours::transparentBlack:well);
        slider.setTextBoxStyle(use && id!="rt"?Slider::TextBoxBelow:Slider::TextBoxRight,false,use && id=="rt"?129:83,24);
        if(use && id!="rt") help.getProperties().set("dial",true);
        else help.getProperties().remove("dial");
        help.toFront(false);
        resized();
    }
    void resized() override {
        if(dialMode){
            auto b=getLocalBounds();
            if(id=="rt"){
                help.setBounds(getWidth()-126,b.getCentreY()-32,122,24);
            }else help.setBounds(b.removeFromTop(24).reduced(id=="height" || id=="spread" ? 3 : 0,0));
            slider.setBounds(b);
            return;
        }
        if(id.endsWith("Mat") || id.endsWith("Wall")){
            bool mat=id.endsWith("Mat");
            auto r=getLocalBounds().reduced(4,0).withSizeKeepingCentre(getWidth()-8,27);
            help.setBounds(r.removeFromLeft(mat?57:50));
            control->setBounds(r);
            return;
        }
        if(id=="long"){
            help.setVisible(false);
            toggle.setBounds(getLocalBounds());
            return;
        }
        auto r=getLocalBounds().reduced(4,0);
        if(id!="memory")r=r.withSizeKeepingCentre(r.getWidth(),26);
        else r.removeFromTop(3);
        auto left=r.removeFromLeft(jmin(164,int(r.getWidth()*.43f)));
        help.setBounds(left.removeFromTop(25));
        if(id=="tailModel") r=r.removeFromRight(145);
        if(control==&toggle) r=r.removeFromRight(68);
        control->setBounds(r.removeFromTop(26));
    }
    void paint(Graphics& g) override {
        if(id=="long" || dialMode)return;
        g.setColour(line);g.fillRect(0,getHeight()-1,getWidth(),1);
        if(!control->isEnabled() && getHeight()>=50 && id=="memory"){
            g.setColour(muted);font(g,12);
            g.drawText("Requires "+text(model.entries.at(id).info.when),5,31,getWidth()-10,18,Justification::centredRight);
        }
    }
};

// Keep input local to this editor. A JUCE modal window could block other plugin instances.
struct Overlay final : Component {
    struct Card final : Component {
        String page;
        bool helpVisible() const {return page=="Routing";}
        void paint(Graphics& g) override {
            auto bounds=getLocalBounds().toFloat().reduced(.5f);
            grad(g,getLocalBounds(),face,base);g.fillRoundedRectangle(bounds,10);
            auto h=getLocalBounds().removeFromTop(54);
            g.setColour(dark);g.fillRoundedRectangle(h.toFloat(),10);g.fillRect(h.withTrimmedTop(28));
            g.setColour(amber);
            symbol(g,page=="Find"?"Find a control":page=="Routing"?"Acoustic":page=="Creative changes"?"Changes":page,30,27);
            if(helpVisible()){
                g.setColour(well);g.fillRoundedRectangle(bounds.withTop(getHeight()-66.f),10);
                g.fillRect(1,getHeight()-66,getWidth()-2,20);
                g.setColour(amber);font(g,12,true);g.drawEllipse(22.f,getHeight()-41.f,16,16,1.4f);
                g.drawText("?",22,getHeight()-41,16,16,Justification::centred);
            }
            g.setColour(line);g.drawRoundedRectangle(bounds,10.f,1.f);
            g.fillRect(1,54,getWidth()-2,1);
        }
    } card;
    Component body;
    Viewport viewport;
    Label title,caption,help;
    TextEditor query;
    TextButton close{"Close"};
    std::function<void()> dismiss;

    Overlay(){
        setName("Panel backdrop");
        setFocusContainerType(FocusContainerType::keyboardFocusContainer);
        addAndMakeVisible(card);
        card.setName("Floating panel");
        card.addAndMakeVisible(close);
        card.addAndMakeVisible(viewport);
        viewport.setViewedComponent(&body,false);
        viewport.setScrollBarsShown(true,false);
        for(auto* label:{&title,&caption,&help}){
            card.addAndMakeVisible(label);
            label->setFont(type(13));
            label->setColour(Label::textColourId,muted);
            label->setMinimumHorizontalScale(.95f);
        }
        title.setFont(type(19,true));
        title.setColour(Label::textColourId,ink);
        help.setName("Panel help");
        card.addChildComponent(query);
        query.setName("Search");
        query.setFont(type(14));
        query.setIndents(12,9);
        query.setTextToShowWhenEmpty("Find a control",muted);
        query.onEscapeKey=close.onClick=[this]{dismiss();};
    }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0x960c0906));
        DropShadow(Colour(0x66000000),18,{0,5}).drawForRectangle(g,card.getBounds().reduced(3));
    }
    void mouseDown(const MouseEvent&) override {dismiss();}
    void layout(const String& page){
        bool find=page=="Find";
        card.page=page;
        int height=find?574:page=="Routing"?492:page=="Presets"?594:434;
        card.setBounds(getLocalBounds().withSizeKeepingCentre(jmin(page=="Presets"?746:656,getWidth()-48),jmin(height,getHeight()-56)));
        auto r=card.getLocalBounds().reduced(20,0);
        auto head=r.removeFromTop(54);
        close.setBounds(head.removeFromRight(80).reduced(0,12));
        if(page=="Presets") head.removeFromRight(300);
        title.setBounds(head.withTrimmedLeft(26));
        title.setText(find?"Find a control":page=="Routing"?"Input and output":page=="Presets"?"Factory presets":page,dontSendNotification);
        caption.setBounds(r.removeFromTop(find?40:50));
        caption.setColour(Label::textColourId,page=="Routing"?amber:muted);
        query.setVisible(find);
        if(find){
            query.setBounds(r.removeFromTop(38).reduced(4,0));
            r.removeFromTop(11);
        }
        help.setVisible(card.helpVisible());
        if(help.isVisible())help.setBounds(r.removeFromBottom(66).withTrimmedLeft(26));
        r.removeFromBottom(16);
        viewport.setBounds(r);
        repaint();
    }
};

// Plan and elevation use the same room coordinates and image timings as the processor.
struct Preview : Component {
    Model& model;
    Actions& actions;
    WorkspaceSession& session;
    Handler changed;
    bool diagram=false;
    String marker;
    Box plot;
    TextButton axis{"Show height"},viewSwitch{"Show decay"};
    EvolutionPreview motion;
    double lastTick=0;
    bool showDecay=false,spatialTab=false;
    Preview(Model& m,Actions& a,WorkspaceSession& s,Handler action):model(m),actions(a),session(s),changed(action) {
        setName("Room preview");addChildComponent(axis);addChildComponent(viewSwitch);
        viewSwitch.setName("Evolution view");
        viewSwitch.onClick=[this]{
            showDecay=!showDecay;
            viewSwitch.setButtonText(showDecay?"Show image":"Show decay");
            repaint();
        };
        axis.onClick=[this]{session.side=!session.side;update(diagram);};
    }
    void update(bool show){
        bool evolution=session.creative && session.tabs[1]=="Evolution";
        spatialTab=evolution || (session.creative && session.tabs[1]=="Space");
        viewSwitch.setVisible(evolution);
        if(!spatialTab){lastTick=0;motion={};}
        else{
            const auto& proc=model.proc;
            float mid=proc.linked()?sv::RoomEstimate(proc.roomSettings().geometry).seconds[1]:proc.manualDecay();
            sv::Evolution settings{model.get("upperTime"),model.get("lowerTime"),model.get("expansion")};
            motion.setDuration(settings.expansionSeconds(mid),jlimit(.15f,80.f,mid*settings.upper),
                               jlimit(.15f,80.f,mid*settings.lower));
        }
        diagram=show;axis.setVisible(show);
        axis.setButtonText(session.side?"Show floor plan":"Show height");
        repaint();
    }
    void animate(bool unobstructed){
        if(!spatialTab || !unobstructed || !isShowing()){
            lastTick=0;
            return;
        }
        auto now=Time::getMillisecondCounterHiRes();
        auto seconds=lastTick>0?(now-lastTick)*.001:0.;
        lastTick=now;
        if(motion.advance(seconds,model.get("sway"),model.get("swayRate"),model.get("freeze")>0)
           && !(viewSwitch.isVisible() && showDecay))
            repaint();
    }
    void resized() override {
        axis.setBounds(getWidth()-145,9,130,28);
        viewSwitch.setBounds(getWidth()-129,9,113,28);
    }
    Point<float> location(const String& who) const {
        float u=session.side?model.get(who+"x"):100-model.get(who+"y");
        float v=100-model.get(who+(session.side?"z":"x"));
        return {plot.getX()+u*plot.getWidth()*.01f,plot.getY()+v*plot.getHeight()*.01f};
    }
    void mouseDown(const MouseEvent& e) override {
        if(!diagram || !plot.expanded(12).contains(e.getPosition())) return;
        auto d=[&](String who){return location(who).getDistanceFrom(e.position);};
        if(jmin(d("s"),d("l"))>18.f) return;
        marker=d("s")<=d("l")?"s":"l";
        if(e.mods.isShiftDown()) marker=marker=="s"?"l":"s";
        actions.startDrag({marker+(session.side?"x":"y"),marker+(session.side?"z":"x")});
    }
    void mouseDrag(const MouseEvent& e) override {
        if(marker.isEmpty() || !diagram || plot.isEmpty()) return;
        auto u=jlimit(0.f,100.f,100*(e.position.x-plot.getX())/plot.getWidth());
        auto v=jlimit(0.f,100.f,100*(e.position.y-plot.getY())/plot.getHeight());
        actions.write(marker+(session.side?"x":"y"),session.side?u:100-u);
        actions.write(marker+(session.side?"z":"x"),100-v);
        changed(marker+(session.side?"z":"x"));
    }
    void mouseUp(const MouseEvent&) override {
        if(marker.isNotEmpty()){actions.endDrag();marker.clear();changed("");}
    }
    void paint(Graphics& g) override {
        auto& proc=model.proc;
        auto room=proc.roomSettings();
        sv::RoomEstimate estimate(room.geometry);
        auto v=[this](String id){return model.get(id);};
        float mid=proc.manualDecay();
        sv::Bands targets=proc.linked()?estimate.seconds:sv::Bands{mid*v("low"),mid,mid*v("high")};
        for(auto& time:targets) time=jlimit(.15f,80.f,time);
        if(session.tabs[int(session.creative)]=="Decay"){
            drawDecay(g,getLocalBounds(),targets,proc.linked()?estimate.preMs:v("pre"),
                      proc.linked()?estimate.buildupMs:v("buildup"),proc.linked(),v("freeze")>0);
            return;
        }
        Readout view(g,model,getLocalBounds());
        auto tab=session.tabs[int(session.creative)];
        if(tab=="Texture")return view.texture();
        if(tab=="Tone")return view.tone(targets,proc.linked());
        if(tab=="Space")return view.spatialImage(motion,false);
        if(tab=="Evolution")return view.evolution(motion,showDecay);
        if(tab=="Materials")return view.absorption(room.geometry,targets,proc.linked());

        sv::ImageSet images;
        double rate=proc.getSampleRate()>0?proc.getSampleRate():48000.;
        images.build(room.geometry,rate);
        if(tab=="Reflections")return view.arrivals(images,rate,room.muteEarly);
        view.title(session.side?"Room elevation":"Floor plan",{});
        auto area=view.plot.reduced(53,19);
        auto dims=room.geometry.dimensions;
        float w=dims[session.side?0:1],h=dims[session.side?2:0];
        float scale=jmin(area.getWidth()/w,area.getHeight()/h);
        plot=area.withSizeKeepingCentre(jmax(2,roundToInt(w*scale)),jmax(2,roundToInt(h*scale)));
        g.setColour(amber.withAlpha(.06f));g.fillRect(plot);
        view.graphGrid(plot,5,5);
        g.setColour(amber.withAlpha(.72f));g.drawRect(plot);
        auto sideName=[&](bool left,String name){
            int x=left?plot.getX()-53:plot.getRight()+7;
            view.label(name,Box(x,plot.getCentreY()-10,46,20),muted,Justification::centred,9.5f);
        };
        sideName(true,session.side?"Rear":"Left");sideName(false,session.side?"Front":"Right");
        auto edge=view.plot.withHeight(16);
        view.label(session.side?"Ceiling":"Front",edge,muted,Justification::centred);
        view.label(session.side?"Floor":"Rear",edge.withY(view.plot.getBottom()-16),muted,Justification::centred);
        auto source=location("s"),listener=location("l");
        float dash[]={4,4};
        g.setColour(view.cream);g.drawDashedLine({source,listener},dash,2,1.4f);
        for(auto who:{"s","l"}){
            auto centre=location(who);
            auto dot=Rectangle<float>(24,24).withCentre(centre);
            bool isSource=String(who)=="s";
            auto c=isSource?amber:Colour(0xff99ddd4);
            g.setColour(c.withAlpha(.12f));g.fillEllipse(dot.expanded(6));
            g.setColour(isSource?rust:green);g.fillEllipse(dot);
            g.setColour(c);g.drawEllipse(dot,1.5f);
            g.setColour(Colours::white);font(g,13,true);
            g.drawText(isSource?"S":"L",dot,Justification::centred);
        }
        float first=1.e9f;
        for(int i=0;i<images.count;++i)first=jmin(first,images.paths[i].delay+images.paths[i].fraction);
        view.metric(0,"Distance",number(float(images.directMetres))+" m");
        view.metric(1,"First echo",room.muteEarly?String("Muted"):!images.count?String("None"):number(float(first*1000/rate))+" ms");
        view.metric(2,"Mid RT60",proc.linked() && estimate.silent?String("Silent"):String(targets[1],2)+" s");
    }
};
}
