#include <iostream>
#define NOMINMAX
#include <windows.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(int argc, char** argv)
{

    juce::ScopedJuceInitialiser_GUI app;
    std::unique_ptr<juce::AudioProcessor> processor(createPluginFilter());
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditorIfNeeded());
    if (!editor) return 3;
    auto set = [&] (const char* name, float value)
    {
        for (auto* raw : processor->getParameters())
        {
            if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*>(raw))
                if (parameter->getParameterID() == name)
                    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
        }
    };
    using namespace juce;
    auto count=[&]{
        int n=0;
        for(auto* p:processor->getParameters()) if(p->getName(100).endsWith(" Enabled") && !p->getName(100).endsWith("Dynamics Enabled") && p->getValue()>.5f) ++n;
        return n;
    };
    auto event=[&](float x,float y,int flags){
        Point<float> point{x,y}; auto t=Time::getCurrentTime();
        return MouseEvent(Desktop::getInstance().getMainMouseSource(),point,ModifierKeys(flags),0,0,0,0,0,editor.get(),editor.get(),t,point,t,1,false);
    };
    auto button=[&](String label)->TextButton*{
        for(auto* c:editor->getChildren()) if(auto* b=dynamic_cast<TextButton*>(c)) if(b->getButtonText()==label)return b;
        return nullptr;
    };
    auto get=[&](String key) {
        for(auto* raw:processor->getParameters())
            if(auto* p=dynamic_cast<RangedAudioParameter*>(raw);p && p->getParameterID()==key)return p->convertFrom0to1(p->getValue());
        return -9999.f;
    };
    auto choose=[&](int id){
        editor->mouseDown(event(320,175,ModifierKeys::rightButtonModifier));
        auto* modal=Component::getCurrentlyModalComponent();
        if(!modal) throw std::runtime_error("Band menu missing");
        modal->exitModalState(id);
        for(int j=0;j<20;++j){ MSG msg; while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);} Thread::sleep(2); }
    };
    editor->addToDesktop(ComponentPeer::windowIsTemporary);editor->setVisible(true);
    processor->prepareToPlay(48000,512);
    auto measure=[&](double hz) {
        AudioBuffer<float> b(2,512);MidiBuffer midi;double energy=0;
        for(int j=0;j<48;++j){ for(int n=0;n<512;++n){
            float x=float(.2*sin(MathConstants<double>::twoPi*hz*(j*512+n)/48000));
            b.setSample(0,n,x);b.setSample(1,n,x);
        }processor->processBlock(b,midi);if(j>=24)for(int n=0;n<512;++n)energy+=std::pow(b.getSample(0,n),2);}
        return std::sqrt(energy/(24*512));
    };
    // Navigate from a node across the gap, press headphones and check the actual audio.
    set("band1_enabled",1);set("band1_freq",1000);set("band1_q",1);
    set("band2_enabled",1);set("band2_freq",6000);
    const int x=int(30+934*std::log(1000./16)/std::log(21000./16));
    auto move=[&](int mx,int my){editor->mouseMove(event(float(mx),float(my),0));};
    auto approach=[&]{
        move(x,254);move(x+5,247);move(x+20,239);move(x+56,184);
    };
    auto clickCard=[&](int cx,int cy){
        editor->mouseDown(event(float(cx),float(cy),ModifierKeys::leftButtonModifier));
        editor->mouseUp(event(float(cx),float(cy),0));
    };
    approach();clickCard(x-85,182);
    if(get("band1_bypass")!=1 || count()!=2)return 80;
    clickCard(x-85,182);if(get("band1_bypass")!=0)return 81;
    approach();clickCard(x-40,182);
    TextEditor* field=nullptr;
    for(auto* child:editor->getChildren())if(auto* t=dynamic_cast<TextEditor*>(child);t && t->isVisible())field=t;
    if(!field)return 82;
    // Moving the band from host automation must keep the editing field inside its card.
    auto before=editor->createComponentSnapshot(editor->getLocalBounds());
    auto fieldBox=field->getBounds();
    Point<int> cardPixel{fieldBox.getX()-1,fieldBox.getCentreY()};
    set("band1_freq",5641.2f);move(x+230,254);
    Timer::callPendingTimersSynchronously();
    auto during=editor->createComponentSnapshot(editor->getLocalBounds());
    if(!field->isVisible() || field->getBounds()!=fieldBox ||
       before.getPixelAt(cardPixel.x,cardPixel.y)!=during.getPixelAt(cardPixel.x,cardPixel.y))return 87;
    field->setText("1100,5");field->onReturnKey();
    if(field->isVisible())return 88;
    if(std::abs(get("band1_freq")-1100.5f)>.06f)return 83;
    set("band1_freq",1000);
    approach();clickCard(x-75,226);clickCard(x-96+28*4+12,246);
    if(get("band1_shape")!=4)return 84;
    std::cout<<"Card bypass, numeric entry and filter strip PASS"<<std::endl;
    for(int shape:{0,3,4}){
        set("band1_shape",shape);
        approach();editor->mouseDown(event(float(x+56),184,ModifierKeys::leftButtonModifier));
        const double low=measure(200),mid=measure(1000),high=measure(5000);
        editor->mouseUp(event(12,450,0));const double normal=measure(5000);
        if(shape==0 && (mid<.12 || high>.025))return 50;
        if(shape==3 && (high<.12 || low>.025))return 51;
        if(shape==4 && (low<.12 || high>.025))return 52;
        if(shape==0 && normal<.12)return 53;
    }
    approach();move(x+81,184);editor->mouseDown(event(float(x+81),184,ModifierKeys::leftButtonModifier));
    editor->mouseUp(event(float(x+81),184,0));
    if(get("band1_enabled")!=0 || get("band2_enabled")!=1 || get("band2_freq")!=6000)return 54;
    set("band2_enabled",0);
    std::cout<<"Card headphones, release, Low/High Cut and delete PASS"<<std::endl;    editor->mouseDoubleClick(event(42,254,0));
    if(get("band1_shape")!=4 || get("band1_slope")!=12)return 30;
    MouseWheelDetails wheel{};wheel.deltaY=.2f;
    editor->mouseWheelMove(event(42,254,0),wheel);
    if(get("band1_slope")!=18)return 31;
    editor->mouseWheelMove(event(42,254,ModifierKeys::shiftModifier),wheel);
    if(get("band1_slope")<=18 || get("band1_slope")>=24)return 32;
    editor->mouseDoubleClick(event(952,254,0));
    if(get("band2_shape")!=3)return 33;
    Slider* freq=nullptr;
    for (auto* c:editor->getChildren()) if(auto* s=dynamic_cast<Slider*>(c);s && s->getTitle()=="Frequency")freq=s;
    if (!freq) return 40;
    auto fixed=freq->getBounds();
    for(auto hz:{16.,32.,1000.,12000.,21000.}){
        freq->setValue(hz,sendNotificationSync);
        Timer::callPendingTimersSynchronously();
        if(std::abs(get("band2_freq")-hz)>.2 || freq->getBounds()!=fixed || fixed.getY()<440) return 41;
    }
    if(freq->getValueFromText("2,4 kHz")!=2400. || freq->getValueFromText("abc")!=freq->getValue()) return 42;
    for(auto* c:freq->getChildren())if(auto* label=dynamic_cast<Label*>(c)) {
        label->showEditor();auto* field=label->getCurrentTextEditor();if(!field)return 43;
        field->setText("3.2 kHz");label->hideEditor(false);
        if(std::abs(get("band2_freq")-3200.)>.2)return 44;
    }
    for(auto db:{-18,18}){
        set("band2_shape",0);set("band2_gain",db);Timer::callPendingTimersSynchronously();
        if(freq->getBounds()!=fixed) return 45;
    }
    std::cout<<"FREQ, typed kHz and panel bounds PASS"<<std::endl;
    set("band1_enabled",0);set("band2_enabled",0);
    auto* picker=button("Band 2"); if (!picker) return 34;
    for(int n=0;n<48;++n){
        picker->onClick();auto* slot=button(String(1+n%24));
        if(!slot || !slot->isVisible())return 20;
        slot->onClick();if(slot->isVisible())return 21;
        measure(1000);
    }
    picker->onClick();button("1")->onClick();
    set("band1_shape",0);set("band1_enabled",1);set("band1_freq",1000);set("band1_q",4);set("band1_source",1);
    Timer::callPendingTimersSynchronously();
    auto* listen=button("Solo band");listen->setToggleState(true,dontSendNotification);listen->onClick();
    double centre=measure(1000),off=measure(4000);
    std::cout<<"Solo 1k / 4k "<<centre<<" / "<<off<<std::endl;
    if(centre<.12 || off>centre*.12)return 22;
    listen->setToggleState(false,dontSendNotification);listen->onClick();set("band1_enabled",0);
    editor->mouseDoubleClick(event(320,175,0)); if(count()!=1)return 10;
    auto checkGainRange=[&]{
        auto slider=[&](String title)->Slider*{
            for(auto* child:editor->getChildren())if(auto* s=dynamic_cast<Slider*>(child);s && s->getTitle()==title)return s;
            return nullptr;
        };
        auto* gain=slider("Gain");auto* range=slider("Range");auto* ring=slider("Dynamic range ring");
        if(!gain || !range || !ring || !range->isShowing() || !ring->isShowing())return false;
        auto centre=ring->getBounds().getCentre();
        if(editor->getComponentAt(centre)!=gain || editor->getComponentAt(centre.translated(0,3-ring->getHeight()/2))!=ring)return false;
        const float initialGain=get("band1_gain"),initialRange=get("band1_range");
        ring->setValue(-6,sendNotificationSync);
        if(get("band1_range")!=-6 || get("band1_gain")!=initialGain)return false;
        gain->setValue(0,sendNotificationSync);
        range->setValue(-4,sendNotificationSync);
        if(get("band1_range")!=-4 || get("band1_gain")!=0)return false;
        const float fixedHz=get("band1_freq");
        const float x=30+934*std::log(fixedHz/16.f)/std::log(21000.f/16.f);
        const float y=254+4*372.f/36;
        editor->mouseDown(event(x,y,ModifierKeys::leftButtonModifier));
        editor->mouseDrag(event(x+75,y-8*372.f/36,ModifierKeys::leftButtonModifier));
        editor->mouseUp(event(x+75,y-8*372.f/36,0));
        if(get("band1_range")!=4 || get("band1_freq")!=fixedHz || get("band1_gain")!=0)return false;
        gain->setValue(initialGain,sendNotificationSync);range->setValue(initialRange,sendNotificationSync);return true;
    };
    choose(13);choose(14);
    if(count()!=2 || get("band2_freq")!=get("band1_freq"))return 85;
    set("band2_enabled",0);
    choose(15);
    if(get("band1_channel")!=3 || get("band2_channel")!=4)return 86;
    set("band2_enabled",0);set("band1_channel",0);
    choose(1); if(get("band1_range")!=2 || get("band1_threshold")!=-20)return 16;
    if(!checkGainRange())return 70;
    set("engine",1);choose(2); if(get("engine")!=2 || get("band1_detect")!=2 || get("band1_range")!=2)return 17;
    if(!checkGainRange())return 71;
    measure(1000);if(processor->getLatencySamples()!=1024)return 61;
    choose(5);if(get("band1_dynOn")!=0 || get("band1_range")!=2)return 62;
    choose(5);choose(6);if(get("band1_dynOn")!=1 || get("band1_detect")!=0 || get("band1_range")!=2)return 63;
    measure(1000);if(processor->getLatencySamples()!=0)return 64;
    choose(3); if(get("band1_range")!=0 || count()!=1)return 18;
    choose(4); if(count()!=0)return 11;
    editor->mouseDown(event(180,254,ModifierKeys::shiftModifier));
    for(auto p:{Point<float>(220,211),{300,254},{410,362},{530,254}}) editor->mouseDrag(event(p.x,p.y,ModifierKeys::shiftModifier));
    editor->mouseUp(event(530,254,0)); if(count()!=2)return 12;
    editor->mouseDown(event(640,200,ModifierKeys::shiftModifier|ModifierKeys::altModifier));
    if(count()!=3 || get("band3_detect")!=2)return 19;
    button("Tools")->onClick();
    processor->prepareToPlay(48000,512);
    AudioBuffer<float> buf(2,512); MidiBuffer midi;
    for(int ref=0;ref<=1;++ref){
        button(ref?"Capture reference":"Capture source")->onClick();
        for(int b=0;b<75;++b){
            for(int i=0;i<512;++i){
                double t=MathConstants<double>::twoPi*(b*512+i)/48000.;
                float x=float(.12*sin(t*320)+(ref?.22:.05)*sin(t*2560));
                for(int c=0;c<2;++c)buf.setSample(c,i,x);
            }
            processor->processBlock(buf,midi);Thread::sleep(20);Timer::callPendingTimersSynchronously();
        }
    }
    if(!button("Apply match")->isEnabled())return 13;
    button("Apply match")->onClick(); if(count()<=2)return 14;
    return 0;
}
