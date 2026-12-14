#pragma once
#include "Widgets.h"

namespace ui {
// One flat list per category. Native buttons give each row a keyboard target
// and an accessible name without moving focus when a preset changes the model.
struct PresetList final : Component {
    static constexpr int header=30,rowHeight=34;
    struct Columns {
        Rectangle<int> name,character,model,decay;
        explicit Columns(Rectangle<int> r) {
            r.reduce(11,0);
            name=r.removeFromLeft(160);
            decay=r.removeFromRight(65);
            model=r.removeFromRight(122);
            character=r.withTrimmedRight(8);
        }
    };
    struct Item final : TextButton {
        const PresetCategory& category;
        const FactorySound& sound;
        const Values values;
        const String kind,time;
        Item(const PresetCategory& group,const FactorySound& s,const Model& model)
            :TextButton(s.name),category(group),sound(s),values(model.soundValues(s)),
             kind(s.hasRoom()?"Room Simulation":"Diffuse Field"),time(number(s.time())+" s") {
            setTitle(String(s.name)+", "+s.description+", "+kind+", "+time);
        }
        void reveal(){
            if(auto* view=findParentComponentOfClass<Viewport>()){
                auto area=view->getViewArea();
                if(getY()<area.getY()) view->setViewPosition(0,getY());
                else if(getBottom()>area.getBottom()) view->setViewPosition(0,getBottom()-area.getHeight());
            }
        }
        void focusGained(FocusChangeType cause) override {
            TextButton::focusGained(cause);
            if(cause==focusChangedByTabKey) reveal();
        }
        void paintButton(Graphics& g,bool over,bool down) override {
            bool selected=getToggleState(),focus=isEnabled() && (over || hasKeyboardFocus(false));
            const Columns cols(getLocalBounds());
            g.fillAll(selected?Colour(0xff493521):focus?face:well);
            g.setColour(line);g.fillRect(0,getHeight()-1,getWidth(),1);
            if(selected || focus){
                g.setColour(amber);g.fillRect(0,0,down || selected?3:1,getHeight()-1);
            }
            auto secondary=isEnabled()?muted:muted.withAlpha(.53f);
            g.setColour(!isEnabled()?secondary:selected?amber:ink);
            font(g,13.5f,true);
            g.drawFittedText(sound.name,cols.name,Justification::centredLeft,1,.9f);
            g.setColour(secondary);font(g,12.5f);
            g.drawFittedText(sound.description,cols.character,Justification::centredLeft,1,.9f);
            g.drawText(kind,cols.model,Justification::centredLeft);
            g.setColour(isEnabled()?amber:secondary);
            g.setFont(type(12.5f,false,true));
            g.drawText(time,cols.decay,Justification::centredRight);
        }
    };
    Component rows;
    struct ListViewport final : Viewport {
        bool keyPressed(const KeyPress& key) override {
            // Let the list audition the next sound, even when a row has focus.
            if(key==KeyPress::downKey || key==KeyPress::upKey) return false;
            return Viewport::keyPressed(key);
        }
    } view;
    std::vector<std::unique_ptr<Item>> items;
    const PresetCategory* current=nullptr;
    int currentFilter=-1;
    Item* previous=nullptr;
    PresetList(Model& model,std::function<void(const Values&)> load) {
        addAndMakeVisible(view);
        view.setViewedComponent(&rows,false);
        view.setScrollBarsShown(true,false);
        view.setSingleStepSizes(rowHeight,rowHeight);
        for(auto& group:presetCategories) for(auto& s:group.sounds){
            auto& item=*items.emplace_back(std::make_unique<Item>(group,s,model));
            rows.addChildComponent(item);
            item.onClick=[&item,load]{load(item.values);};
        }
    }
    void resetScroll(){current=nullptr;}
    void resized() override {
        view.setBounds(getLocalBounds().withTrimmedTop(header));
        resetScroll();
    }
    void paint(Graphics& g) override {
        Columns cols({0,0,rows.getWidth(),header});
        g.setColour(muted);font(g,11,true);
        g.drawText(String(rows.getHeight()/rowHeight)+" PRESETS",cols.name,Justification::centredLeft);
        g.drawText("CHARACTER",cols.character,Justification::centredLeft);
        g.drawText("MODEL",cols.model,Justification::centredLeft);
        g.drawText("DECAY",cols.decay,Justification::centredRight);
    }
    Item* matchingSound(const Model& model) const {
        for(auto& item:items)
            if((!item->sound.hasRoom() || !model.spatial()) && model.matches(item->values)) return item.get();
        return nullptr;
    }
    void update(bool allowRooms,const PresetCategory* group,int filter,Item* selected){
        bool changed=group!=current || filter!=currentFilter;
        current=group;
        currentFilter=filter;
        int count=0;
        for(auto& item:items){
            bool room=item->sound.hasRoom();
            item->setVisible(&item->category==group && (!filter || filter==(room?2:1)));
            if(item->isVisible()) ++count;
        }
        int height=count*rowHeight;
        int width=getWidth()-(height>view.getHeight()?view.getScrollBarThickness()+3:0);
        rows.setSize(jmax(0,width),height);
        int y=0;
        for(auto& item:items){
            if(!item->isVisible()) continue;
            item->setBounds(0,y,rows.getWidth(),rowHeight); y+=rowHeight;
            // JUCE ignores setToggleState on a disabled button.
            if(item->getToggleState()!=(item.get()==selected)){
                item->setEnabled(true);
                item->setToggleState(item.get()==selected,dontSendNotification);
            }
            item->setEnabled(!item->sound.hasRoom() || allowRooms);
        }
        if(changed) view.setViewPosition(0,0);
        if((changed || selected!=previous) && selected && selected->isVisible()) selected->reveal();
        previous=selected;
        repaint();
    }
    bool keyPressed(const KeyPress& key) override {
        if(key!=KeyPress::downKey && key!=KeyPress::upKey) return false;
        int step=key==KeyPress::downKey?1:-1,n=int(items.size());
        int start=step>0?-1:n;
        for(int i=0;i<n;++i) if(items[i]->isVisible() && items[i]->getToggleState()) start=i;
        for(int i=start+step;i>=0 && i<n;i+=step){
            auto& item=*items[i];
            if(!item.isVisible() || !item.isEnabled()) continue;
            item.onClick();
            item.reveal();
            if(item.isShowing()) item.grabKeyboardFocus();
            break;
        }
        return true;
    }
};
}
