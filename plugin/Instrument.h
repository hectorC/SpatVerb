#pragma once
#include "InstrumentFonts.h"

namespace ui {
using Box=Rectangle<int>;
using Handler=std::function<void(const String&)>;
const Colour ink{0xfff6eee1},muted{0xffbfb5a8},pale{0xff24211f},line{0xff504b43},
    green{0xff006f62},rust{0xff914a2c},amber{0xffffb35e},base{0xff302d2a},well{0xff211f1d},
    dark{0xff171513},face{0xff373330},copper{0xffda7156};
struct Faces {
    static Typeface::Ptr load(const char* data,int size){return Typeface::createSystemTypefaceFor(data,size);}
    Typeface::Ptr medium=load(InstrumentFonts::InterMedium_ttf,InstrumentFonts::InterMedium_ttfSize),
        bold=load(InstrumentFonts::InterSemiBold_ttf,InstrumentFonts::InterSemiBold_ttfSize),
        numbers=load(InstrumentFonts::CascadiaMonoRegular_ttf,InstrumentFonts::CascadiaMonoRegular_ttfSize);
};
// Match the em sizes of the browser design. Render glyphs directly at the host scale.
inline Font type(float size,bool bold=false,bool mono=false,float tracking=0){
    SharedResourcePointer<Faces> f;
    return Font(FontOptions(mono?f->numbers:bold?f->bold:f->medium).withPointHeight(size).withKerningFactor(tracking));
}
inline void font(Graphics& g,float size,bool bold=false){g.setFont(type(size,bold));}
inline void grad(Graphics& g,Box b,Colour a,Colour z){
    g.setGradientFill(ColourGradient(a,0,float(b.getY()),z,0,float(b.getBottom()),false));
}
inline void plate(Graphics& g,Box box,bool active=false,bool over=false,bool down=false){
    auto b=box.toFloat().reduced(.6f);
    Colour a=active?Colour(0xffffc887):Colour(0xff48433f),z=active?Colour(0xffd78439):Colour(0xff34312f);
    grad(g,box,down?z:over?a.brighter(.1f):a,down?a:z);
    g.fillRoundedRectangle(b,4);
    g.setColour(Colours::white.withAlpha(.12f));g.drawRoundedRectangle(b.reduced(1),3,1);
    g.setColour(over?amber:dark);g.drawRoundedRectangle(b,4,1);
}
inline void chevron(Graphics& g,float x,float y,bool right){
    Path p;
    p.startNewSubPath(x-4,y-2);p.lineTo(x,y+2);p.lineTo(x+4,y-2);
    if(right)p.applyTransform(AffineTransform::rotation(-MathConstants<float>::halfPi,x,y));
    g.strokePath(p,PathStrokeType(1.6f));
}
inline void symbol(Graphics& g,String id,float x,float y){
    Path p;
    auto seg=[&](float a,float b,float c,float d){p.startNewSubPath(a,b);p.lineTo(c,d);};
    if(id=="Find a control"){p.addEllipse(-7,-7,10,10);seg(2,2,7,7);}
    if(id=="Undo" || id=="Clear tail"){
        p.startNewSubPath(-6,-3);p.lineTo(2,-3);p.cubicTo(9,-3,9,6,2,6);p.lineTo(-2,6);
        seg(-6,-3,-2,-7);seg(-6,-3,-2,1);
    }
    if(id=="Presets"){p.startNewSubPath(-7,5);p.lineTo(-7,-6);p.lineTo(-2,-6);p.lineTo(0,-4);p.lineTo(7,-4);p.lineTo(7,5);p.closeSubPath();seg(-7,-1,7,-1);}
    if(id=="Acoustic"){
        p.addPolygon({0,0},6,8);seg(-7,-4,0,0);seg(0,0,7,-4);seg(0,0,0,8);
    }
    if(id=="Creative"){p.startNewSubPath(-8,0);p.cubicTo(-3,-19,3,19,8,0);}
    if(id=="Mix"||id=="Changes"){
        for(int i=-1;i<2;i++){float a=i*5.f,b=i==0?3.f:-3.f;seg(a,-7,a,7);seg(a-2,b,a+2,b);}
        if(id=="Changes")p.applyTransform(AffineTransform::rotation(MathConstants<float>::halfPi));
    }
    if(id=="freeze"){
        for(int i=0;i<6;i++){
            float a=i*MathConstants<float>::pi/3;
            Path s;s.startNewSubPath(0,0);s.lineTo(0,-8);
            s.startNewSubPath(-2,-6);s.lineTo(0,-4);s.lineTo(2,-6);p.addPath(s,AffineTransform::rotation(a));
        }
    }
    g.strokePath(p,PathStrokeType(1.3f,PathStrokeType::curved,PathStrokeType::rounded),AffineTransform::translation(x,y));
}
inline void drawDial(Graphics& g,Rectangle<float> b,float pos){
    auto centre=b.getCentre();
    float radius=jmin(b.getWidth(),b.getHeight())*.5f;
    auto disc=[&](float s){return Rectangle<float>(s*radius*2,s*radius*2).withCentre(centre);};
    auto radial=[&](float angle,float inner,float outer,float width){
        g.drawLine({centre.getPointOnCircumference(radius*inner,angle),
                    centre.getPointOnCircumference(radius*outer,angle)},width);
    };
    const float start=-MathConstants<float>::pi*.75f,arc=-2*start;
    g.setColour(muted);
    for(int i=0;i<=20;i++)radial(start+arc*i/20,.93f,.995f,1);
    auto ring=[&](Colour c,float v){
        Path p;p.addCentredArc(centre.x,centre.y,.88f*radius,.88f*radius,0,start,start+arc*v,true);
        g.setColour(c);g.strokePath(p,PathStrokeType(radius*.06f));
    };
    ring(dark,1); ring(amber,pos);
    for(int i=4;i>=1;--i){g.setColour(Colours::black.withAlpha(.14f));g.fillEllipse(disc(.78f).translated(0,3).expanded(float(i)));}
    g.setColour(dark);g.fillEllipse(disc(.8f));
    grad(g,disc(.77f).toNearestInt(),Colour(0xff79736a),Colour(0xff191715));g.fillEllipse(disc(.76f));
    g.setColour(Colours::black.withAlpha(.67f));
    int ticks=radius>50?124:80;
    for(int i=0;i<ticks;i++)radial(i*MathConstants<float>::twoPi/ticks,.68f,.76f,1);
    auto cap=disc(.67f);
    ColourGradient fill(Colour(0xff706a61),cap.getTopLeft(),Colour(0xff24211f),cap.getBottomRight(),false);
    fill.addColour(.48,Colour(0xff363431));g.setGradientFill(fill);g.fillEllipse(cap);
    g.setColour(dark);g.drawEllipse(cap,1);
    float angle=start+arc*pos;
    g.setColour(amber.withAlpha(.13f));radial(angle,.18f,.65f,6);
    g.setColour(Colour(0xffffc381));radial(angle,.18f,.61f,3);
}
// Nominal envelopes, not a scope. The curve is compressed vertically to show the quiet tail.
inline void drawDecay(Graphics& g,Box b,const sv::Bands& times,float preMs,float buildMs,bool physical,bool frozen){
    const Colour bass(0xfff8dbaa),screen(0xff171512),grid(0xff51371f);
    const Colour colours[]={bass,amber,copper};
    auto frame=b.toFloat().reduced(.5f);
    ColourGradient bg(Colour(0xff312416),frame.getCentre(),screen,frame.getTopLeft(),true);
    g.setGradientFill(bg);g.fillRoundedRectangle(frame,7);
    g.setColour(line);g.drawRoundedRectangle(frame,7,1);
    auto inner=b.reduced(16,0);
    auto head=inner.removeFromTop(49);
    g.setColour(amber);
    int cy=head.getCentreY();
    g.drawLine(17,cy-6.f,17,cy+6.f);g.drawLine(17,cy+6.f,31,cy+6.f);
    Path icon;
    icon.startNewSubPath(18,cy-5.f);icon.quadraticTo(22,cy+3.f,31,cy+3.f);
    icon.startNewSubPath(18,cy-5.f);icon.lineTo(31,cy-1.f);
    g.strokePath(icon,PathStrokeType(1.3f));
    font(g,14,true);g.drawText("Decay targets",head.withTrimmedLeft(26),Justification::centredLeft);
    g.setFont(type(10,true,false,.07f));
    g.drawText(frozen?"FROZEN":physical?text("RT60 · PHYSICAL"):text("RT60 · MANUAL"),head,Justification::centredRight);
    auto legend=inner.removeFromBottom(73);
    g.setColour(grid);g.fillRect(legend.withHeight(1));
    const char* bands[]={"BASS","MID","TREBLE"};
    for(int i=0;i<3;i++){
        auto col=Box(legend.getX()+legend.getWidth()*i/3,legend.getY()+18,legend.getWidth()/3,39);
        if(i){g.setColour(grid);g.fillRect(col.withWidth(1));}
        col.removeFromLeft(15);
        g.setColour(colours[i]);g.fillRect(col.getX(),col.getY()+5,12,2);
        g.setFont(type(10.5f,true,false,.08f));
        g.drawText(bands[i],col.removeFromTop(15).withTrimmedLeft(18),Justification::centredLeft);
        g.setFont(type(18,false,true));g.drawText(String(times[i],2)+" s",col,Justification::bottomLeft);
    }
    auto graph=inner.reduced(15,0).withTrimmedTop(8).withTrimmedBottom(38);
    float pre=.001f*preMs,build=.001f*buildMs;
    float end=pre+build+jmax(times[0],times[1],times[2]);
    float step=.05f;
    for(float tick:{.025f,.05f,.1f,.2f,.25f,.5f,1.f,2.f,2.5f,5.f,10.f,15.f,20.f}){
        step=tick;
        if(end/tick<6.8f) break;
    }
    g.setFont(type(11,false,true));
    float dash[]={2,2};
    float x=graph.getX(),y=graph.getY(),w=graph.getWidth(),h=graph.getHeight(),centre=y+h*.5f;
    for(int i=0;i<=6;i++){
        float time=i*step,xx=x+w*time/end;
        if(time<=end){
            g.setColour(grid);g.drawDashedLine({xx,y,xx,y+h},dash,2);
            g.setColour(amber);g.drawText(number(time)+(time+step>end?" s":""),roundToInt(xx)-23,graph.getBottom()+8,46,20,Justification::centred);
        }
        g.setColour(grid);g.drawDashedLine({x,y+h*i/6,x+w,y+h*i/6},dash,2);
    }
    auto amplitude=[&](float t,float rt){
        t-=pre;
        if(t<0)return 0.f;
        if(t<build)return std::sin(MathConstants<float>::halfPi*t/build);
        return jmax(0.f,(std::pow(10.f,-(t-build)/rt)-.1f)/.9f);
    };
    for(int sign:{-1,1}){
        float peak=sign*h*.47f;
        g.setColour(amber.withAlpha(.57f));
        for(int i=0;i<295;i++){
            float q=i/295.f,texture=.32f+.63f*std::abs(std::sin(i*341.17f+sign)*std::sin(i*.89f+sign*.34f));
            g.drawLine(x+q*w,centre,x+q*w,centre+peak*texture*amplitude(q*end,times[1]),1.1f);
        }
        for(int k=0;k<3;k++){
            Path p;p.startNewSubPath(x,centre);p.lineTo(x+w*pre/end,centre);
            for(int i=1;i<24;i++){
                float t=pre+build*i/24;
                p.lineTo(x+w*t/end,centre+peak*amplitude(t,times[k]));
            }
            for(int i=0;i<=192;i++){
                float t=pre+build+(end-pre-build)*i/192;
                p.lineTo(x+w*t/end,centre+peak*amplitude(t,times[k]));
            }
            g.setColour(colours[k]);g.strokePath(p,PathStrokeType(1.6f));
        }
    }
}
struct Style final : LookAndFeel_V4 {
    SharedResourcePointer<Faces> faces;
    Style():LookAndFeel_V4(getDarkColourScheme()){
        setDefaultSansSerifTypeface(faces->medium);
        setColour(TextButton::buttonColourId,face);
        setColour(TextButton::textColourOffId,ink);
        setColour(TextButton::textColourOnId,dark);
        setColour(ComboBox::backgroundColourId,well);
        setColour(ComboBox::textColourId,ink);
        setColour(ComboBox::outlineColourId,dark);
        setColour(PopupMenu::backgroundColourId,well);
        setColour(PopupMenu::highlightedBackgroundColourId,amber);
        setColour(PopupMenu::highlightedTextColourId,dark);
        setColour(Slider::backgroundColourId,dark);
        setColour(Slider::textBoxBackgroundColourId,well);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(Slider::textBoxTextColourId,amber);
        setColour(TextEditor::backgroundColourId,well);
        setColour(TextEditor::textColourId,ink);
        setColour(TextEditor::highlightColourId,rust);
        setColour(TextEditor::outlineColourId,line);
        setColour(TextEditor::focusedOutlineColourId,amber);
        setColour(CaretComponent::caretColourId,amber);
        setColour(Label::textColourId,ink);
        setColour(ScrollBar::thumbColourId,muted.withAlpha(.55f));
    }
    void accent(Colour c) {
        setColour(Slider::trackColourId,c);setColour(Slider::thumbColourId,c);
        setColour(TextButton::buttonOnColourId,c);
    }
    Font getTextButtonFont(TextButton&,int) override{return type(13);}
    Font getComboBoxFont(ComboBox& b) override{bool top=b.getName()=="source"||b.getName()=="roomMode";return type(top?14.f:13.f,false,top);}
    void positionComboBoxText(ComboBox& b,Label& l) override {
        bool top=b.getName()=="source"||b.getName()=="roomMode";
        l.setFont(getComboBoxFont(b));l.setBorderSize(BorderSize<int>(0));
        l.setBounds(top?0:9,0,b.getWidth()-(top?19:32),b.getHeight());
        l.setMinimumHorizontalScale(.92f);
    }
    void drawComboBox(Graphics& g,int w,int h,bool,int,int,int,int,ComboBox& b) override {
        if(b.getName()!="source" && b.getName()!="roomMode"){
            g.setColour(well);g.fillRoundedRectangle(.5f,.5f,float(w-1),float(h-1),4);
            g.setColour(b.isMouseOver()?amber:dark);g.drawRoundedRectangle(.5f,.5f,float(w-1),float(h-1),4,1);
        }
        g.setColour(muted);chevron(g,float(w-12),h*.5f,false);
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down) override {
        auto id=b.getName();
        if(id=="Output"||id=="Monitor"||id=="Changes")return;
        if(id.startsWith("find-")){
            bool focus=over || b.hasKeyboardFocus(false);
            g.setColour(focus?face:well);g.fillRect(b.getLocalBounds());
            g.setColour(focus?amber:line);g.fillRect(0,b.getHeight()-1,b.getWidth(),1);
            if(focus)g.fillRect(0,0,2,b.getHeight());
            return;
        }
        if(b.getProperties().contains("tab")){
            if(b.getToggleState()){
                g.setColour(well);g.fillRoundedRectangle(b.getLocalBounds().toFloat(),4);
                g.setColour(amber);g.fillRect(0,b.getHeight()-2,b.getWidth(),2);
            }
            return;
        }
        plate(g,b.getLocalBounds(),b.getToggleState(),over||b.hasKeyboardFocus(false),down);
        if(id.endsWith("Mute") && b.getToggleState()){
            g.setColour(b.findColour(TextButton::buttonOnColourId));
            g.fillRoundedRectangle(b.getLocalBounds().toFloat().reduced(1),3);
        }
    }
    void drawButtonText(Graphics& g,TextButton& b,bool over,bool) override {
        String id=b.getName(),label=b.getButtonText();
        auto r=b.getLocalBounds();
        if(id.startsWith("find-")){
            auto& fields=b.getProperties();
            auto cells=r.reduced(12,0);
            bool active=fields["active"];
            g.setColour(over?amber:muted);chevron(g,cells.removeFromRight(16).getCentreX(),cells.getCentreY(),true);
            g.setFont(type(12));g.setColour(muted);
            g.drawText(fields["section"].toString(),cells.removeFromRight(168),Justification::centredLeft);
            g.setFont(type(12.5f,false,true));g.setColour(active?amber:muted);
            g.drawText(fields["value"].toString(),cells.removeFromRight(175),Justification::centredLeft);
            g.setColour(active?ink:muted);g.setFont(type(13,true));
            g.drawText(fields["label"].toString(),cells,Justification::centredLeft);return;
        }
        if(b.getProperties().contains("summary")){
            auto inner=r.reduced(13,7);
            g.setColour(b.isEnabled()?ink:muted.withAlpha(.55f));g.setFont(type(13.5f,true));
            g.drawText(label,inner.removeFromTop(21),Justification::centredLeft);
            g.setColour(b.isEnabled()?amber:muted.withAlpha(.55f));g.setFont(type(12,false,true));
            g.drawText(b.getProperties()["summary"].toString(),inner,Justification::centredLeft);
            return;
        }
        if(id=="Output" || id=="Monitor"){
            g.setColour(over?ink:amber);g.setFont(type(label.length()>19?12.f:14.f,false,true));
            g.drawFittedText(label,r.withTrimmedRight(18),Justification::centredLeft,1);
            g.setColour(muted);chevron(g,r.getRight()-10.f,5,true);return;
        }
        bool tab=b.getProperties().contains("tab");
        if(tab || id=="Changes")g.setColour(!b.isEnabled()?muted.withAlpha(.45f):over||b.getToggleState()?amber:muted);
        else g.setColour(!b.isEnabled()?muted.withAlpha(.5f):b.getToggleState()?dark:ink);
        if(id=="Undo"){symbol(g,id,r.getCentreX(),r.getCentreY());return;}
        if(id=="long")label=text("×4");
        if(id=="mute"||id=="silence")label=b.getToggleState()?"MUTED":"MUTE";
        bool ms=id.endsWith("Mute")||id.endsWith("Solo")||id=="mute"||id=="silence";
        if(ms)label=label.toUpperCase();
        if(id=="Input"||id=="Reverb"){
            g.setFont(type(12));g.drawText(id,r.withTrimmedLeft(10),Justification::centredLeft);
            g.setColour(amber);auto value=label.substring(id.length()).trim();
            g.setFont(type(value.length()>=8?10.5f:12.f,false,true));
            g.drawText(value,r.withTrimmedRight(7),Justification::centredRight);return;
        }
        bool icon=id=="Presets"||id=="Find a control"||id=="Acoustic"||id=="Creative"||id=="Mix"||id=="Changes"||id=="freeze"||id=="Clear tail";
        if(icon){
            int inset=(id=="Acoustic"||id=="Creative")?13:0;
            symbol(g,id,17+inset,r.getCentreY());r.removeFromLeft(22+inset);r.removeFromRight(inset);
            if(id=="Presets"){chevron(g,float(r.getRight()-14),r.getCentreY(),false);r.removeFromRight(18);}
        }
        g.setFont(type(ms?10.5f:id=="Changes"||id=="freeze"||id=="Clear tail"?12.f:13.f,ms||tab));
        g.drawFittedText(label,r.reduced(3,0),Justification::centred,1,.85f);
    }
    Label* createSliderTextBox(Slider& s) override {
        auto* label=LookAndFeel_V4::createSliderTextBox(s);
        label->setFont(type(s.isRotary()&&s.getName()=="rt"?27.f:13.f,false,true));
        label->setBorderSize(BorderSize<int>(0));label->setMinimumHorizontalScale(.95f);
        if(s.getName().endsWith("Db")){
            label->setJustificationType(Justification::centredRight);
            label->setBorderSize(BorderSize<int>(0,0,0,6));
        }
        return label;
    }
    Slider::SliderLayout getSliderLayout(Slider& s) override {
        if(!s.isRotary()){
            auto layout=LookAndFeel_V4::getSliderLayout(s);
            if(s.getName().endsWith("Db")){
                layout.sliderBounds=layout.sliderBounds.translated(-3,0).withTrimmedRight(7);
                layout.textBoxBounds=layout.textBoxBounds.withSizeKeepingCentre(74,26);
            }
            return layout;
        }
        auto r=s.getLocalBounds();
        if(s.getName()=="rt"){
            int size=jmin(r.getHeight(),r.getWidth()-145);
            return {Box(0,0,size,r.getHeight()),Box(size+8,r.getCentreY()-5,118,38)};
        }
        auto value=r.removeFromBottom(22);
        int size=jmin(r.getWidth()>120?108:80,r.getWidth()-6,r.getHeight());
        return {r.withSizeKeepingCentre(size,size),value};
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,Slider&) override {
        drawDial(g,Rectangle<float>(float(x),float(y),float(w),float(h)),pos);
    }
    void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,Slider::SliderStyle,Slider& s) override {
        int cy=y+h/2;
        auto c=s.findColour(Slider::trackColourId);
        g.setColour(dark);g.fillRoundedRectangle(float(x),cy-3.f,float(w),6,3);
        g.setColour(c.withAlpha(.75f));g.fillRect(float(x),cy-1.f,jmax(0.f,pos-x),2.f);
        int thumbX=roundToInt(pos)-9;
        Box thumb(thumbX,cy-13,18,26);
        ColourGradient cap(Colour(0xff756f67),0,cy-13.f,dark,0,cy+13.f,false);
        cap.addColour(.49,dark);cap.addColour(.56,Colour(0xff574f48));
        g.setGradientFill(cap);g.fillRoundedRectangle(thumb.toFloat(),3);
        g.setColour(s.isMouseOver()?amber:Colours::black);g.drawRoundedRectangle(thumb.toFloat().reduced(.5f),3,1);
        g.setColour(c);g.fillRect(thumbX+1,cy-1,16,2);
    }
};
}
