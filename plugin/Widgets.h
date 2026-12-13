#pragma once
#include "Workspace.h"

namespace ui {
const Colour ink{0xff213739},muted{0xff526969},pale{0xffeef4f3},line{0xffccd9d6},
    green{0xff006f62},rust{0xff914a2c},amber{0xff935d09};
using Box=Rectangle<int>;
using Handler=std::function<void(const String&)>;
inline void font(Graphics& g,float size,bool bold=false) {
    g.setFont(Font(FontOptions(size,bold?Font::bold:Font::plain)));
}
struct Style : LookAndFeel_V4 {
    Style():LookAndFeel_V4(getLightColourScheme()){
        setColour(TextButton::buttonColourId,Colours::white);
        setColour(TextButton::textColourOffId,ink);
        setColour(TextButton::textColourOnId,Colours::white);
        setColour(ComboBox::backgroundColourId,Colours::white);
        setColour(ComboBox::textColourId,ink);
        setColour(ComboBox::outlineColourId,line);
        setColour(Slider::backgroundColourId,line);
        setColour(Slider::textBoxBackgroundColourId,Colours::white);
        setColour(Slider::textBoxOutlineColourId,line);
        setColour(Slider::textBoxTextColourId,ink);
        setColour(Label::textColourId,ink);
        setColour(TextEditor::backgroundColourId,Colours::white);
        setColour(TextEditor::textColourId,ink);
    }
    void accent(Colour c) {
        setColour(Slider::trackColourId,c);
        setColour(Slider::thumbColourId,c);
        setColour(TextButton::buttonOnColourId,c);
    }
    Font getTextButtonFont(TextButton&,int) override{return Font(FontOptions(14.f,Font::bold));}
    void drawButtonBackground(Graphics& g,Button& b,const Colour& c,bool over,bool down) override {
        auto r=b.getLocalBounds().toFloat().reduced(.6f);
        auto disabled=b.getToggleState()?muted:pale;
        g.setColour(b.isEnabled()?c.interpolatedWith(ink,down?.17f:over?.06f:0.f):disabled);
        g.fillRoundedRectangle(r,5.f);
        g.setColour(b.hasKeyboardFocus(false)?amber:b.isEnabled() && b.getToggleState()?c:line);
        g.drawRoundedRectangle(r,5.f,b.hasKeyboardFocus(false)?2.f:1.f);
    }
};
inline MouseCursor helpCursor(){
    Image img(Image::ARGB,22,22,true);
    Graphics g(img);
    g.setColour(ink);g.fillEllipse(1.f,1.f,19.f,19.f);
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
        g.setColour(onDark?(over||hasKeyboardFocus(false)?Colours::white:Colour(0xffcee1df)):
            over || hasKeyboardFocus(false)?green:dim?muted:ink);
        font(g,onDark?13.f:14.f,true);
        auto bounds=getLocalBounds().reduced(1,0);
        if(modified) bounds.removeFromRight(12);
        g.drawFittedText(getButtonText(),bounds,Justification::centredLeft,1,.75f);
        int w=jmin(bounds.getWidth(),GlyphArrangement::getStringWidthInt(g.getCurrentFont(),getButtonText()));
        for(int x=1;x<w;x+=3) g.fillRect(x,getHeight()/2+(onDark?8:9),1,1);
        if(modified){
            g.setColour(onDark?Colour(0xffffcf81):dim?muted:amber);
            g.fillEllipse(float(w+5),getHeight()*.5f-3,6.f,6.f);
        }
    }
};

// This taper belongs to the editor only. DAW automation keeps the original parameter range.
struct ParameterSlider final : Slider {
    bool level=false,mutedPath=false;
    float startX=0,lastX=0,travel=0;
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
        startX=lastX=e.position.x;
        travel=0;
        setMouseDragSensitivity(jmax(1,roundToInt(getPositionOfValue(getMaximum())-getPositionOfValue(getMinimum()))));
        Slider::mouseDown(e);
    }
    void mouseDrag(const MouseEvent& e) override {
        travel+=(e.position.x-lastX)*(e.mods.isShiftDown()?.1f:1.f);
        lastX=e.position.x;
        Slider::mouseDrag(e.withNewPosition(Point<float>{startX+travel,e.position.y}));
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
        if(level){
            int x=roundToInt(getPositionOfValue(0));
            g.setColour(isEnabled()?ink:line);
            g.fillRect(x-1,getHeight()/2-11,2,4);
            g.fillRect(x-1,getHeight()/2+7,2,4);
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
        const int start=47,end=getWidth()-58;
        auto x=[&](float db){return jmap(jlimit(-60.f,0.f,db),-60.f,0.f,float(start),float(end));};
        auto red=Colour(0xffbb382c);
        auto bar=[&](const Channel& c,const String& label,int y){
            font(g,12,true);g.setColour(ink);
            g.drawText(label,9,y-9,33,18,Justification::centredLeft);
            g.setColour(line);g.fillRect(start,y-4,end-start,8);
            auto fill=[&](float lo,float hi,Colour colour){
                float w=x(jmin(hi,c.level))-x(lo);
                if(w>0){g.setColour(colour);g.fillRect(x(lo),float(y-4),w,8.f);}
            };
            fill(-60,-6,green);fill(-6,-1,Colour(0xffd79521));fill(-1,0,red);
            if(c.peak> -60){
                g.setColour(ink);g.fillRect(roundToInt(x(c.peak))-1,y-6,2,12);
            }
            g.setColour(c.over?red:line);g.fillRoundedRectangle(float(end+5),float(y-4),5.f,8.f,1.f);
            g.setColour(c.over?red:ink);
            g.drawFittedText(c.peak<=-100?text("−∞"):String(c.peak,1),end+12,y-9,45,18,Justification::centredRight,1);
        };
        bar(input,"IN",13);bar(output,"OUT",32);
        font(g,11);g.setColour(muted);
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
    Row(Model& m,Actions& a,const String& key,const MouseCursor& cursor,Handler explain,Handler change)
        :model(m),actions(a),id(key),help(id,text(m.entries.at(id).info.label),cursor,explain),changed(change){
        auto& e=model.entries.at(id);
        auto* p=e.param;
        addAndMakeVisible(help);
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
            slider.setTextBoxStyle(Slider::TextBoxRight,false,83,24);
            slider.setDoubleClickReturnValue(true,p->convertFrom0to1(p->getDefaultValue()),ModifierKeys());
            slider.textFromValueFunction=[this,unit=text(e.info.unit)](double v){return valueWithUnit(id,float(v),unit);};
            slider.valueFromTextFunction=[this,unit=text(e.info.unit)](const String& v){
                return slider.parse(v,unit);
            };
            slider.updateText();
            slider.onDragStart=[this]{actions.startDrag({id});};
            slider.onValueChange=[this]{actions.write(id,float(slider.getValue()));changed(id);};
            slider.onDragEnd=[this]{actions.endDrag();changed(id);};
        }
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
            slider.setAlpha(enabled?1.f:.6f);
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
    void resized() override {
        auto r=getLocalBounds().reduced(4,jmin(5,(getHeight()-25)/2));
        auto left=r.removeFromLeft(jmin(164,int(r.getWidth()*.43f)));
        help.setBounds(left.removeFromTop(25));
        if(control==&toggle) r=r.removeFromRight(68);
        control->setBounds(r.removeFromTop(26));
    }
    void paint(Graphics& g) override {
        g.setColour(line);g.fillRect(0,getHeight()-1,getWidth(),1);
        g.setColour(muted);font(g,12);
        if(id.endsWith("Mat")){
            auto& a=sv::materials[int(model.get(id))].absorption;
            String info=model.get(id)?"Low / Mid / High   "+number(100*a[0])+"%   "+number(100*a[1])+"%   "+number(100*a[2])+"%":"Custom absorption across all frequencies";
            g.drawText(info,5,32,getWidth()-10,18,Justification::centredRight);
        }else if(!control->isEnabled() && getHeight()>40)
            g.drawText("Requires "+text(model.entries.at(id).info.when),5,31,getWidth()-10,18,Justification::centredRight);
    }
};

// Keep input local to this editor. A JUCE modal window could block other plugin instances.
struct Overlay final : Component {
    struct Card final : Component {
        void paint(Graphics& g) override {
            auto bounds=getLocalBounds().toFloat().reduced(.5f);
            g.setColour(Colours::white);g.fillRoundedRectangle(bounds,10.f);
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
            label->setFont(Font(FontOptions(14.f)));
            label->setColour(Label::textColourId,muted);
            label->setMinimumHorizontalScale(.95f);
        }
        title.setFont(Font(FontOptions(20.f,Font::bold)));
        title.setColour(Label::textColourId,ink);
        help.setName("Panel help");
        card.addChildComponent(query);
        query.setName("Search");
        query.setTextToShowWhenEmpty("Find a control",muted);
        query.onEscapeKey=close.onClick=[this]{dismiss();};
    }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0x660f282b));
        DropShadow(Colour(0x44213739),18,{0,5}).drawForRectangle(g,card.getBounds().reduced(3));
    }
    void mouseDown(const MouseEvent&) override {dismiss();}
    void layout(const String& page){
        bool find=page=="Find";
        int height=find?586:page=="Routing"?450:page=="Mix"?330:page=="Presets"?398:435;
        card.setBounds(getLocalBounds().withSizeKeepingCentre(jmin(610,getWidth()-48),jmin(height,getHeight()-56)));
        auto r=card.getLocalBounds().reduced(20,0);
        auto head=r.removeFromTop(54);
        close.setBounds(head.removeFromRight(80).reduced(0,12));
        title.setBounds(head);
        title.setText(find?"Find a control":page=="Presets"?"Presets and resets":page,dontSendNotification);
        caption.setBounds(r.removeFromTop(find?34:48));
        query.setVisible(find);
        if(find){
            query.setBounds(r.removeFromTop(32).reduced(4,0));
            r.removeFromTop(8);
        }
        r.removeFromBottom(12);
        help.setVisible(!find);
        if(!find) help.setBounds(r.removeFromBottom(62));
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
    TextButton axis{"Show height"};
    Preview(Model& m,Actions& a,WorkspaceSession& s,Handler action):model(m),actions(a),session(s),changed(action) {
        setName("Room preview");addChildComponent(axis);
        axis.onClick=[this]{session.side=!session.side;update(diagram);};
    }
    void update(bool show){
        diagram=show;axis.setVisible(show);
        axis.setButtonText(session.side?"Show floor plan":"Show height");
        repaint();
    }
    void resized() override {axis.setBounds(getWidth()-135,10,122,26);}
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
        g.fillAll(pale);
        auto& proc=model.proc;
        auto room=proc.roomSettings();
        sv::RoomEstimate estimate(room.geometry);
        auto v=[this](String id){return model.get(id);};
        auto r=getLocalBounds().reduced(16,8);
        const bool tight=getHeight()<380;
        auto lineText=[&](String s,bool title=false,int h=21){
            g.setColour(title?ink:muted);font(g,title?16.f:14.f,title);
            g.drawFittedText(s,r.removeFromTop(h),Justification::centredLeft,1);
        };
        if(diagram){
            lineText(session.side?"Elevation":"Room plan",true,24);
            // Keep the decay readouts and the left/right labels clear of the plan.
            int readoutHeight=(tight?133:156)+(getHeight()>=310?21:0);
            auto area=r.removeFromTop(jlimit(68,365,r.getHeight()-readoutHeight)).reduced(42,12);
            auto dims=room.geometry.dimensions;
            float w=dims[session.side?0:1],h=dims[session.side?2:0];
            auto scale=jmin(area.getWidth()/w,area.getHeight()/h);
            plot=area.withSizeKeepingCentre(jmax(2,int(w*scale)),jmax(2,int(h*scale)));
            g.setColour(Colours::white);g.fillRect(plot);
            g.setColour(line);
            for(int i=1;i<5;i++){
                g.drawVerticalLine(plot.getX()+plot.getWidth()*i/5,float(plot.getY()),float(plot.getBottom()));
                g.drawHorizontalLine(plot.getY()+plot.getHeight()*i/5,float(plot.getX()),float(plot.getRight()));
            }
            g.setColour(muted);g.drawRect(plot);
            font(g,12,true);
            g.drawText(session.side?"FRONT":"RIGHT",plot.getRight()+6,plot.getCentreY()-10,48,20,Justification::centredLeft);
            g.drawText(session.side?"REAR":"LEFT",plot.getX()-54,plot.getCentreY()-10,48,20,Justification::centredRight);
            g.drawLine({location("s"),location("l")},1.5f);
            for(auto who:{"s","l"}){
                auto centre=location(who);
                auto dot=Rectangle<float>(24,24).withCentre(centre);
                g.setColour(String(who)=="s"?rust:green);g.fillEllipse(dot);
                g.setColour(Colours::white);font(g,14,true);
                g.drawText(String(who).toUpperCase(),dot,Justification::centred);
            }
            sv::ImageSet images;
            double rate=proc.getSampleRate()>0?proc.getSampleRate():48000.;
            images.build(room.geometry,rate);
            float first=1.e9f;
            for(int i=0;i<images.count;++i) first=jmin(first,images.paths[i].delay+images.paths[i].fraction);
            if(getHeight()>=310) lineText("S   Source      /      L   Listener");
            lineText(number(float(images.directMetres))+" m apart     /     First reflection   "+
                     (room.muteEarly?String("Muted"):!images.count?String("None"):number(float(first*1000/rate))+" ms"));
        }
        r.removeFromTop(6);
        lineText("Decay targets"+String(v("freeze")?"   /   Frozen":proc.linked()?"   /   Physical":"   /   Manual"),true,26);
        float mid=proc.manualDecay();
        sv::Bands times=proc.linked()?estimate.seconds:sv::Bands{mid*v("low"),mid,mid*v("high")};
        int i=0;
        for(auto band:{"Bass","Mid","Treble"}){
            float sec=jlimit(.15f,80.f,times[i++]);
            auto b=r.removeFromTop(tight?19:24);
            g.setColour(ink);font(g,14);
            g.drawText(band,b.removeFromLeft(55),Justification::centredLeft);
            g.drawText(String(sec,2)+" s",b.removeFromRight(64),Justification::centredRight);
            auto bar=b.withSizeKeepingCentre(b.getWidth(),6).toFloat();
            g.setColour(line);g.fillRoundedRectangle(bar,3.f);
            g.setColour(session.creative?rust:green);g.fillRoundedRectangle(bar.withWidth(bar.getWidth()*std::log1p(10*sec)/std::log(801.f)),3.f);
        }
        r.removeFromTop(tight?2:10);
        lineText("Pre-delay  "+number(proc.linked()?estimate.preMs:v("pre"))+" ms     Buildup  "+number(proc.linked()?estimate.buildupMs:v("buildup"))+" ms");
        if(!diagram){
            r.removeFromTop(10);
            lineText("Midrange decay",true,27);
            lineText("Above    "+number(jlimit(.15f,80.f,times[1]*v("upperTime")))+" s      Below    "+number(jlimit(.15f,80.f,times[1]*v("lowerTime")))+" s");
            r.removeFromTop(9);
            lineText(proc.routingInfo());
        }
    }
};
}
