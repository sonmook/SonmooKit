#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <complex>
#include <iostream>
#include <stdexcept>
using namespace juce;

int main(int argc, char** argv)
{
    if (argc != 4) return 2;
    ScopedJuceInitialiser_GUI gui;
    VST3PluginFormat format;
    OwnedArray<PluginDescription> descriptions;
    format.findAllTypesForFile(descriptions, argv[1]);
    if(descriptions.size()!=1) return 3;
    double sr=std::stod(argv[2]), fc=std::stod(argv[3]);String error; auto p=format.createInstanceFromDescription(*descriptions[0],sr,128,error);
    if(!p){std::cerr<<error;return 4;}
    std::cout<<descriptions[0]->name<<std::endl;
    p->setPlayConfigDetails(2,2,sr,128); p->prepareToPlay(sr,128);
    bool ref=descriptions[0]->name=="Pro-Q 4";
    auto knob=[&](String name,String value) {
        for(auto* q:p->getParameters()) if(q->getName(100)==name) {
            q->setValueNotifyingHost(value=="Brickwall"?1.f:q->getValueForText(value));return;
        }
        throw std::runtime_error(name.toStdString());
    };
    if(ref) knob("Band 1 Used","Used"); else { knob("Band 1 Enabled","On");knob("Engine","Live"); }
    knob("Band 1 Frequency",String(fc));knob("Band 1 Q","1");knob("Band 1 Gain","6");
    for(auto shape:{"Low Cut","High Cut"})for(auto slope:{"6","12","24","48","96","Brickwall"})for(auto q:{"1","2"}) {
    knob("Band 1 Shape",shape);knob("Band 1 Slope",slope);knob("Band 1 Q",q);
    for(auto* par:p->getParameters())if(par->getName(100)=="Band 1 Slope")std::cout<<shape<<" "<<slope<<" "<<par->getCurrentValueAsText()<<" Q"<<q;
    for(double hz:{fc*.5,fc*.8,fc,fc*1.25,std::min(fc*2.,sr*.46)}){
        AudioBuffer<float> audio(2,128);MidiBuffer midi;double input=0,output=0;
        for(int block=0;block<int(sr/64);++block){
            for(int i=0;i<128;++i){
                float x=float(.1*std::sin(MathConstants<double>::twoPi*hz*(block*128+i)/sr));
                audio.setSample(0,i,x);audio.setSample(1,i,x);
                if(block>=int(sr/128))input+=double(x)*x;
            }
            p->processBlock(audio,midi);
            if(block>=int(sr/128))for(int i=0;i<128;++i){auto y=audio.getSample(0,i);output+=double(y)*y;}
        }
        std::cout<<" "<<10*std::log10(output/input); }std::cout<<std::endl;
    }
}