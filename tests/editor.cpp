#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
#include "../plugin/EvolutionPreview.h"
#include "../plugin/FactoryPresets.h"
using namespace juce;
#define CHECK(test) do { if (!(test)) { std::cerr<<"Failed: "<<#test<<std::endl;return 1; } } while(false)
template<typename T> T* findControl(Component& parent,const String& name) {
    for(auto* item:parent.getChildren()) {
        if(auto* hit=dynamic_cast<T*>(item);hit && hit->getName()==name) return hit;
        if(auto* child=findControl<T>(*item,name)) return child;
    }
    return nullptr;
}
struct AutomationWatch final : AudioProcessorParameter::Listener {
    int starts=0,ends=0,writes=0;
    void parameterGestureChanged(int,bool start) override {if(start) ++starts;else ++ends;}
    void parameterValueChanged(int,float) override {++writes;}
};
int main(int argc,char** argv) {
    {
        ui::EvolutionPreview motion;
        CHECK(!motion.advance(1,0,.25f,false));
        CHECK(motion.advance(1,90,.25f,false));
        CHECK(motion.concentration()==0 && motion.swing(90)==90);
        motion.setDuration(2);
        CHECK(motion.concentration()==1);
        CHECK(!motion.advance(1,90,.25f,true) && motion.concentration()==1 && motion.swing(90)==90);
        CHECK(motion.advance(1,90,.25f,false) && motion.concentration()==.5f);
        motion.setDuration(4);CHECK(motion.concentration()==.5f);motion.setDuration(2);
        CHECK(motion.advance(1,90,.25f,false) && motion.concentration()==0 && motion.swing(90)==-90);
        motion.setDuration(0);
        CHECK(motion.concentration()==0 && motion.swing(0)==0);
        // A swaying start and a fixed Spatial Focus can point in opposite directions.
        motion={};
        motion.setDuration(2,2,2);
        auto imageAt=[&](float focus){
            return ui::SpatialImage(motion,motion.swing(90),0,0,0,focus,-90,0,0,0);
        };
        const auto front=ui::SpatialImage::aim(0,0),left=ui::SpatialImage::aim(90,0),right=ui::SpatialImage::aim(-90,0);
        CHECK(imageAt(0).energy(front)>.99f && imageAt(0).energy(left)<.03f);
        CHECK(motion.advance(1,90,.25f,false));
        auto combined=imageAt(50);
        CHECK(combined.energy(left)>combined.energy(front) && combined.energy(right)>combined.energy(front));
        CHECK(imageAt(100).energy(right)>.98f && imageAt(100).energy(left)<.03f);
        CHECK(motion.advance(1,90,.25f,false));
        CHECK(imageAt(0).energy(front)==imageAt(0).energy(left) && imageAt(50).energy(right)>imageAt(50).energy(front));
        motion.setDuration(0,2,1);
        CHECK(imageAt(0).energy({0,0,1})>imageAt(0).energy({0,0,-1}));
        motion.setDuration(0,1,2);
        CHECK(imageAt(0).energy({0,0,1})<imageAt(0).energy({0,0,-1}));
        motion.setDuration(.25f,1,2);
        CHECK(motion.concentration()==1);
        CHECK(motion.advance(.125,90,.25f,false));
        auto phase=motion.cycles;
        motion.setDuration(.25f,1,2);
        CHECK(motion.concentration()==.5f && motion.cycles==phase);
    }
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
    auto combo=[&](String id){return findControl<ComboBox>(*panel,id);};
    auto slider=[&](String id){return findControl<Slider>(*panel,id);};
    auto button=[&](String id){return findControl<TextButton>(*panel,id);};
    auto click=[&](String id){
        auto* b=button(id);
        if(!b || !b->isEnabled() || !b->isVisible() || !b->onClick) {
            std::cerr<<"Missing or disabled button "<<id<<std::endl;std::exit(1);
        }
        b->onClick();
    };
    auto set=[&](String id,double value){slider(id)->setValue(value,sendNotificationSync);};
    auto select=[&](String id,int index){combo(id)->setSelectedItemIndex(index,sendNotificationSync);};
    auto snapshot=[&](String name,float scale=1){
        if(argc<2) return;
        auto image=panel->createComponentSnapshot(panel->getLocalBounds(),true,scale);
        FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile(argv[1]).getChildFile(name+".png"));
        if(!out.openedOk() || !out.setPosition(0) || !out.truncate().wasOk()
            || !PNGImageFormat().writeImageToStream(image,out)) std::exit(2);
    };
    auto state=[&]{MemoryBlock b;processor->getStateInformation(b);return b;};
    auto recall=[&](const MemoryBlock& b){
        panel.reset();
        processor->setStateInformation(b.getData(),int(b.getSize()));
        panel.reset(processor->createEditor());
    };
    processor->setRateAndBufferSizeDetails(48000,128);
    processor->prepareToPlay(48000,128);
    CHECK(processor->getParameters().size()==76);
    for(auto* param:processor->getParameters()){
        auto id=dynamic_cast<RangedAudioParameter*>(param)->paramID;
        CHECK(id=="hoa" || findControl<Component>(*panel,id));
    }
    CHECK(combo("roomMode")->getNumItems()==2 && combo("roomMode")->getSelectedItemIndex()==0);
    CHECK(button("Acoustic")->getToggleState() && button("Decay")->getToggleState());
    CHECK(!button("Position")->isEnabled() && !button("Room")->isEnabled());
    CHECK(button("long")->isVisible() && std::abs(slider("diffuse")->getValue()-100)<.001);
    CHECK(!slider("earlyDb")->isEnabled() && slider("lateDb")->isEnabled());
    CHECK(slider("directDb")->isEnabled() && slider("directDb")->getValue()==-60);
    for(auto index:{2,3,31,32,34}){
        auto* p=processor->getParameters()[index];
        CHECK(p->getText(0,16)=="-inf" && p->getValueForText("-inf")==0.f);
        CHECK(p->getValueForText(String::fromUTF8("−∞ dB"))==0.f);
        CHECK(p->getText(p->getValueForText("-59.99"),16)=="-59.99");
    }
    CHECK(!button("directMute")->getToggleState() && !button("directSolo")->isEnabled());
    auto summary=[&]{return findControl<Label>(*panel,"Sound components");};
    CHECK(summary() && !summary()->hitTest(2,2));
    CHECK(!button("Mix") && !button("Monitor") && !button("Clear solos")->isVisible());
    CHECK(button("lateSolo")->isEnabled() && summary()->getText().startsWith("Late only"));
    CHECK(std::abs(slider("high")->getValue()-.42)<.001);
    if(argc>=2){
        auto defaults=state();
        panel->setSize(980,780);select("roomMode",1);
        set("rt",2.4);set("pre",24);set("buildup",80);set("low",1.25);set("high",.5);
        set("diffuse",86);set("directDb",-6);click("help-pre");
        snapshot("instrument");snapshot("instrument125",1.25f);
        snapshot("instrument150",1.5f);snapshot("instrument200",2.f);
        recall(defaults);
    }
    auto original=state();
    auto initialBounds=panel->getLocalBounds();
    click("help-pre");
    CHECK(findControl<Label>(*panel,"Help")->getText().contains("19 ms"));
    snapshot("decay");
    auto pointerEvent=[](Component* receiver,Point<float> point,int mods=ModifierKeys::leftButtonModifier){
        return MouseEvent(Desktop::getInstance().getMainMouseSource(),point,ModifierKeys(mods),
                          1,0,0,0,0,receiver,receiver,Time::getCurrentTime(),point,Time::getCurrentTime(),1,true);
    };
    {
        panel->setVisible(true);
        auto* backdrop=findControl<Component>(*panel,"Panel backdrop");
        auto* card=findControl<Component>(*panel,"Floating panel");
        auto* preview=findControl<Component>(*panel,"Room preview");
        auto* mainHelp=findControl<Label>(*panel,"Help");
        auto* panelHelp=findControl<Label>(*panel,"Panel help");
        CHECK(backdrop && card && preview && mainHelp && panelHelp);
        auto helpBefore=mainHelp->getText();
        panel->setSize(800,650);
        auto compactState=state();
        auto previewBounds=preview->getBounds();
        for(auto id:{"Output","Find a control","Presets","Changes"}){
            click(id);
            CHECK(backdrop->isVisible() && backdrop->getBounds()==panel->getLocalBounds());
            CHECK(card->isVisible() && backdrop->getLocalBounds().contains(card->getBounds()));
            CHECK(button("Decay")->isVisible() && preview->isVisible() && preview->getBounds()==previewBounds);
            CHECK(panel->getComponentAt(card->getX()+8,card->getY()+10)==card);
            auto pos=button("A")->getBounds().getCentre();
            CHECK(panel->getComponentAt(pos)==backdrop);
            if(String(id)=="Output"){
                auto bounds=card->getBounds();
                auto footer=panelHelp->getBounds();
                click("help-order");
                CHECK(panelHelp->getText().contains("decoder") && panelHelp->getBounds()==footer);
                CHECK(card->getBounds()==bounds && mainHelp->getText()==helpBefore);
                backdrop->mouseDown(pointerEvent(backdrop,pos.toFloat()));
            }else if(String(id)=="Find a control"){
                auto* search=findControl<TextEditor>(*panel,"Search");
                CHECK(search && search->isVisible());
                search->onEscapeKey();
            }else CHECK(panel->keyPressed(KeyPress(KeyPress::escapeKey)));
            CHECK(!backdrop->isVisible() && mainHelp->getText()==helpBefore && compactState==state());
        }
        click("Find a control");
        auto* query=findControl<TextEditor>(*panel,"Search");
        query->setText("mix",false);query->onTextChange();
        CHECK(button("find-wet")->isVisible() && !button("find-pre")->isVisible());
        click("find-wet");
        CHECK(!backdrop->isVisible() && mainHelp->getText().contains("direct sound"));
        CHECK(state()==compactState && slider("wet")->getParentComponent()==panel.get());
        click("lateSolo");
        CHECK(button("Clear solos")->isVisible() && !backdrop->isVisible());
        snapshot("compactSolo");
        CHECK(!button("Clear solos")->getBounds().intersects(summary()->getBounds()));
        click("Clear solos");
        CHECK(!button("Clear solos")->isVisible() && !button("lateSolo")->getToggleState());
        CHECK(!backdrop->isVisible() && state()==compactState);
        for(auto id:{"trim","wet"}){
            auto* f=slider(id);
            double before=f->getValue();
            auto e=pointerEvent(f,{30,12},ModifierKeys::leftButtonModifier);
            f->mouseDown(e);
            f->mouseDrag(e.withNewPosition(Point<float>{20,12}));
            f->mouseUp(e);
            CHECK(f->getMouseDragSensitivity()>=128 && f->getValue()<before);
            click("Undo");
            CHECK(f->getValue()==before);
        }
        panel.reset();
        panel.reset(processor->createEditor());
        CHECK(panel->getWidth()==800 && panel->getHeight()==650);
        panel->setSize(950,710);
        auto resized=state();
        recall(compactState);
        CHECK(panel->getWidth()==800 && panel->getHeight()==650);
        recall(resized);
        CHECK(panel->getWidth()==jmin(950,initialBounds.getWidth()) && panel->getHeight()==jmin(710,initialBounds.getHeight()));
        panel->setSize(initialBounds.getWidth(),initialBounds.getHeight());
    }
    {
        for(auto id:{"trim","wet","directDb","earlyDb","lateDb"}){
            auto* s=slider(id);
            const bool mix=String(id)=="trim" || String(id)=="wet";
            CHECK(s->getMaximum()==(mix?24:6));
            if(mix) CHECK(s->getValueFromText("+24 dB")==24);
            CHECK(std::abs(s->valueToProportionOfLength(0)-.78)<1.e-6);
            for(int i=0;i<=100;++i){
                auto fraction=i*.01;
                CHECK(std::abs(s->valueToProportionOfLength(s->proportionOfLengthToValue(fraction))-fraction)<1.e-6);
            }
            CHECK(s->getValueFromText("-inf")==-60 && s->getValueFromText(String::fromUTF8("−8,25 dB"))==-8.25);
            CHECK(s->getValueFromText("typo")==s->getValue() && s->getValueFromText("95 dB")==s->getValue());
        }
        auto* dial=slider("pre");
        CHECK(dial->isRotary() && slider("rt")->isRotary());
        auto dragDial=[&](bool fine){
            auto e=pointerEvent(dial,{35,45},ModifierKeys::leftButtonModifier|(fine?ModifierKeys::shiftModifier:0));
            dial->mouseDown(e);
            dial->mouseDrag(e.withNewPosition(Point<float>{35,20}));
            dial->mouseUp(e);
            return dial->getValue();
        };
        AutomationWatch turns;
        for(auto* p:processor->getParameters()) p->addListener(&turns);
        auto pre=dragDial(false);
        CHECK(pre>0 && turns.starts==1 && turns.ends==1 && turns.writes==1);
        for(auto* p:processor->getParameters()) p->removeListener(&turns);
        click("Undo");CHECK(dial->getValue()==0);
        auto precise=dragDial(true);
        CHECK(precise>0 && precise<pre);
        dial->mouseDoubleClick(pointerEvent(dial,{35,45}));
        CHECK(dial->getValue()==0);
        CHECK(slider("rt")->getValueFromText(" 2.35 s")==2.35);
        CHECK(slider("rt")->getValueFromText("3 ms")==slider("rt")->getValue());
        set("directDb",-59.99);
        CHECK(button("directSolo")->isEnabled());
        click("Undo");CHECK(slider("directDb")->getValue()==-60);
        auto* fader=slider("lateDb");
        auto dragFader=[&](bool fine){
            auto e=pointerEvent(fader,{90,12},ModifierKeys::leftButtonModifier|(fine?ModifierKeys::shiftModifier:0));
            fader->mouseDown(e);
            fader->mouseDrag(e.withNewPosition(Point<float>{80,12}));
            fader->mouseDrag(e.withNewPosition(Point<float>{60,12}));
            fader->mouseUp(e);
            return fader->getValue();
        };
        AutomationWatch edits;
        for(auto* p:processor->getParameters()) p->addListener(&edits);
        double normal=dragFader(false);
        CHECK(normal< -1 && edits.starts==1 && edits.ends==1 && edits.writes==2);
        for(auto* p:processor->getParameters()) p->removeListener(&edits);
        click("Undo");CHECK(fader->getValue()==0);
        double fine=dragFader(true);
        CHECK(std::abs(fine-normal*.1)<.012);
        fader->mouseDoubleClick(pointerEvent(fader,{31,10}));
        CHECK(fader->getValue()==0);
        fader->mouseWheelMove(pointerEvent(fader,{40,10},0),{0,1,false,false,false});
        CHECK(fader->getValue()==0);
        CHECK(fader->keyPressed(KeyPress(KeyPress::leftKey)) && fader->getValue()==-.5);
        CHECK(fader->keyPressed(KeyPress(KeyPress::rightKey,ModifierKeys::shiftModifier,0)));
        CHECK(std::abs(fader->getValue()+.4)<.001);
        recall(original);
    }
    click("Creative");
    CHECK(button("Decay")->getToggleState());
    click("Space");
    CHECK(slider("yaw")->isVisible() && slider("azimuth")->isEnabled());
    click("Acoustic");
    CHECK(button("Decay")->getToggleState());
    click("Creative");
    CHECK(button("Space")->getToggleState() && original==state());
    click("Output");snapshot("routing");
    CHECK(combo("size")->isVisible() && combo("size")->getText()=="32 lines");
    CHECK(!processor->getParameters()[16]->isAutomatable());
    for(int i=0;i<3;i++){select("size",i);CHECK(processor->getParameters()[16]->getValue()==i*.5f);}
    select("size",1);
    for(int i=0;i<5;i++){
        select("order",i);CHECK(processor->getParameters()[5]->getValue()==i*.25f);
    }
    select("Routing input",2);CHECK(!combo("roomMode")->isEnabled() && combo("source")->getSelectedItemIndex()==2);
    select("Routing input",3);CHECK(processor->getParameters()[9]->getValue()==1);
    auto routing=state();
    select("order",2);click("Close");select("source",0);
    recall(routing);
    CHECK(combo("order")->getSelectedItemIndex()==4 && combo("source")->getSelectedItemIndex()==3);
    select("source",0);click("Output");select("order",2);click("Close");
    click("Acoustic");select("roomMode",1);
    CHECK(button("Room")->isEnabled() && slider("directDb")->getValue()==-60);
    panel->setSize(980,780);click("Room");snapshot("dimensions");
    CHECK(!slider("modes")->isEnabled() && slider("reference")->isEnabled());
    CHECK(!button("travel")->getToggleState());
    select("tailModel",1);
    CHECK(slider("modes")->isEnabled());
    click("travel");set("reference",.35);set("modes",75);
    snapshot("physical");
    panel->setSize(800,650);snapshot("compactPhysical");panel->setSize(980,780);
    auto physical=state();
    set("modes",0);click("travel");set("reference",2);
    recall(physical);
    CHECK(button("travel")->getToggleState() && std::abs(slider("reference")->getValue()-.35)<.001);
    CHECK(slider("modes")->getValue()==75);
    click("travel");set("reference",1);set("modes",50);select("tailModel",0);
    click("Reflections");snapshot("reflections");
    click("Position");set("sx",75);
    snapshot("room");
    auto* plan=findControl<Component>(*panel,"Room preview");
    CHECK(plan && plan->isVisible());
    auto planImage=plan->createComponentSnapshot(plan->getLocalBounds());
    auto event=[&](Point<float> point){return pointerEvent(plan,point);};
    AutomationWatch drag;
    for(auto* p:processor->getParameters()) p->addListener(&drag);
    float cx=plan->getWidth()*.5f;
    // Locate the source marker in the rendered plan, independent of display size.
    int top=0;
    while(top<planImage.getHeight() && planImage.getPixelAt(int(cx),top)!=Colour(0xff914a2c)) ++top;
    CHECK(top<planImage.getHeight());
    plan->mouseDown(event({cx,top+11.f}));
    plan->mouseDrag(event({cx+20,top+50.f}));
    plan->mouseDrag(event({cx+30,top+85.f}));
    plan->mouseUp(event({cx+30,top+85.f}));
    for(auto* p:processor->getParameters()) p->removeListener(&drag);
    CHECK(drag.starts==2 && drag.ends==2 && drag.writes>=2);
    CHECK(slider("sx")->getValue()<50 && slider("sy")->getValue()<50);
    click("Undo");CHECK(slider("sx")->getValue()==75 && slider("sy")->getValue()==50);
    click("Show height");snapshot("height");
    panel->setSize(800,650);snapshot("compactRoom");panel->setSize(980,780);
    select("roomMode",0);CHECK(button("Decay")->getToggleState() && !button("Position")->isEnabled());
    select("roomMode",1);click("Position");CHECK(slider("sx")->getValue()==75);
    click("Materials");select("leftMat",6);
    CHECK(!slider("leftWall")->isEnabled() && slider("leftWall")->isVisible());
    snapshot("materials");
    auto* mainView=combo("leftMat")->findParentComponentOfClass<Viewport>();
    CHECK(mainView);
    panel->setSize(800,650);
    mainView->setViewPosition(0,100);
    auto scrolled=mainView->getViewPositionY();
    CHECK(scrolled>0);
    click("Find a control");snapshot("find");
    auto* results=button("find-pre")->findParentComponentOfClass<Viewport>();
    CHECK(results && results!=mainView);
    results->setViewPosition(0,240);
    click("Close");
    CHECK(mainView->getViewPositionY()==scrolled && button("Materials")->getToggleState());
    panel->setSize(980,780);click("Presets");snapshot("presets");
    CHECK(!button("Tools") && !button("Music") && !button("Sound Art") && !button("Film & Dialogue"));
    CHECK(button("Physical")->getToggleState() && !button("Experimental")->getToggleState());
    click("Close");CHECK(combo("All surfaces")->isVisible());
    select("All surfaces",0);CHECK(slider("frontWall")->getValue()==8);
    select("All surfaces",1);CHECK(slider("floorWall")->getValue()==15 && slider("ceilingWall")->getValue()==45);
    click("Undo");click("Undo");CHECK(combo("leftMat")->getSelectedItemIndex()==6);
    select("All surfaces",2);CHECK(combo("All surfaces")->getText()=="All surfaces");
    CHECK(combo("leftMat")->getSelectedItemIndex()==0 && slider("ceilingWall")->getValue()==80);
    click("Undo");CHECK(combo("leftMat")->getSelectedItemIndex()==6);
    click("Decay");select("tailModel",1);
    CHECK(!slider("rt")->isEnabled() && slider("diffuse")->isEnabled());
    click("Creative");click("Decay");
    CHECK(!slider("rt")->isEnabled());
    select("tailModel",0);set("rt",10);click("long");set("diffuse",40);
    click("Texture");CHECK(!slider("diffuse")->isRotary());CHECK(slider("diffuse")->getValue()==40 && slider("speed")->isVisible());
    for(auto id:{"texture","modulation"}) set(id,37);
    snapshot("texture");
    click("Tone");CHECK(slider("low")->isRotary() && !slider("upper")->isEnabled());
    click("colour");set("upper",4);set("lower",-8);snapshot("tone");
    click("Undo");click("Undo");click("Undo");
    CHECK(!slider("lower")->isEnabled());
    click("Presets");click("Surround Hall");click("Close");CHECK(slider("texture")->getValue()==0);
    click("Undo");CHECK(slider("modulation")->getValue()==37);
    click("Space");set("yaw",90);CHECK(processor->getParameters()[27]->getValue()==.75f);
    CHECK(slider("bias")->getValue()==0 && slider("azimuth")->isEnabled() && slider("elevation")->isEnabled());
    set("elevation",90);CHECK(!slider("azimuth")->isEnabled());
    set("elevation",-90);CHECK(!slider("azimuth")->isEnabled());
    set("elevation",0);
    set("bias",65);set("azimuth",42);set("height",25);set("spread",12);set("roll",-18);
    CHECK(slider("azimuth")->isEnabled());snapshot("space");
    click("Tone");click("colour");set("upper",4);set("lower",-8);click("Space");
    click("Reset Space");CHECK(slider("yaw")->getValue()==0 && slider("bias")->getValue()==0);
    CHECK(button("colour")->getToggleState() && slider("upper")->getValue()==4 && slider("lower")->getValue()==-8);
    click("Undo");CHECK(slider("bias")->getValue()==65);click("Reset Space");
    click("Evolution");CHECK(!slider("focusTone")->isEnabled());
    auto* guidance=findControl<Label>(*panel,"Tab guidance");
    CHECK(guidance && guidance->getText().contains("aim the tail"));
    CHECK(slider("sway")->isEnabled() && !slider("swayRate")->isEnabled());
    auto hintBounds=guidance->getBounds();
    set("sway",90);set("swayRate",.25);
    CHECK(slider("swayRate")->isEnabled() && guidance->getText().contains("hear Sway"));
    click("help-expansion");CHECK(findControl<Label>(*panel,"Help")->getText().contains("Sway"));
    snapshot("swayDiffuse");
    click("freeze");CHECK(guidance->getText().contains("Freeze pauses"));click("freeze");
    set("expansion",50);
    CHECK(slider("expansion")->getMaximum()==100 && slider("expansion")->getTextFromValue(50).contains("%"));
    CHECK(processor->getParameters()[59]->getName(64)=="Expansion (%)");
    set("upperTime",1.45);set("startAz",45);
    CHECK(slider("focusTone")->isEnabled() && guidance->getText().contains("swings"));
    CHECK(hintBounds==guidance->getBounds());
    snapshot("creative");
    set("startEl",90);CHECK(guidance->getText().contains("Start elevation"));set("startEl",0);
    set("bias",90);CHECK(guidance->getText().contains("Spatial Focus"));set("bias",0);
    CHECK(button("Tone")->getRight()<=button("Evolution")->getX());
    CHECK(button("Evolution")->getRight()<=button("Space")->getX());
    auto* display=findControl<Component>(*panel,"Room preview");
    auto globe=[&]{
        auto box=display->getLocalBounds().withTrimmedTop(46).withTrimmedBottom(98);
        return display->createComponentSnapshot(box,true);
    };
    auto sameGlobe=[](const Image& a,const Image& b){
        if(a.getBounds()!=b.getBounds()) return false;
        for(int i=0;i<a.getWidth();++i) for(int j=0;j<a.getHeight();++j)
            if(a.getPixelAt(i,j)!=b.getPixelAt(i,j)) return false;
        return true;
    };
    auto initial=globe();
    set("bias",42);set("azimuth",-80);set("pitch",25);set("yaw",15);set("spread",-24);
    auto sound=state();
    auto shaped=globe();
    CHECK(!sameGlobe(initial,shaped));
    snapshot("imageEvolution");
    click("Space");snapshot("imageSpace");
    CHECK(!button("Evolution view")->isVisible() && sameGlobe(shaped,globe()));
    click("Evolution");
    CHECK(button("Evolution view")->isVisible() && button("Evolution view")->getButtonText()=="Show decay");
    click("Evolution view");snapshot("evolutionDecay");
    CHECK(button("Evolution view")->getButtonText()=="Show image" && !sameGlobe(shaped,globe()));
    click("Space");CHECK(!button("Evolution view")->isVisible() && sameGlobe(shaped,globe()));
    click("Evolution");CHECK(button("Evolution view")->getButtonText()=="Show image");
    click("Evolution view");
    CHECK(sound==state() && sameGlobe(shaped,globe()));
    click("Space");click("Reset Space");click("Evolution");
    set("sway",0);CHECK(guidance->getText().contains("starts focused"));
    click("Reset Evolution");CHECK(slider("upperTime")->getValue()==1);
    click("Undo");CHECK(std::abs(slider("upperTime")->getValue()-1.45)<.001);
    click("Changes");snapshot("changes");click("Reset Creative");
    CHECK(slider("texture")->getValue()==0 && slider("diffuse")->getValue()==40);
    click("Close");click("Find a control");click("find-pre");
    CHECK(button("Creative")->getToggleState() && button("Decay")->getToggleState());
    set("directDb",-6);
    click("Copy");click("B");set("rt",7);click("A");
    CHECK(std::abs(slider("rt")->getValue()-10)<.001 && slider("directDb")->getValue()==-6);
    click("Undo");CHECK(std::abs(slider("rt")->getValue()-7)<.001);
    auto saved=state();
    click("earlySolo");click("lateSolo");
    CHECK(saved==state() && button("earlySolo")->getToggleState() && button("lateSolo")->getToggleState());
    click("earlyMute");CHECK(!button("earlySolo")->getToggleState());
    recall(saved);
    CHECK(!button("earlySolo")->getToggleState() && !button("lateSolo")->getToggleState());
    CHECK(slider("directDb")->getValue()==-6 && !button("directMute")->getToggleState());
    click("help-wet");snapshot("levels");
    for(int width:{800,980,1300,1440}){
        panel->setSize(width,width==800?650:800);
        auto* mainScroll=slider("rt")->findParentComponentOfClass<Viewport>();
        CHECK(mainScroll && mainScroll->getViewedComponent()->getHeight()<=mainScroll->getViewHeight());
        for(auto id:{"source","roomMode","directDb","lateDb","freeze","Clear tail","trim","wet","mute","silence","help-trim","help-wet"}){
            auto* c=findControl<Component>(*panel,id);
            CHECK(c && c->isVisible() && c->getParentComponent()==panel.get() && c->getWidth()>0 && panel->getLocalBounds().contains(c->getBounds()));
        }
        int edge=0;
        for(auto id:{"help-trim","trim","mute","help-wet","wet","silence","freeze","Clear tail"}){
            auto* c=findControl<Component>(*panel,id);
            CHECK(c->getX()>=edge);
            edge=c->getRight();
        }
        for(auto id:{"pre","buildup","low","high","diffuse","rt"}){
            auto* dial=slider(id);
            CHECK(dial->isRotary() && dial->getWidth()>60 && dial->getHeight()>60);
            CHECK(mainScroll->getLocalBounds().contains(mainScroll->getLocalArea(dial,dial->getLocalBounds())));
        }
        if(width==800) snapshot("small");
    }
    // Exercise both workspaces across the resize limits and the compact breakpoint.
    for(auto size:{Point<int>{800,650},{980,780},{800,740},{1440,1100}}){
        panel->setSize(size.x,size.y);
        auto before=state();
        auto* main=slider("rt")->findParentComponentOfClass<Viewport>();
        auto* axis=button("Show height");
        auto checkTab=[&](String name,String id){
            click(name);
            auto* control=slider(id);
            auto area=main->getLocalArea(control,control->getLocalBounds());
            return main->getLocalBounds().contains(area) && control->getParentComponent()->isVisible()
                   && (name=="Materials" || main->getViewedComponent()->getHeight()<=main->getHeight())
                   && axis->isVisible()==(name=="Position" || name=="Room")
                   && button("Reset Space")->isVisible()==(name=="Space")
                   && button("Reset Evolution")->isVisible()==(name=="Evolution");
        };
        click("Acoustic");
        CHECK(checkTab("Room","heightM") && checkTab("Materials","frontWall"));
        if(size.y==650)snapshot("compactMaterials");
        CHECK(checkTab("Position","lz") && checkTab("Reflections","roomMemory"));
        click("Creative");
        CHECK(checkTab("Texture","speed") && checkTab("Tone","lower"));
        if(size.y==650)snapshot("compactTone");
        CHECK(checkTab("Space","pitch"));
        if(size.y==650)snapshot("compactSpace");
        CHECK(checkTab("Evolution","focusTone"));
        CHECK(slider("expansion")->getParentComponent()->getX()<slider("sway")->getParentComponent()->getX());
        CHECK(slider("sway")->getParentComponent()->getX()<slider("upperTime")->getParentComponent()->getX());
        if(size.y==650){
            snapshot("compactEvolution");
            set("sway",90);snapshot("compactSway");set("sway",0);
        }
        CHECK(checkTab("Decay","pre"));
        CHECK(before==state());
    }
    click("Find a control");
    auto* search=findControl<TextEditor>(*panel,"Search");
    search->setText("Pitch drift",false);search->onTextChange();
    CHECK(button("find-modulation")->isVisible() && !button("find-pre")->isVisible());
    click("find-modulation");
    CHECK(button("Texture")->getToggleState());
    click("Decay");
    auto legacy=ValueTree::fromXml(*AudioProcessor::getXmlFromBinary(original.getData(),int(original.getSize())));
    for(auto id:{"reference","travel","modes"})
        legacy.removeChild(legacy.getChildWithProperty("id",id),nullptr);
    legacy.appendChild(ValueTree("PARAM",{{"id","envelopment"},{"value",100.f}}),nullptr);
    legacy.setProperty("schema",10,nullptr);
    legacy.getChildWithProperty("id","expansion").setProperty("value",.8f,nullptr);
    legacy.getChildWithProperty("id","roomMode").setProperty("value",2.f,nullptr);
    legacy.removeChild(legacy.getChildWithProperty("id","directMute"),nullptr);
    auto wetNode=legacy.getChildWithProperty("id","directDb");
    wetNode.setProperty("id","roomWet",nullptr);
    wetNode.setProperty("value",50.f,nullptr);
    MemoryBlock old;
    AudioProcessor::copyXmlToBinary(*legacy.createXml(),old);
    recall(old);
    CHECK(std::abs(slider("expansion")->getValue()-50)<.01);
    CHECK(!button("travel")->getToggleState() && slider("modes")->getValue()==50);
    CHECK(std::abs(slider("reference")->getValue()-1)<.001);
    CHECK(combo("roomMode")->getSelectedItemIndex()==1 && !button("directMute")->getToggleState());
    CHECK(std::abs(slider("directDb")->getValue()+6.02)<.01 && std::abs(slider("wet")->getValue()+18.02)<.01);
    // Check continuity across workspace changes with a real running tail.
    // Start both sides with identical initialization and host histories.
    panel.reset();
    processor->releaseResources();
    processor.reset(createPluginFilter());
    processor->setRateAndBufferSizeDetails(48000,128);
    processor->prepareToPlay(48000,128);
    panel.reset(processor->createEditor());
    std::unique_ptr<AudioProcessor> ref(createPluginFilter());
    ref->setRateAndBufferSizeDetails(48000,128);
    ref->prepareToPlay(48000,128);
    CHECK(original==state());
    AudioBuffer<float> x(36,128),y(36,128);
    MidiBuffer midi;
    AutomationWatch watch;
    for(auto* p:processor->getParameters()) p->addListener(&watch);
    float peak=0;
    for(int k=0;k<90;k++){
        if(k==12) click("Creative");
        if(k==23) click("Acoustic");
        if(k==26) click("Creative");
        if(k==30) click("Evolution");
        if(k==31 || k==32) click("Evolution view");
        if(k==33) click("Space");
        if(k==34) click("Evolution");
        if(k==35) click("Copy");
        if(k==36) click("B");
        if(k==40) click("help-trim");
        if(k==42) click("help-wet");
        if(k==46) click("Output");
        if(k==48) click("Close");
        x.clear();y.clear();
        if(k==0){x.setSample(0,0,1);y.setSample(0,0,1);}
        processor->processBlock(x,midi);ref->processBlock(y,midi);
        for(int ch=0;ch<36;ch++) if(!std::equal(x.getReadPointer(ch),x.getReadPointer(ch)+128,y.getReadPointer(ch))) {
            std::cerr<<"Tail mismatch at block "<<k<<" channel "<<ch<<" peaks "<<x.getMagnitude(ch,0,128)<<" vs "<<y.getMagnitude(ch,0,128)<<std::endl;
            return 1;
        }
        peak=jmax(peak,x.getMagnitude(0,128));
    }
    for(auto* p:processor->getParameters()) p->removeListener(&watch);
    CHECK(peak>0 && state()==original);
    CHECK(watch.writes==0 && watch.starts==0 && watch.ends==0);
    auto impulse=[&]{
        processor->reset();
        AudioBuffer<float> result(16,8192);
        for(int i=0;i<8192;i+=128){
            x.clear(); if(i==0) x.setSample(0,0,1);
            processor->processBlock(x,midi);
            for(int ch=0;ch<16;ch++) result.copyFrom(ch,i,x,ch,0,128);
        }
        return result;
    };
    auto base=impulse();
    CHECK(base.getMagnitude(0,1)==0);
    set("directDb",0);
    CHECK(summary()->getText().startsWith("Direct + late"));
    auto mixed=impulse();
    {
        auto* meter=findControl<Component>(*panel,"Peak meters");
        CHECK(meter && meter->getWidth()>=300);
        auto countColour=[&](Colour colour){
            auto image=meter->createComponentSnapshot(meter->getLocalBounds());
            int count=0;
            for(int i=0;i<image.getWidth();i++) for(int j=0;j<image.getHeight();j++)
                if(image.getPixelAt(i,j)==colour) ++count;
            return count;
        };
        // The JUCE timer thread schedules callbacks asynchronously, even in this headless test.
        for(int i=0;i<50 && countColour(Colour(0xffbb382c))==0;i++){
            Thread::sleep(20);
            Timer::callPendingTimersSynchronously();
        }
        CHECK(countColour(Colour(0xffffb35e))>500 && countColour(Colour(0xffbb382c))>10);
        snapshot("overload");
        for(int i=0;i<5;i++){
            Thread::sleep(30);
            Timer::callPendingTimersSynchronously();
        }
        CHECK(countColour(Colour(0xffbb382c))>10);
        auto before=state();
        meter->mouseDown(pointerEvent(meter,{10,10}));
        CHECK(countColour(Colour(0xffbb382c))==0 && state()==before);
        // A quieter input with a different output level should light both meters independently.
        click("Acoustic");click("Decay");set("directDb",-9);set("pre",35);
        panel.reset();panel.reset(processor->createEditor());
        meter=findControl<Component>(*panel,"Peak meters");
        processor->reset();x.clear();x.setSample(0,0,.62f);
        processor->processBlock(x,midi);
        for(int i=0;i<50 && countColour(Colour(0xffffb35e))==0;i++){
            Thread::sleep(20);
            Timer::callPendingTimersSynchronously();
        }
        CHECK(countColour(Colour(0xffffb35e))>500 && countColour(Colour(0xffbb382c))==0);
        click("help-pre");snapshot("meters");
        set("directDb",0);set("pre",0);
    }
    click("directSolo");
    auto dry=impulse();
    CHECK(dry.getSample(0,0)==1 && dry.getSample(1,0)==0 && dry.getSample(2,0)==0);
    CHECK(std::abs(dry.getSample(3,0)-1)<1.e-6f && dry.getMagnitude(1,8191)==0);
    for(int c=0;c<16;c++) for(int i=0;i<8192;i++)
        CHECK(std::abs(mixed.getSample(c,i)-dry.getSample(c,i)-base.getSample(c,i))<1.e-6f);
    click("directSolo");click("lateSolo");
    CHECK(impulse().getMagnitude(0,1)==0);
    click("lateSolo");click("directMute");CHECK(impulse().getMagnitude(0,1)==0);
    click("directMute");click("silence");
    click("Creative");click("Decay");set("pre",150);click("Space");set("yaw",90);click("freeze");
    // Direct sound bypasses wet mute, freeze, pre-delay and spatial shaping.
    select("source",1);CHECK(std::abs(impulse().getSample(0,0)-.5f)<1.e-6f);
    select("source",2);
    auto left=impulse();
    CHECK(std::abs(left.getSample(0,0)-.70710678f)<1.e-6f && std::abs(left.getSample(1,0)-.35355339f)<1.e-6f);
    select("source",3);
    for(int normalization:{0,1}){
        click("Output");select("norm",normalization);click("Close");
        for(int order=1;order<=5;order++){
            click("Output");select("order",order-1);click("Close");
            processor->reset();
            for(int c=0;c<36;c++) for(int i=0;i<128;i++) x.setSample(c,i,(c-i)*.003f);
            processor->processBlock(x,midi);
            for(int c=0;c<36;c++) for(int i=0;i<128;i++)
                CHECK(x.getSample(c,i)==(c<(order+1)*(order+1)?(c-i)*.003f:0.f));
        }
    }
    click("Output");select("norm",0);select("order",2);click("Close");
    select("source",0);click("freeze");set("yaw",0);click("Decay");set("pre",0);click("mute");
    CHECK(impulse().getMagnitude(0,8192)==0);
    click("mute");click("silence");
    click("directSolo");set("directDb",-60);
    CHECK(!button("directSolo")->getToggleState() && summary()->getText().startsWith("Late only"));
    set("lateDb",-6);
    auto quiet=impulse();
    CHECK(std::abs(quiet.getMagnitude(0,8192)/base.getMagnitude(0,8192)-.501187)<.0001);
    click("lateMute");CHECK(impulse().getMagnitude(0,8192)==0);
    click("lateMute");select("roomMode",1);set("directDb",-9);set("earlyDb",-8);
    auto all=impulse();
    click("directSolo");auto direct=impulse();
    click("earlySolo");auto pair=impulse();
    click("directSolo");auto early=impulse();
    click("lateSolo");click("earlySolo");auto late=impulse();
    CHECK(direct.getMagnitude(0,1)>0 && direct.getMagnitude(1,8191)==0);
    CHECK(early.getMagnitude(0,8192)>0 && late.getMagnitude(0,8192)>0);
    for(int i=0;i<8192;i++) for(int ch=0;ch<16;ch++){
        float sum=direct.getSample(ch,i)+early.getSample(ch,i);
        CHECK(std::abs(pair.getSample(ch,i)-sum)<1.e-6f);
        CHECK(std::abs(all.getSample(ch,i)-sum-late.getSample(ch,i))<1.e-6f);
    }
    click("Clear solos");click("silence");snapshot("mutedReverb");
    CHECK(impulse().getMagnitude(1,8191)==0 && impulse().getMagnitude(0,1)>0);
    click("silence");
    set("wet",0);
    auto unityMix=impulse();
    const float boost=Decibels::decibelsToGain(24.f);
    set("trim",24);
    auto loudInput=impulse();
    CHECK(std::abs(loudInput.getSample(0,0)/unityMix.getSample(0,0)-boost)<.001f);
    set("trim",0);set("wet",24);
    auto loudReverb=impulse();
    CHECK(loudReverb.getSample(0,0)==unityMix.getSample(0,0));
    CHECK(std::abs(loudReverb.getMagnitude(1,8191)/unityMix.getMagnitude(1,8191)-boost)<.001f);
    set("trim",24);snapshot("mixMax");
    auto boosted=state();
    set("trim",0);set("wet",-12);
    recall(boosted);
    CHECK(slider("trim")->getValue()==24 && slider("wet")->getValue()==24);
    set("trim",0);set("wet",-12);
    const auto floorText=String::fromUTF8("−∞ dB");
    auto floor=[&](String id){
        set(id,-60);
        auto* control=slider(id);
        return control->getTextFromValue(control->getValue())==floorText
            && control->getValueFromText(floorText)==-60;
    };
    CHECK(floor("trim"));
    CHECK(impulse().getMagnitude(0,8192)==0);
    set("trim",-59.99);CHECK(impulse().getMagnitude(0,8192)>0);
    set("trim",0);
    CHECK(floor("wet"));
    auto onlyDirect=impulse();
    CHECK(onlyDirect.getSample(0,0)==direct.getSample(0,0) && onlyDirect.getMagnitude(1,8191)==0);
    CHECK(summary()->getText().startsWith("Direct only"));
    set("wet",-12);
    CHECK(floor("directDb"));
    click("earlySolo");
    CHECK(floor("earlyDb") && !button("earlySolo")->isEnabled() && !button("earlySolo")->getToggleState());
    auto onlyLate=impulse();
    for(int c=0;c<16;c++) for(int i=0;i<8192;i++)
        CHECK(onlyLate.getSample(c,i)==late.getSample(c,i));
    click("lateSolo");
    CHECK(floor("lateDb") && !button("lateSolo")->isEnabled() && !button("lateSolo")->getToggleState());
    CHECK(impulse().getMagnitude(0,8192)==0 && summary()->getText().startsWith("All silent"));
    CHECK(floor("trim") && floor("wet"));snapshot("gainFloors");
    click("Find a control");
    for(auto id:{"trim","wet","directDb","earlyDb","lateDb"})
        CHECK(button("find-"+String(id))->getButtonText().contains(floorText));
    click("Close");
    click("Creative");click("Tone");click("colour");set("upper",-12);
    CHECK(slider("upper")->getTextFromValue(slider("upper")->getValue())=="-12 dB");
    recall(original);
    panel->setSize(800,650);
    set("trim",-4);set("wet",-8);select("source",1);
    click("Output");select("order",3);select("norm",1);click("Close");
    set("directDb",-9);click("directSolo");click("freeze");
    click("Creative");click("Space");set("bias",65);
    auto beforeSound=state();
    click("Presets");click("Living Room");
    CHECK(button("Living Room")->getToggleState() && !button("freeze")->getToggleState());
    CHECK(!button("directSolo")->getToggleState() && slider("directDb")->getValue()==-60);
    CHECK(slider("bias")->getValue()==0 && combo("tailModel")->getSelectedItemIndex()==1);
    CHECK(combo("source")->getSelectedItemIndex()==1 && slider("trim")->getValue()==-4 && slider("wet")->getValue()==-8);
    CHECK(combo("order")->getSelectedItemIndex()==3 && combo("norm")->getSelectedItemIndex()==1);
    click("Preset undo");CHECK(beforeSound==state() && button("directSolo")->getToggleState());
    auto* list=button("Distant Voices")->findParentComponentOfClass<Viewport>();
    CHECK(list && list->getViewedComponent()->getHeight()>list->getHeight());
    click("Distant Voices");
    CHECK(panel->keyPressed(KeyPress(KeyPress::downKey)) && button("Drum Ambience")->getToggleState());
    CHECK(list->getViewArea().contains(button("Drum Ambience")->getBounds()));
    click("Piano Hall");click("Close");click("Presets");
    CHECK(list->getViewArea().contains(button("Piano Hall")->getBounds()));
    select("Preset model",2);CHECK(!button("Vocal Plate")->isVisible() && button("Living Room")->isVisible());
    select("Preset model",1);CHECK(!button("Living Room")->isVisible() && button("Vocal Plate")->isVisible());
    CHECK(list->getViewPositionY()==0);
    select("Preset model",0);click("Vocal Plate");snapshot("presetPhysical");
    CHECK(panel->keyPressed(KeyPress(KeyPress::downKey)) && button("Wood Chamber")->getToggleState());
    click("Close");click("Copy");click("B");click("Presets");click("Experimental");click("Moving Corridor");
    CHECK(list->getViewPositionY()==0 && !button("Living Room")->isVisible());snapshot("presetExperimental");click("Close");
    CHECK(button("Presets")->getButtonText()=="Moving Corridor");snapshot("presetActive");click("A");
    CHECK(combo("tailModel")->getSelectedItemIndex()==1 && slider("sway")->getValue()==0);
    click("B");CHECK(combo("tailModel")->getSelectedItemIndex()==0 && slider("sway")->getValue()==110);
    for(int input:{2,3}){
        select("source",input);click("Presets");click("Experimental");select("Preset model",2);
        CHECK(!button("Moving Corridor")->isEnabled() && !button("Side to Side")->isVisible());
        select("Preset model",1);CHECK(!button("Moving Corridor")->isVisible());
        click("Side to Side");CHECK(combo("source")->getSelectedItemIndex()==input);
        select("Preset model",0);CHECK(!button("Moving Corridor")->getToggleState());
        snapshot("presetSpatial");click("Close");
    }
    click("mute");click("silence");click("Presets");
    const auto beforeFull=state();
    select("Preset recall",1);
    click("Inverted Tower");snapshot("presetFull");
    CHECK(combo("source")->getSelectedItemIndex()==0 && combo("roomMode")->getSelectedItemIndex()==1);
    CHECK(combo("order")->getSelectedItemIndex()==2 && combo("norm")->getSelectedItemIndex()==0);
    CHECK(slider("trim")->getValue()==0 && slider("wet")->getValue()==-12);
    CHECK(!button("mute")->getToggleState() && !button("silence")->getToggleState());
    click("Preset undo");CHECK(beforeFull==state());
    click("Close");click("Presets");CHECK(combo("Preset recall")->getSelectedItemIndex()==0);
    recall(original);
    click("Presets");
    static_assert(std::size(ui::presetCategories)==2 && std::size(ui::physicalSounds)==24 && std::size(ui::experimentalSounds)==12);
    for(auto& group:ui::presetCategories) for(auto& sound:group.sounds){
        if(&sound==group.sounds.data()) click(group.name);
        click(sound.name);
        CHECK(button(sound.name)->getToggleState());
        CHECK(combo("roomMode")->getSelectedItemIndex()==int(sound.hasRoom()));
        CHECK(combo("tailModel")->getSelectedItemIndex()==int(sound.physical()));
        if(!sound.physical()) CHECK(std::abs(slider("rt")->getValue()*(button("long")->getToggleState()?4:1)-sound.seconds)<.01);
        processor->reset();
        double energy=0;
        for(int block=0;block<375;++block){
            x.clear();
            if(block==0) x.setSample(0,0,1.f);
            processor->processBlock(x,midi);
            if(block==0) CHECK(x.getMagnitude(0,1)==0);
            for(int ch=0;ch<16;ch++){
                float rms=x.getRMSLevel(ch,0,128);
                energy+=128.*rms*rms;
            }
        }
        if(argc>1) std::cout<<sound.name<<"  "<<sound.time()<<" s  "<<10*std::log10(energy)<<" dB"<<std::endl;
        CHECK(std::isfinite(energy) && energy>1.e-8);
    }
    click("Close");
    std::cout<<"Workspace navigation, automation, component isolation, recall and continuity passed\n";
}
