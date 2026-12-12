#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
using namespace juce;
#define CHECK(test) do { if (!(test)) { std::cerr<<"Failed: "<<#test<<std::endl;return 1; } } while(false)
template<typename T> T* findControl(Component& parent,const String& name) {
    for(auto* item:parent.getChildren()) {
        if(auto* hit=dynamic_cast<T*>(item);hit && hit->getName()==name) return hit;
        if(auto* child=findControl<T>(*item,name)) return child;
    }
    return nullptr;
}
int main(int argc,char** argv) {
    ScopedJuceInitialiser_GUI init;
    std::unique_ptr<AudioProcessor> processor(createPluginFilter());
    auto layout=processor->getBusesLayout();
    CHECK(layout.getMainOutputChannelSet()==AudioChannelSet::ambisonic(5));
    for(int n=1;n<=5;n++) {
        auto acn=AudioChannelSet::ambisonic(n);
        layout.outputBuses.set(0,acn);
        for(auto input:{AudioChannelSet::mono(),AudioChannelSet::stereo(),acn}) {
            layout.inputBuses.set(0,input);
            CHECK(processor->checkBusesLayoutSupported(layout));
        }
        layout.inputBuses.set(0,AudioChannelSet::ambisonic(n==1?2:1));
        CHECK(!processor->checkBusesLayoutSupported(layout));
    }
    layout.outputBuses.set(0,AudioChannelSet::stereo());
    CHECK(!processor->checkBusesLayoutSupported(layout));
    std::unique_ptr<AudioProcessorEditor> panel(processor->createEditor());
    ComboBox* network=nullptr;
    for(auto* child:panel->getChildren())
        if(child->getName()=="Network") network=dynamic_cast<ComboBox*>(child);
    CHECK(network && network->isVisible() && network->getNumItems()==3);
    CHECK(network->getText()=="32 lines");
    auto* param=processor->getParameters()[16];
    CHECK(!findControl<ComboBox>(*panel,"diffuser"));
    CHECK(findControl<Slider>(*panel,"diffuse")->getValue()==100);
    CHECK(std::abs(findControl<Slider>(*panel,"high")->getValue()-.42)<1.e-5);
    CHECK(processor->getParameters().size()==73);
    auto* order=findControl<ComboBox>(*panel,"order");
    auto* input=findControl<ComboBox>(*panel,"source");
    CHECK(order && order->getNumItems()==5 && order->getSelectedItemIndex()==2);
    CHECK(input && input->getNumItems()==3 && input->getSelectedItemIndex()==0);
    for(int i=0;i<5;i++) {
        order->setSelectedItemIndex(i,sendNotificationSync);
        CHECK(processor->getParameters()[5]->getValue()==.25f*i);
    }
    input->setSelectedItemIndex(2,sendNotificationSync);
    MemoryBlock routing;
    processor->getStateInformation(routing);
    order->setSelectedItemIndex(2,sendNotificationSync);
    input->setSelectedItemIndex(0,sendNotificationSync);
    processor->setStateInformation(routing.getData(),int(routing.getSize()));
    CHECK(order->getSelectedItemIndex()==4 && input->getSelectedItemIndex()==2);
    order->setSelectedItemIndex(2,sendNotificationSync);
    input->setSelectedItemIndex(0,sendNotificationSync);
    findControl<TextButton>(*panel,"Decay")->onClick();
    MemoryBlock onset;
    for(auto id:{"buildup","texture","modulation"}) {
        auto* knob=findControl<Slider>(*panel,id);
        CHECK(knob && knob->isVisible() && knob->getValue()==0);
        knob->setValue(37,sendNotificationSync);
    }
    processor->getStateInformation(onset);
    findControl<TextButton>(*panel,"Neutral Test")->onClick();
    for(auto id:{"buildup","texture","modulation"}) CHECK(findControl<Slider>(*panel,id)->getValue()==0);
    processor->setStateInformation(onset.getData(),int(onset.getSize()));
    for(auto id:{"buildup","texture","modulation"}) CHECK(findControl<Slider>(*panel,id)->getValue()==37);
    CHECK(param->getName(64)=="Network" && !param->isAutomatable());
    for(int i=0;i<3;++i) {
        panel->setSize(460+i*150,380+i*200);
        CHECK(panel->getLocalBounds().contains(network->getBounds()) && network->getWidth()>100);
        for(auto* child:panel->getChildren())
            CHECK(child==network || !child->getBounds().intersects(network->getBounds()));
        network->setSelectedItemIndex(i,sendNotificationSync);
        CHECK(param->getValue()==i*.5f);
        CHECK(network->getText()==String(16<<i)+" lines");
        std::cout<<network->getText()<<std::endl;
    }
    param->setValueNotifyingHost(0.5f);
    CHECK(network->getText()=="32 lines");
    panel->setSize(560,694);
    auto* space=findControl<TextButton>(*panel,"Space");
    auto* reset=findControl<TextButton>(*panel,"Reset space");
    CHECK(space && reset);
    space->onClick();
    auto* yaw=findControl<Slider>(*panel,"yaw");
    CHECK(yaw && yaw->isVisible() && yaw->getWidth()>0);
    yaw->setValue(90,sendNotificationSync);
    MemoryBlock saved;
    processor->getStateInformation(saved);
    CHECK(processor->getParameters()[28]->getValue()==.75f);
    reset->onClick();
    CHECK(yaw->getValue()==0);
    processor->setStateInformation(saved.getData(),int(saved.getSize()));
    CHECK(yaw->getValue()==90);
    reset->onClick();
    auto* evolve=findControl<TextButton>(*panel,"Evolve");
    auto* resetEvolve=findControl<TextButton>(*panel,"Reset evolution");
    CHECK(evolve && resetEvolve);
    evolve->onClick();
    auto* expand=findControl<Slider>(*panel,"expansion");
    auto* ratio=findControl<Slider>(*panel,"upperTime");
    CHECK(expand && ratio && expand->isVisible() && expand->getWidth()>0);
    CHECK(expand->getValue()==0 && ratio->getValue()==1);
    expand->setValue(.85,sendNotificationSync);
    ratio->setValue(1.45,sendNotificationSync);
    processor->getStateInformation(saved);
    resetEvolve->onClick();
    CHECK(expand->getValue()==0 && ratio->getValue()==1);
    processor->setStateInformation(saved.getData(),int(saved.getSize()));
    CHECK(std::abs(expand->getValue()-.85)<.001 && std::abs(ratio->getValue()-1.45)<.001);
    resetEvolve->onClick();
    auto* room=findControl<TextButton>(*panel,"Room");
    auto* mode=findControl<ComboBox>(*panel,"roomMode");
    CHECK(room && mode);
    room->onClick();
    CHECK(mode->getSelectedItemIndex()==0);
    mode->setSelectedItemIndex(1,sendNotificationSync);
    auto* walls=findControl<TextButton>(*panel,"Surfaces");
    auto* soft=findControl<TextButton>(*panel,"Absorbent");
    CHECK(walls && soft);
    walls->onClick();
    auto* model=findControl<ComboBox>(*panel,"tailModel");
    auto* side=findControl<ComboBox>(*panel,"leftMat");
    auto* flat=findControl<Slider>(*panel,"leftWall");
    CHECK(model && model->getText()=="Manual" && side && side->getText()=="Custom");
    model->setSelectedItemIndex(1,sendNotificationSync);
    side->setSelectedItemIndex(6,sendNotificationSync);
    CHECK(side->getText()=="Curtain" && flat && !flat->isVisible());
    processor->getStateInformation(saved);
    soft->onClick();
    CHECK(side->getText()=="Custom" && flat->isVisible());
    model->setSelectedItemIndex(0,sendNotificationSync);
    processor->setStateInformation(saved.getData(),int(saved.getSize()));
    CHECK(model->getText()=="From room" && side->getText()=="Curtain" && !flat->isVisible());
    soft->onClick();
    CHECK(findControl<Slider>(*panel,"ceilingWall")->getValue()==80);
    processor->getStateInformation(saved);
    mode->setSelectedItemIndex(0,sendNotificationSync);
    processor->setStateInformation(saved.getData(),int(saved.getSize()));
    CHECK(mode->getSelectedItemIndex()==1);
    room->onClick();
    for(auto* param:processor->getParameters()) {
        auto id=dynamic_cast<RangedAudioParameter*>(param)->paramID;
        if(id!="size") CHECK(findControl<Component>(*panel,id));
    }
    if(argc>=2) {
        bool surfaces=argc==3 && String(argv[2])=="surfaces";
        bool formats=argc==3 && String(argv[2])=="formats";
        if(formats) {
            mode->setSelectedItemIndex(0,sendNotificationSync);
            order->setSelectedItemIndex(4,sendNotificationSync);
            input->setSelectedItemIndex(2,sendNotificationSync);
        } else if(surfaces) {
            findControl<TextButton>(*panel,"Mixed")->onClick();
            for(auto setting:{std::pair{"frontMat",2},{"rightMat",6},{"leftMat",6},{"floorMat",3},{"ceilingMat",7}})
                findControl<ComboBox>(*panel,setting.first)->setSelectedItemIndex(setting.second,sendNotificationSync);
        } else if(argc==3) {
            mode->setSelectedItemIndex(0,sendNotificationSync);
            for(auto setting:{std::pair{"upperTime",1.6}, {"lowerTime",.55}, {"expansion",1.1},
                              {"startAz",-55.}, {"startEl",-30.}, {"sway",75.}, {"swayRate",.12}})
                findControl<Slider>(*panel,setting.first)->setValue(setting.second,sendNotificationSync);
        }
        panel.reset();
        panel.reset(processor->createEditor());
        findControl<TextButton>(*panel,formats?"Return":surfaces?"Surfaces":argc==3?"Evolve":"Room")->onClick();
        if(surfaces) CHECK(!findControl<Slider>(*panel,"rt")->isEnabled());
        auto image=panel->createComponentSnapshot(panel->getLocalBounds());
        auto file=File::getCurrentWorkingDirectory().getChildFile(argv[1]);
        FileOutputStream stream(file);
        CHECK(stream.openedOk() && stream.setPosition(0) && stream.truncate().wasOk());
        CHECK(PNGImageFormat().writeImageToStream(image,stream));
    }
}
