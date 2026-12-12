#pragma once
#include "acoustic/Materials.h"
#include <juce_audio_processors/juce_audio_processors.h>

class Controls final : public juce::Component {
    using State=juce::AudioProcessorValueTreeState;
    struct Row final : juce::Component {
        juce::Label label,coefficients;
        juce::Slider slider;
        juce::ToggleButton toggle;
        juce::ComboBox choice;
        std::unique_ptr<State::SliderAttachment> sliderBinding;
        std::unique_ptr<State::ButtonAttachment> toggleBinding;
        std::unique_ptr<State::ComboBoxAttachment> choiceBinding;
        Row(State& state,const juce::String& id) {
            setName(id);
            auto* param=state.getParameter(id);
            auto name=param->getName(60);
            label.setText(name,juce::dontSendNotification);
            addAndMakeVisible(label);
            if(param->isBoolean()) {
                toggle.setTitle(name);toggle.setName(id);
                addAndMakeVisible(toggle);
                toggleBinding=std::make_unique<State::ButtonAttachment>(state,id,toggle);
            } else if(auto* choices=dynamic_cast<juce::AudioParameterChoice*>(param)) {
                choice.addItemList(choices->choices,1);
                choice.setTitle(name);choice.setName(id);
                addAndMakeVisible(choice);
                choiceBinding=std::make_unique<State::ComboBoxAttachment>(state,id,choice);
            } else {
                slider.setSliderStyle(juce::Slider::LinearHorizontal);
                slider.setTextBoxStyle(juce::Slider::TextBoxRight,false,70,24);
                slider.setColour(juce::Slider::trackColourId,juce::Colour(0xff78d9c4));
                slider.setColour(juce::Slider::thumbColourId,juce::Colour(0xffa1e9d8));
                slider.setTitle(name);slider.setName(id);
                addAndMakeVisible(slider);
                sliderBinding=std::make_unique<State::SliderAttachment>(state,id,slider);
            }
        }
        void addMaterial(State& state,const juce::String& id) {
            auto* param=static_cast<juce::AudioParameterChoice*>(state.getParameter(id));
            auto name=param->getName(60);
            label.setText(name.upToFirstOccurrenceOf(" ",false,false),juce::dontSendNotification);
            choice.setTitle(name);
            choice.setName(id);
            choice.addItemList(param->choices,1);
            addAndMakeVisible(choice);
            addChildComponent(coefficients);
            coefficients.setColour(juce::Label::textColourId,juce::Colour(0xffa1e9d8));
            choice.onChange=[this]{
                int i=choice.getSelectedItemIndex();
                slider.setVisible(i<=0);
                coefficients.setVisible(i>0);
                if(i>0) {
                    auto a=sv::materials[i].absorption;
                    auto pct=[](float x){return juce::String(x*100,1)+"%";};
                    coefficients.setText("L "+pct(a[0])+"   M "+pct(a[1])+"   H "+pct(a[2]),juce::dontSendNotification);
                }
            };
            choiceBinding=std::make_unique<State::ComboBoxAttachment>(state,id,choice);
            choice.onChange();
        }
        void resized() override {
            auto r=getLocalBounds().reduced(0,3);
            if(sliderBinding && choiceBinding) {
                label.setBounds(r.removeFromLeft(72));
                choice.setBounds(r.removeFromLeft(148).reduced(4,0));
                coefficients.setBounds(r);
                slider.setBounds(r);
                return;
            }
            label.setBounds(r.removeFromLeft(194));
            if(sliderBinding) slider.setBounds(r);
            if(choiceBinding) choice.setBounds(r.reduced(4,0));
            if(toggleBinding) toggle.setBounds(r.removeFromLeft(38));
        }
    };
    juce::OwnedArray<Row> rows;
    juce::Component body;
    juce::Viewport scroll;
    juce::TextButton mix{"Return"},tail{"Decay"},space{"Space"},reset{"Reset space"};
    juce::TextButton room{"Room"},positions{"Positions"},surfaces{"Surfaces"};
    juce::TextButton hard{"Reflective"},mixed{"Mixed"},soft{"Absorbent"};
    juce::TextButton evolve{"Evolve"},resetEvolution{"Reset evolution"};
    juce::Label evolutionInfo;
    juce::TextButton* tabs[7]{&mix,&tail,&space,&room,&positions,&surfaces,&evolve};
    juce::Label note;
    juce::String routing;
    juce::Label roomInfo;
    int page=0;
    bool linked=false;
    juce::String decayNote() const {
        return linked?"Room sets decay, pre-delay and buildup. Select Manual on the Room tab to edit.":
            "Buildup spreads arrivals. Grain groups them. Modulation varies pitch.";
    }
    void select(int next) {
        page=next;
        for(int i=0;i<7;i++) tabs[i]->setToggleState(page==i,juce::dontSendNotification);
        reset.setVisible(page==2);
        roomInfo.setVisible(page>=3 && page<6);
        resetEvolution.setVisible(page==6);
        evolutionInfo.setVisible(page==6);
        for(auto* b:{&hard,&mixed,&soft}) b->setVisible(page==5);
        note.setText(page==0?routing:
            page==1?decayNote():
            page==2?"Positive angles turn left, tilt up and roll left toward the ceiling.":
            page==6?"Expansion starts focused, then widens. Sway turns the late field.":
            page==3?"Room Send is wet only. Insert wet below 100% adds direct sound. HOA bypasses Room.":
            page==4?"From rear to front (+X), right to left (+Y), floor to ceiling (+Z).":
            "Absorption by band (low, mid, high). Custom sets one value for all bands.",juce::dontSendNotification);
        scroll.setViewPosition(0,0);
        resized();
    }
public:
    void setEvolution(const juce::String& text,bool expanding,bool swaying) {
        evolutionInfo.setText(text,juce::dontSendNotification);
        for(auto* row:rows) {
            auto id=row->getName();
            if(id=="startAz" || id=="startEl" || id=="focusTone") row->setEnabled(expanding);
            if(id=="swayRate") row->setEnabled(swaying);
        }
    }
    void setRouting(const juce::String& text,bool hoa,bool pair) {
        routing=text;
        if(page==0) note.setText(text,juce::dontSendNotification);
        rows[6]->setEnabled(!hoa);
        rows[8]->setEnabled(hoa || pair);
    }
    bool showPositions() const {return page==4;}
    void setRoomInfo(const juce::String& text,int mode,bool fromRoom) {
        linked=fromRoom;
        if(page==1) note.setText(decayNote(),juce::dontSendNotification);
        bool inRoom=false;
        for(auto* row:rows) {
            auto id=row->getName();
            if(id=="roomMode") {
                row->setEnabled(mode>=0);
                inRoom=true;
            } else if(id=="upperTime") break;
            else if(inRoom) row->setEnabled(id=="roomWet"?mode==2:mode>0);
            else if(id=="rt" || id=="pre" || id=="buildup" || id=="low" || id=="high" || id=="long")
                row->setEnabled(!linked);
        }
        roomInfo.setText(text,juce::dontSendNotification);
    }
    Controls(State& state,std::function<void()> onReset) {
        for(auto id:{"trim","wet","mute","silence","order","norm","source","hoa","memory",
                     "rt","pre","buildup","texture","modulation","diffuse","low","high","motion","speed","long","freeze",
                     "envelopment","bias","azimuth","elevation","height","spread","colour",
                     "upper","lower","yaw","pitch","roll",
                     "roomMode","tailModel","roomWet","earlyDb","earlyMute","lateDb","lateMute","roomMemory","bounces",
                     "length","width","heightM","sx","sy","sz","lx","ly","lz",
                     "rearWall","frontWall","rightWall","leftWall","floorWall","ceilingWall","wallHF",
                     "upperTime","lowerTime","expansion","startAz","startEl","focusTone","sway","swayRate"}) {
            auto* row=rows.add(new Row(state,id));
            if(row->getName().endsWith("Wall")) row->addMaterial(state,row->getName().dropLastCharacters(4)+"Mat");
            body.addChildComponent(row);
        }
        for(auto* button:tabs) {
            button->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff22695c));
            addAndMakeVisible(button);
        }
        for(int i=0;i<7;i++) tabs[i]->onClick=[this,i]{select(i);};
        body.addChildComponent(evolutionInfo);
        evolutionInfo.setColour(juce::Label::textColourId,juce::Colour(0xffa1e9d8));
        body.addChildComponent(resetEvolution);
        resetEvolution.onClick=[&state]{
            for(auto id:{"upperTime","lowerTime","expansion","startAz","startEl","focusTone","sway","swayRate"}) {
                auto* p=state.getParameter(id);
                p->beginChangeGesture();
                p->setValueNotifyingHost(p->getDefaultValue());
                p->endChangeGesture();
            }
        };
        body.addChildComponent(reset);
        body.addChildComponent(roomInfo);
        roomInfo.setColour(juce::Label::textColourId,juce::Colour(0xffa1e9d8));
        roomInfo.setFont(juce::Font(juce::FontOptions(14.f)));
        for(auto* b:{&hard,&mixed,&soft}) {
            body.addChildComponent(b);
            b->onClick=[this,b,&state]{
                for(auto id:{"rearMat","frontMat","rightMat","leftMat","floorMat","ceilingMat"}) {
                    auto* p=state.getParameter(id);
                    p->beginChangeGesture();
                    p->setValueNotifyingHost(0);
                    p->endChangeGesture();
                }
                for(auto id:{"rearWall","frontWall","rightWall","leftWall","floorWall","ceilingWall","wallHF"}) {
                    auto* p=state.getParameter(id);
                    p->beginChangeGesture();
                    p->setValueNotifyingHost(b==&mixed?p->getDefaultValue():b==&hard?.08f:.8f);
                    p->endChangeGesture();
                }
            };
        }
        reset.onClick=std::move(onReset);
        note.setColour(juce::Label::textColourId,juce::Colour(0xffafc7d1));
        note.setFont(juce::Font(juce::FontOptions(13.f)));
        addAndMakeVisible(note);
        scroll.setViewedComponent(&body,false);
        scroll.setScrollBarsShown(true,false);
        addAndMakeVisible(scroll);
        select(0);
    }
    void resized() override {
        auto r=getLocalBounds();
        if(r.isEmpty()) return;
        auto head=r.removeFromTop(32);
        int w=head.getWidth()/7;
        for(auto* b:tabs) b->setBounds(head.removeFromLeft(w).reduced(2));
        note.setBounds(r.removeFromBottom(28));
        scroll.setBounds(r);
        constexpr int offsets[]={0,9,21,33,42,51,58,66};
        int begin=offsets[page],count=offsets[page+1]-begin;
        int total=count+(page>=2)+(page>=5);
        int h=std::clamp(r.getHeight()/total,32,45);
        body.setSize(std::max(0,r.getWidth()-scroll.getScrollBarThickness()),h*total);
        auto area=body.getLocalBounds();
        if(page==6) evolutionInfo.setBounds(area.removeFromBottom(h));
        else if(page>=3) roomInfo.setBounds(area.removeFromBottom(h));
        auto bottom=area.removeFromBottom(h);
        reset.setBounds(bottom.reduced(2));
        resetEvolution.setBounds(bottom.reduced(2));
        int bw=bottom.getWidth()/3;
        for(auto* b:{&hard,&mixed,&soft}) b->setBounds(bottom.removeFromLeft(bw).reduced(2));
        for(int i=0;i<rows.size();i++) {
            bool visible=i>=begin && i<begin+count;
            rows[i]->setVisible(visible);
            if(visible) rows[i]->setBounds(0,(i-begin)*h,body.getWidth(),h);
        }
    }
};
