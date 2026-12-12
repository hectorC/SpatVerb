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
    juce::Label note;
    int page=0;
    void select(int next) {
        page=next;
        mix.setToggleState(page==0,juce::dontSendNotification);
        tail.setToggleState(page==1,juce::dontSendNotification);
        space.setToggleState(page==2,juce::dontSendNotification);
        reset.setEnabled(page==2);
        note.setText(page==0?"Match ACN order, normalization and pins at both ends.":
            page==1?"Low and high ratios scale the mid decay. Extended multiplies it by four.":
            "Positive angles turn left, tilt up and roll left toward the ceiling.",juce::dontSendNotification);
        scroll.setViewPosition(0,0);
        resized();
    }
public:
    Controls(State& state,std::function<void()> onReset) {
        for(auto id:{"trim","wet","mute","silence","order","norm","source","hoa","memory",
                     "rt","pre","diffuse","low","high","motion","speed","long","freeze",
                     "envelopment","bias","azimuth","elevation","height","spread","colour",
                     "upper","lower","yaw","pitch","roll"}) {
            auto* row=rows.add(new Row(state,id));
            body.addChildComponent(row);
        }
        for(auto* button:{&mix,&tail,&space,&reset}) {
            button->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff22695c));
            addAndMakeVisible(button);
        }
        mix.onClick=[this]{select(0);};
        tail.onClick=[this]{select(1);};
        space.onClick=[this]{select(2);};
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
        int w=head.getWidth()/4;
        for(auto* b:{&mix,&tail,&space,&reset}) b->setBounds(head.removeFromLeft(w).reduced(2));
        note.setBounds(r.removeFromBottom(28));
        scroll.setBounds(r);
        int begin=page*9,count=page==2?12:9;
        int h=std::clamp(r.getHeight()/count,34,45);
        body.setSize(std::max(0,r.getWidth()-scroll.getScrollBarThickness()),h*count);
        for(int i=0;i<rows.size();i++) {
            bool visible=i>=begin && i<begin+count;
            rows[i]->setVisible(visible);
            if(visible) rows[i]->setBounds(0,(i-begin)*h,body.getWidth(),h);
        }
    }
};
