#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class Controls final : public juce::Component {
    using State=juce::AudioProcessorValueTreeState;
    struct Row final : juce::Component {
        juce::Label label;
        juce::Slider slider;
        juce::ToggleButton toggle;
        juce::ComboBox choice;
        std::unique_ptr<State::SliderAttachment> sliderBinding;
        std::unique_ptr<State::ButtonAttachment> toggleBinding;
        std::unique_ptr<State::ComboBoxAttachment> choiceBinding;
        Row(State& state,const juce::String& id) {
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
        void resized() override {
            auto r=getLocalBounds().reduced(0,3);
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
    juce::Label roomInfo;
    int page=0;
    void select(int next) {
        page=next;
        for(int i=0;i<7;i++) tabs[i]->setToggleState(page==i,juce::dontSendNotification);
        reset.setVisible(page==2);
        roomInfo.setVisible(page>=3 && page<6);
        resetEvolution.setVisible(page==6);
        evolutionInfo.setVisible(page==6);
        for(auto* b:{&hard,&mixed,&soft}) b->setVisible(page==5);
        note.setText(page==0?"Match ACN order, normalization and pins at both ends.":
            page==1?"Buildup spreads arrivals. Grain groups them. Modulation varies pitch.":
            page==2?"Positive angles turn left, tilt up and roll left toward the ceiling.":
            page==6?"Expansion starts focused, then widens. Sway turns the late field.":
            page==3?"Room Send is wet only. Insert wet below 100% adds direct sound. HOA bypasses Room.":
            page==4?"From rear to front (+X), right to left (+Y), floor to ceiling (+Z).":
            "100% absorption removes that surface. These controls affect early reflections only.",juce::dontSendNotification);
        scroll.setViewPosition(0,0);
        resized();
    }
public:
    void setEvolution(const juce::String& text,bool expanding,bool swaying) {
        evolutionInfo.setText(text,juce::dontSendNotification);
        for(int i=60;i<=62;i++) rows[i]->setEnabled(expanding);
        rows[64]->setEnabled(swaying);
    }
    void setRoomInfo(const juce::String& text) {
        roomInfo.setText(text,juce::dontSendNotification);
    }
    Controls(State& state,std::function<void()> onReset) {
        for(auto id:{"trim","wet","mute","silence","order","norm","source","hoa","memory",
                     "rt","pre","buildup","texture","modulation","diffuse","low","high","motion","speed","long","freeze",
                     "envelopment","bias","azimuth","elevation","height","spread","colour",
                     "upper","lower","yaw","pitch","roll",
                     "roomMode","roomWet","earlyDb","earlyMute","lateDb","lateMute","roomMemory","bounces",
                     "length","width","heightM","sx","sy","sz","lx","ly","lz",
                     "rearWall","frontWall","rightWall","leftWall","floorWall","ceilingWall","wallHF",
                     "upperTime","lowerTime","expansion","startAz","startEl","focusTone","sway","swayRate"}) {
            auto* row=rows.add(new Row(state,id));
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
        constexpr int offsets[]={0,9,21,33,41,50,57,65};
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
