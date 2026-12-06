#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <complex>
#include <iostream>
#include <stdexcept>
using namespace juce;

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    ScopedJuceInitialiser_GUI gui;
    VST3PluginFormat format;
    OwnedArray<PluginDescription> descriptions;
    format.findAllTypesForFile(descriptions, argv[1]);
    if(descriptions.size()!=1) return 3;
    String error; auto p=format.createInstanceFromDescription(*descriptions[0],48000,128,error);
    if(!p){std::cerr<<error;return 4;}
    std::cout<<descriptions[0]->name<<std::endl;
    p->setPlayConfigDetails(2,2,48000,128); p->prepareToPlay(48000,128);
    bool ref=descriptions[0]->name=="Pro-Q 4";
    auto knob=[&](String name,String value) {
        for(auto* q:p->getParameters()) if(q->getName(100)==name) {
            q->setValueNotifyingHost(q->getValueForText(value));return;
        }
        throw std::runtime_error(name.toStdString());
    };
    if(ref)knob("Band 1 Used","Used");else knob("Band 1 Enabled","On");
    knob("Band 1 Frequency","937.5");knob("Band 1 Q","1");knob("Band 1 Gain","-6");
    knob("Band 1 Threshold","-20");
    if(ref){knob("Band 1 Dynamics Auto","Dynamics Auto");knob("Band 1 Spectral Tilt","On");}
    else{knob("Band 1 Auto Threshold","On");knob("Band 1 Spectral Density","50");knob("Band 1 Spectral Tilt","On");}
    std::cout<<"mode,tone1_level_db,tone1_gain_db,tone2_gain_db,latency_samples\n";
    for(int mode=0;mode<3;++mode){
        knob("Band 1 Dynamic Range",mode?"-2":"0");
        if(ref) knob("Band 1 Spectral Enabled",mode==2?"Enabled":"Disabled");
        else knob("Band 1 Detection",mode==2?"Spectral":"Split");
        for(float level:{-36.f,-12.f,-3.f}){
            double a=std::pow(10.,level/20.),b=.008;
            std::complex<double> y1{},y2{};
            AudioBuffer<float> audio(2,128);MidiBuffer midi;
            for(int block=0;block<1024;++block){
                for(int i=0;i<128;++i){double ph=MathConstants<double>::twoPi*(128*block+i)/1024.;
                    float x=float(a*std::cos(20*ph)+b*std::cos(30*ph));for(int ch=0;ch<2;++ch)audio.setSample(ch,i,x);}
                p->processBlock(audio,midi);
                if(block>=768)for(int i=0;i<128;++i){double ph=-MathConstants<double>::twoPi*(128*block+i)/1024.;
                    double y=audio.getSample(0,i);y1+=y*std::polar(1.,20*ph);y2+=y*std::polar(1.,30*ph);}
            }
            std::cout<<mode<<","<<level<<","<<20*std::log10(std::abs(y1)/(16384*a))<<","<<20*std::log10(std::abs(y2)/(16384*b))<<","<<p->getLatencySamples()<<std::endl;
        }
    }
}
