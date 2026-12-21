#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "SonmooBrand.h"
#if EFFECT_KIND == 21
#include <juce_dsp/juce_dsp.h>
#endif

namespace {
using namespace juce;
using State = AudioProcessorValueTreeState;
constexpr bool verb = EFFECT_KIND == 21;
const String name = verb ? "ReverseVerb" : "ReverseDelay";
const StringArray lengths = verb ? StringArray{"1/4 bar","1/2 bar","1 bar"}
    : StringArray{"Free","1/16","1/8","1/8 dotted","1/4","1/2","1 bar"};
const StringArray motion {"Off","1/8","1/16","1/32"};
struct Dial { const char* id; const char* label; float lo,hi,initial; const char* suffix; };
constexpr Dial roomDials[]={{"size","Size",0,100,72," %"},{"tone","Tone",0,100,58," %"},
    {"width","Width",0,100,85," %"},{"depth","Depth",0,100,65," %"},{"output","Output",-36,0,-3," dB"}};
constexpr Dial echoDials[]={{"time","Time",30,4000,500," ms"},{"fade","Crossfade",0,50,6," %"},
    {"feedback","Feedback",0,85,60," %"},{"tone","Tone",0,100,85," %"},{"mix","Mix",0,100,40," %"}};
constexpr auto dials=verb?roomDials:echoDials;
State::ParameterLayout layout(){
    State::ParameterLayout result;
    result.add(std::make_unique<AudioParameterChoice>(ParameterID{"length",1},"Length",lengths,verb?1:4));
    if(verb)result.add(std::make_unique<AudioParameterChoice>(ParameterID{"motion",1},"Tremolo",motion,0));
    for(int i=0;i<5;++i){
        auto spec=dials[i];
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{spec.id,1},spec.label,
            NormalisableRange<float>(spec.lo,spec.hi,1),spec.initial));
    }
    if constexpr(verb){
        result.add(std::make_unique<AudioParameterBool>(ParameterID{"autoPre",1},"Auto Pre-Reverb",false));
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{"blend",1},"Auto Mix",0.f,100.f,38.f));
    }
    if constexpr(!verb){
        result.add(std::make_unique<AudioParameterBool>(ParameterID{"live",1},"Live Delay",false));
        result.add(std::make_unique<AudioParameterChoice>(ParameterID{"repeats",1},"Repeats",StringArray{"1","2","3","4"},3));
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{"level",1},"Output",-36.f,0.f,-3.f));
    }
    if constexpr(!verb){
        result.add(std::make_unique<AudioParameterFloat>(ParameterID{"slice",1},"Slice",NormalisableRange<float>(30,1000,1),220));
        result.add(std::make_unique<AudioParameterBool>(ParameterID{"reverse",1},"Reverse Slice",false));
    }
    return result;
}

AudioBuffer<float> buildSwell(const AudioBuffer<float>&,double,int,int,const float*);
struct Processor final : AudioProcessor, private Timer {
    State state{*this,nullptr,"ReverseSettings",layout()};
    std::atomic<float>* sliceMs=verb?nullptr:state.getRawParameterValue("slice");
    std::atomic<float>* reversed=verb?nullptr:state.getRawParameterValue("reverse");
    std::atomic<float>* liveDelay=verb?nullptr:state.getRawParameterValue("live");
    std::atomic<float>* repeats=verb?nullptr:state.getRawParameterValue("repeats");
    std::atomic<float>* level=verb?nullptr:state.getRawParameterValue("level");
    std::atomic<float>* division=state.getRawParameterValue("length");
    std::atomic<float>* tremolo=verb?state.getRawParameterValue("motion"):nullptr;
    std::atomic<float>* params[5];
    std::atomic<double> bpm{120};
    double rate=44100;
    SpinLock transfer;
    AudioBuffer<float> input,rendered;
    int used=0,play=-1;
    bool recording=false,original=false;
    int revision=0;
    AudioBuffer<float> ring;
    int head=0,position=0,window=0,available=0;
    float filtered[2]{};
    SmoothedValue<float> smooth[5];
    std::atomic<float> meter{0};
    std::atomic<float>* automatic=verb?state.getRawParameterValue("autoPre"):nullptr;
    std::atomic<float>* blend=verb?state.getRawParameterValue("blend"):nullptr;
    std::atomic<bool> active{false};
#if EFFECT_KIND == 21
    dsp::Convolution convolution{dsp::Convolution::NonUniform{512}};
    AudioBuffer<float> dry,pending;
    SpinLock impulseLock;
    CriticalSection setup;
    SmoothedValue<float> wetGain;
    int cursor=0;
    bool prepared=false;
    std::array<float,6> lastIR{};
    AudioBuffer<float> makeIR(){
        const int latency=dry.getNumSamples();
        const int span=jmin(latency,roundToInt(rate*duration()));
        std::array<float,6> key{float(span),tremolo->load(),params[0]->load(),params[1]->load(),
                                params[2]->load(),params[3]->load()};
        if(key==lastIR)return {};
        lastIR=key;
        AudioBuffer<float> impulse(2,1);
        for(int c=0;c<2;++c)impulse.setSample(c,0,1);
        float settings[]{key[2],key[3],key[4],key[5],0};
        auto tail=buildSwell(impulse,rate,span,int(key[1]),settings);
        AudioBuffer<float> ir(2,latency);
        ir.clear();
        if(tail.getNumSamples()){
            float level=jmax(tail.getRMSLevel(0,0,span),tail.getRMSLevel(1,0,span));
            float scale=.8f/jmax(.001f,level*std::sqrt(float(span)));
            for(int c=0;c<2;++c)ir.copyFrom(c,latency-span,tail.getReadPointer(c),span,scale);
        }
        return ir;
    }
    void loadIR(AudioBuffer<float>&& ir){
        convolution.loadImpulseResponse(std::move(ir),rate,dsp::Convolution::Stereo::yes,
            dsp::Convolution::Trim::no,dsp::Convolution::Normalise::no);
    }
    void processPre(AudioBuffer<float>& audio){
        {
            SpinLock::ScopedTryLockType lock(impulseLock);
            if(lock.isLocked() && pending.getNumSamples())loadIR(std::move(pending));
        }
        int start=cursor;
        int size=dry.getNumSamples();
        wetGain.setTargetValue(blend->load()*.01f*Decibels::decibelsToGain(params[4]->load()));
        float peak=0;
        for(int offset=0;offset<audio.getNumSamples();){
            int n=jmin(audio.getNumSamples()-offset,scratch.getNumSamples());
            for(int c=0;c<audio.getNumChannels();++c)scratch.copyFrom(c,0,audio,c,offset,n);
            auto block=dsp::AudioBlock<float>(audio).getSubBlock(offset,n);
            convolution.process(dsp::ProcessContextReplacing<float>(block));
            for(int j=0;j<n;++j){
                float gain=wetGain.getNextValue();
                for(int c=0;c<audio.getNumChannels();++c){
                    float wet=audio.getSample(c,offset+j)*gain;
                    audio.setSample(c,offset+j,dry.getSample(c,start)+wet);
                    dry.setSample(c,start,scratch.getSample(c,j));
                    peak=jmax(peak,std::abs(wet));
                }
                if(++start==size)start=0;
            }
            offset+=n;
        }
        cursor=start;meter.store(jmax(peak,meter.load()));
    }
    AudioBuffer<float> scratch;
#endif
    void timerCallback() override {
#if EFFECT_KIND == 21
        const ScopedLock lock(setup);
        if(!prepared)return;
        bool requested=automatic->load()>.5f;
        if(requested!=active.load()){
            suspendProcessing(true);
            {
                SpinLock::ScopedLockType guard(transfer);
                play=-1;
                if(recording){recording=false;++revision;}
            }
            reset();
            active.store(requested);
            setLatencySamples(requested?dry.getNumSamples():0);
            suspendProcessing(false);
        }
        if(!requested)return;
        auto ir=makeIR();
        if(ir.getNumSamples()){
            SpinLock::ScopedLockType guard(impulseLock);
            std::swap(pending,ir);
        }
#endif
    }
    ~Processor() override {stopTimer();}
    Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
        .withOutput("Output",AudioChannelSet::stereo(),true)){
        for(int i=0;i<5;++i)params[i]=state.getRawParameterValue(dials[i].id);
    }
    double duration() const {
        constexpr double beats[]{0,.25,.5,.75,1,2,4};
        int unit=int(division->load());
        if(!verb && !unit)return params[0]->load()*.001;
        double count=verb?(tremolo->load()>0?2.:double(1<<unit)):beats[unit];
        return count*60./bpm.load();
    }
    void prepareToPlay(double sr,int maxBlock) override {
#if EFFECT_KIND == 21
        const ScopedLock setupLock(setup);

        rate=sr;
        dry.setSize(2,roundToInt(sr*2));dry.clear();cursor=0;
        scratch.setSize(2,jmax(1,maxBlock));lastIR={};pending=AudioBuffer<float>();
        loadIR(makeIR());
        convolution.prepare({sr,uint32(jmax(1,maxBlock)),uint32(getTotalNumInputChannels())});
        wetGain.reset(sr,.02);
        wetGain.setCurrentAndTargetValue(blend->load()*.01f*Decibels::decibelsToGain(params[4]->load()));
        active.store(automatic->load()>.5f);
        setLatencySamples(active.load()?dry.getNumSamples():0);
        prepared=true;startTimerHz(10);
#endif
        SpinLock::ScopedLockType guard(transfer);
        if(input.getNumSamples()!=int(sr*8)){
            input.setSize(2,int(sr*8));used=0;recording=false;rendered.setSize(0,0);++revision;
        }
        rate=sr;play=-1;
        if(!verb){
            active.store(liveDelay->load()>.5f);
            ring.setSize(2,int(sr*24)+8);
            for(int j=0;j<5;++j){smooth[j].reset(sr,.015);smooth[j].setCurrentAndTargetValue(params[j]->load());}
            reset();
        }
    }
    void reset() override {
#if EFFECT_KIND == 21
        convolution.reset();dry.clear();cursor=0;
#endif
        if(!verb){head=position=window=available=0;filtered[0]=filtered[1]=0;}
    }
    void captureOrPlay(AudioBuffer<float>& audio){
        SpinLock::ScopedTryLockType guard(transfer);
        if(!guard.isLocked())return;
        int n=audio.getNumSamples();
        if(recording){
            int first=0;
            if(used==0){
                while(first<n && audio.getMagnitude(first,1)<.0001f)++first;
                if(first==n)return;
            }
            int amount=jmin(n-first,input.getNumSamples()-used);
            for(int c=0;c<2;++c)input.copyFrom(c,used,audio,jmin(c,audio.getNumChannels()-1),first,amount);
            used+=amount;
            if(used==input.getNumSamples()){recording=false;++revision;}
        }else if(play>=0){
            auto& source=original?input:rendered;
            int end=original?used:source.getNumSamples();
            int amount=jmin(n,end-play);
            for(int c=0;c<audio.getNumChannels();++c)audio.copyFrom(c,0,source,c,play,amount);
            play+=amount;
            if(play>=end)play=-1;
        }
    }
    void echo(AudioBuffer<float>& audio){
        const int target=roundToInt(rate*duration());
        const int capacity=ring.getNumSamples();
        for(int i=1;i<5;++i)smooth[i].setTargetValue(params[i]->load());
        float peak=0;
        for(int n=0;n<audio.getNumSamples();++n){
            if(position==0)window=target;
            const float ramp=jmax(1.f,window*smooth[1].getNextValue()*.01f);
            float gain=jmin(1.f,jmin(position,window-1-position)/ramp);
            float fb=smooth[2].getNextValue()*.01f;
            float cutoff=500*std::pow(36.f,smooth[3].getNextValue()*.01f);
            float alpha=1-std::exp(-MathConstants<float>::twoPi*cutoff/float(rate));
            float mix=smooth[4].getNextValue()*.01f;
            // Read the preceding slice backwards while writing the next one.
            int distance=2*position+1;
            int index=head-distance;
            if(index<0)index+=capacity;
            for(int c=0;c<audio.getNumChannels();++c){
                float dry=audio.getSample(c,n);
                float sample=available-position>=window && available>=distance?ring.getSample(c,index):0;
                filtered[c]+=alpha*(sample-filtered[c]);
                float wet=filtered[c]*gain;
                ring.setSample(c,head,dry+fb*wet);
                audio.setSample(c,n,dry+(wet-dry)*mix);
                peak=jmax(peak,std::abs(wet));
            }
            available=jmin(capacity,available+1);
            if(++head==capacity)head=0;
            if(++position==window)position=0;
        }
        meter.store(jmax(peak,meter.load()));
    }
    void processBlock(AudioBuffer<float>& audio,MidiBuffer&) override {
        ScopedNoDenormals guard;
        if(auto* host=getPlayHead())if(auto pos=host->getPosition())
            if(auto tempo=pos->getBpm())bpm.store(jlimit(20.,400.,*tempo));
#if EFFECT_KIND == 21
        if(active.load())processPre(audio);else captureOrPlay(audio);
#else
        const bool live=liveDelay->load()>.5f;
        if(active.exchange(live)!=live)reset();
        if(live)echo(audio);else captureOrPlay(audio);
#endif
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto in=b.getMainInputChannelSet();
        return in==b.getMainOutputChannelSet() && (in==AudioChannelSet::mono()||in==AudioChannelSet::stereo());
    }
    void getStateInformation(MemoryBlock& data) override {copyXmlToBinary(*state.copyState().createXml(),data);}
    void setStateInformation(const void* data,int size) override {
        auto xml=getXmlFromBinary(data,size);
        if(!xml || !xml->hasTagName("ReverseSettings"))return;
        auto saved=ValueTree::fromXml(*xml);
        if constexpr(!verb){
            if(!saved.getChildWithProperty("id","live").isValid()){
                ValueTree legacy("PARAM");
                legacy.setProperty("id","live",nullptr);
                legacy.setProperty("value",1.f,nullptr);
                saved.addChild(legacy,-1,nullptr);
            }
        }
        state.replaceState(saved);
    }
    const String getName() const override{return name;}
    bool acceptsMidi() const override{return false;}
    bool producesMidi() const override{return false;}
    double getTailLengthSeconds() const override{
        if(verb)return active.load()?2.:0.;
        if(liveDelay->load()<.5f)return 0.;
        return duration()*2*std::ceil(std::log(.001)/std::log(jmax(.001,params[2]->load()*.01)));
    }
    int getNumPrograms() override{return 1;}
    int getCurrentProgram() override{return 0;}
    void setCurrentProgram(int) override{}
    const String getProgramName(int) override{return {};}
    void changeProgramName(int,const String&) override{}
    void releaseResources() override{
#if EFFECT_KIND == 21
        const ScopedLock lock(setup);
        prepared=false;
#endif
    }
    bool hasEditor() const override{return true;}
    AudioProcessorEditor* createEditor() override;
};

// Render only on the editor thread. The processor keeps passing dry audio during rendering.
AudioBuffer<float> buildSwell(const AudioBuffer<float>& take,double sr,int samples,int pulse,const float* settings){
    int start=0;
    while(start<take.getNumSamples() && jmax(std::abs(take.getSample(0,start)),std::abs(take.getSample(1,start)))<.0001f)++start;
    if(start==take.getNumSamples())return {};
    // Find the last voiced region so trailing room noise cannot consume the decay.
    const bool impulse=take.getNumSamples()==1;
    const float gate=jmax(.00001f,take.getMagnitude(0,take.getNumSamples())*.018f);
    int end=take.getNumSamples();
    while(end>start && take.getMagnitude(end-1,1)<gate)--end;
    if(end==start)return {};
    const int body=impulse?0:end-start;
    AudioBuffer<float> wet(2,body+samples);
    wet.clear();
    for(int c=0;c<2;++c)wet.copyFrom(c,0,take,c,start,impulse?1:body);
    // JUCE sums the stereo input before diffusion. Recover out-of-phase captures.
    if(!impulse){
        double sum=0,energy=0;
        for(int i=0;i<body;++i){
            const float l=wet.getSample(0,i),r=wet.getSample(1,i);
            sum+=(l+r)*(l+r);energy+=l*l+r*r;
        }
        if(sum<energy*.001)wet.applyGain(1,0,body,-1.f);
    }
    Reverb room;
    Reverb::Parameters config;
    config.roomSize=.24f+.75f*settings[0]*.01f;
    config.damping=.94f-.9f*settings[1]*.01f;
    config.width=settings[2]*.01f;
    config.dryLevel=0;config.wetLevel=.45f;
    room.setParameters(config);room.setSampleRate(sr);room.reset();
    room.processStereo(wet.getWritePointer(0),wet.getWritePointer(1),body+samples);
    // Only the wet decay after the source becomes the rising clip.
    AudioBuffer<float> result(2,samples);
    for(int c=0;c<2;++c)result.copyFrom(c,0,wet,c,body,samples);
    result.reverse(0,samples);
    for(int i=0;i<samples;++i){
        float t=float(i)/samples;
        float gain=std::pow(t,.45f)*jmin(1.f,float(samples-1-i)/float(.004*sr));
        if(pulse)gain*=1-.005f*settings[3]*(1-std::cos(MathConstants<float>::twoPi*(2<<pulse)*t));
        for(int c=0;c<2;++c)result.setSample(c,i,result.getSample(c,i)*gain);
    }
    float peak=result.getMagnitude(0,samples);
    if(peak<1.e-8f)return {};
    result.applyGain(Decibels::decibelsToGain(settings[4])/peak);
    return result;
}
// Keep the first captured attack independent of later peaks and of the echo interval.
AudioBuffer<float> buildEcho(const AudioBuffer<float>& take,double sr,int length,int repeats,
                             const float* settings,int sliceMs,bool reverse){
    int start=0;
    while(start<take.getNumSamples() && take.getMagnitude(start,1)<.0001f)++start;
    if(start==take.getNumSamples())return {};
    const int slice=jmin(length,take.getNumSamples()-start,roundToInt(sr*sliceMs*.001));
    const int ramp=jmin(slice/2,roundToInt(slice*settings[1]*.01f));
    const float cutoff=500.f*std::pow(36.f,settings[3]*.01f);
    const float alpha=1.f-std::exp(-MathConstants<float>::twoPi*cutoff/float(sr));
    AudioBuffer<float> result(2,length*repeats);
    result.clear();
    for(int ch=0;ch<2;++ch){
        float filtered=0;
        const int offset=reverse?length-slice:0;
        auto* last=result.getWritePointer(ch,(repeats-1)*length+offset);
        for(int n=0;n<slice;++n){
            const int source=reverse?slice-1-n:n;
            filtered+=alpha*(take.getSample(ch,start+source)-filtered);
            const float fade=jmin(1.f,float(slice-source)/(ramp+1));
            last[n]=filtered*fade;
        }
        for(int k=1;k<repeats;++k){
            float gain=std::pow(settings[2]*.01f,float(k));
            result.copyFrom(ch,(repeats-1-k)*length+offset,last,slice,gain);
        }
    }
    const float peak=result.getMagnitude(0,result.getNumSamples());
    if(peak<1.e-9f)return {};
    result.applyGain(Decibels::decibelsToGain(settings[4])/peak);
    return result;
}

struct ExportButton final : TextButton {
    std::function<void()> drag;
    bool sent=false;
    void mouseDown(const MouseEvent& e) override {sent=false;TextButton::mouseDown(e);}
    void mouseDrag(const MouseEvent& e) override {
        if(!sent && isEnabled() && e.getDistanceFromDragStart()>5){sent=true;drag();}
    }
};

struct Panel final : AudioProcessorEditor, Timer {
    Processor& fx;
    Colour accent{verb?0xffc3adff:0xff55e2cf};
    TextButton capture{"Capture"},listen{"Play Capture"},preview{"Preview"},save{"Save WAV"};
    ExportButton exportButton;
    ComboBox length, motionBox;
    ToggleButton autoMode{"Auto Pre-Reverb"};
    Slider blendControl,sliceControl;
    ToggleButton reverseButton{"Reverse slice"};
    std::unique_ptr<State::ButtonAttachment> reverseLink;
    std::unique_ptr<State::SliderAttachment> sliceLink;
    int lastSlice=0;
    bool lastReverse=false;
    std::unique_ptr<State::ButtonAttachment> autoLink;
    std::unique_ptr<State::SliderAttachment> blendLink;
    Slider knobs[5];
    std::unique_ptr<State::SliderAttachment> links[5];
    std::unique_ptr<State::ComboBoxAttachment> lengthLink,motionLink;
    AudioBuffer<float> take,clip;
    double sr=0;
    int seen=-1,lastSamples=0,lastPulse=-1;
    float lastValues[5]{},wave[210]{};
    String status,notice;
    File exported;
    bool ready=false;
    Panel(Processor& processor):AudioProcessorEditor(processor),fx(processor){
        setSize(710,488);
        addAndMakeVisible(length);
        length.addItemList(lengths,1);length.setBounds(109,206,127,28);
        lengthLink=std::make_unique<State::ComboBoxAttachment>(fx.state,"length",length);
        if(verb){
            addAndMakeVisible(autoMode);autoMode.setBounds(22,381,166,33);
            autoLink=std::make_unique<State::ButtonAttachment>(fx.state,"autoPre",autoMode);
            addAndMakeVisible(blendControl);blendControl.setBounds(362,382,321,34);
            blendControl.setSliderStyle(Slider::LinearHorizontal);
            blendControl.setTextBoxStyle(Slider::TextBoxRight,false,73,26);
            blendControl.setTextValueSuffix(" %");
            blendLink=std::make_unique<State::SliderAttachment>(fx.state,"blend",blendControl);
            addAndMakeVisible(motionBox);motionBox.addItemList(motion,1);motionBox.setBounds(379,206,102,28);
            motionLink=std::make_unique<State::ComboBoxAttachment>(fx.state,"motion",motionBox);
        }else{
            addAndMakeVisible(reverseButton);
            reverseButton.setBounds(505,206,174,28);
            reverseLink=std::make_unique<State::ButtonAttachment>(fx.state,"reverse",reverseButton);
            autoMode.setButtonText("Live Delay");
            addAndMakeVisible(autoMode);autoMode.setBounds(22,381,165,33);
            autoLink=std::make_unique<State::ButtonAttachment>(fx.state,"live",autoMode);
            addAndMakeVisible(motionBox);motionBox.addItemList({"1","2","3","4"},1);
            motionBox.setBounds(379,206,90,28);
            motionLink=std::make_unique<State::ComboBoxAttachment>(fx.state,"repeats",motionBox);
            addAndMakeVisible(blendControl);blendControl.setBounds(362,382,321,34);
            blendControl.setTextBoxStyle(Slider::TextBoxRight,false,80,25);
            blendControl.setTextValueSuffix(" dB");
            blendLink=std::make_unique<State::SliderAttachment>(fx.state,"level",blendControl);
        }
        {
            int x=23;
            exportButton.setButtonText("Drag to DAW");
            for(TextButton* b:std::array<TextButton*,5>{&capture,&listen,&preview,&exportButton,&save}){
                addAndMakeVisible(*b);b->setBounds(x,431,126,39);x+=134;
                b->setColour(TextButton::buttonColourId,Colour(0xff302d42));
            }
            exportButton.setColour(TextButton::buttonColourId,accent);
            exportButton.setColour(TextButton::textColourOffId,Colour(0xff14101d));
            capture.onClick=[this]{
                SpinLock::ScopedLockType lock(fx.transfer);
                fx.play=-1;
                if(!fx.recording)fx.used=0;
                fx.recording=!fx.recording;++fx.revision;notice.clear();
            };
            listen.onClick=[this]{play(true);};
            preview.onClick=[this]{play(false);};
            exportButton.drag=[this]{
                if(makeFile() && !DragAndDropContainer::performExternalDragDropOfFiles({exported.getFullPathName()},false,&exportButton))
                    notice="Drag unavailable - use Save WAV";
            };
            save.onClick=[this]{if(makeFile()){notice="Saved in Music / SonmooKit";exported.revealToUser();}};
        }
        for(int i=0;i<5;++i){
            auto& knob=knobs[i];
            addAndMakeVisible(knob);knob.setTitle(dials[i].label);
            knob.setBounds(32+i*134,270,110,99);
            knob.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            knob.setTextBoxStyle(Slider::TextBoxBelow,false,98,23);
            knob.setColour(Slider::rotarySliderFillColourId,accent);
            knob.setColour(Slider::rotarySliderOutlineColourId,Colour(0xff373847));
            knob.setColour(Slider::thumbColourId,Colours::white);
            knob.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
            knob.setTextValueSuffix(dials[i].suffix);
            links[i]=std::make_unique<State::SliderAttachment>(fx.state,dials[i].id,knob);
            knob.setDoubleClickReturnValue(true,dials[i].initial);
        }
        if(!verb){
            addAndMakeVisible(sliceControl);
            sliceControl.setBounds(knobs[4].getBounds());
            sliceControl.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            sliceControl.setTextBoxStyle(Slider::TextBoxBelow,false,98,23);
            sliceControl.setTextValueSuffix(" ms");
            sliceControl.setTitle("Slice");
            knobs[4].copyAllExplicitColoursTo(sliceControl);
            sliceLink=std::make_unique<State::SliderAttachment>(fx.state,"slice",sliceControl);
            sliceControl.setDoubleClickReturnValue(true,220);
        }
        timerCallback();startTimerHz(24);
    }
    void play(bool dry){
        SpinLock::ScopedLockType lock(fx.transfer);
        if(fx.recording || !fx.used || (!dry && !fx.rendered.getNumSamples()))return;
        fx.play=fx.play>=0 && fx.original==dry?-1:0;
        fx.original=dry;
    }
    bool makeFile(File folder=File::getSpecialLocation(File::userMusicDirectory).getChildFile("SonmooKit")){
        if(!ready)return false;
        if(exported.existsAsFile())return true;
        notice="Could not write WAV";

        if(folder.createDirectory().failed())return false;
        auto file=folder.getNonexistentChildFile(fx.getName(),".wav");
        auto stream=file.createOutputStream();
        if(!stream || !stream->openedOk())return false;
        WavAudioFormat format;
        std::unique_ptr<AudioFormatWriter> writer(format.createWriterFor(stream.get(),sr,2,24,{},0));
        if(!writer)return false;
        stream.release();
        if(!writer->writeFromAudioSampleBuffer(clip,0,clip.getNumSamples()) || !writer->flush())return false;
        exported=file;notice.clear();return true;
    }
    void updateCapture(){
        bool changed=false;
        {
            SpinLock::ScopedLockType lock(fx.transfer);
            capture.setButtonText(fx.recording?"Stop Capture":"Capture");
            capture.setEnabled(fx.input.getNumSamples()>0);
            listen.setButtonText(fx.play>=0 && fx.original?"Stop":"Play Capture");
            preview.setButtonText(fx.play>=0 && !fx.original?"Stop":"Preview");
            if(seen!=fx.revision){
                seen=fx.revision;changed=true;sr=fx.rate;
                take.setSize(2,fx.recording?0:fx.used);
                if(take.getNumSamples())for(int c=0;c<2;++c)take.copyFrom(c,0,fx.input,c,0,fx.used);
            }
            if(fx.recording){
                status=fx.used?"Recording   "+String(fx.used/fx.rate,2)+" / 8 s":"Waiting for audio - play the vocal";
                for(int i=0;i<210;++i){
                    int a=i*fx.used/210,b=jmin(a+256,(i+1)*fx.used/210);
                    wave[i]=b>a?fx.input.getMagnitude(a,b-a):0;
                }
            }else status=fx.used?"No signal - capture again":"Capture a vocal or instrument";
        }
        int samples=roundToInt(sr*fx.duration());
        int pulse=verb?int(fx.tremolo->load()):1+int(fx.repeats->load());
        if(verb){length.setVisible(!pulse);knobs[3].setEnabled(pulse!=0);}
        else if(samples>0)pulse=jmin(pulse,jmax(1,int(sr*12/samples)));
        for(int i=0;i<5;++i){
            float setting=(!verb && i==4)?fx.level->load():fx.params[i]->load();
            changed|=lastValues[i]!=setting;lastValues[i]=setting;
        }
        if(!verb){
            int requested=roundToInt(fx.sliceMs->load());
            bool backwards=fx.reversed->load()>.5f;
            changed|=requested!=lastSlice || backwards!=lastReverse;
            lastSlice=requested;lastReverse=backwards;
        }
        if(changed || samples!=lastSamples || pulse!=lastPulse){
            lastSamples=samples;lastPulse=pulse;exported=File();notice.clear();
            clip={};
            if(take.getNumSamples()){
                clip=verb?buildSwell(take,sr,samples,pulse,lastValues)
                         :buildEcho(take,sr,samples,pulse,lastValues,lastSlice,lastReverse);
            }
            const int total=clip.getNumSamples();
            ready=clip.getNumSamples()>0;
            if(ready)for(int i=0;i<210;++i){
                int a=i*total/210,b=(i+1)*total/210;
                wave[i]=clip.getMagnitude(a,b-a);
            }
            AudioBuffer<float> playback;playback.makeCopyOf(clip);
            SpinLock::ScopedLockType lock(fx.transfer);
            if(fx.revision==seen){
                if(!fx.original)fx.play=-1;
                std::swap(fx.rendered,playback);
            }
        }
        if(ready)status=String(verb?"Tail ready":"Echoes ready")+"   /   "+String(clip.getNumSamples()/sr,3)+" s   /   Preview or drag to Playlist";
        if(!verb && ready)status=String(lastPulse)+" echoes   /   "+String(1000.*samples/sr,1)+" ms apart   /   "+String(clip.getNumSamples()/sr,2)+" s";
        if(!notice.isEmpty())status=notice;
        listen.setEnabled(take.getNumSamples()>0);
        for(auto* b:std::array<TextButton*,3>{&preview,&exportButton,&save})b->setEnabled(ready);
    }
    void timerCallback() override {
        if constexpr(verb){
            bool live=fx.active.load();
            for(auto* b:std::array<TextButton*,5>{&capture,&listen,&preview,&exportButton,&save})b->setVisible(!live);
            blendControl.setVisible(live);
            if(live){
                length.setVisible(fx.tremolo->load()==0);
                knobs[3].setEnabled(fx.tremolo->load()>0);
                std::move(wave+1,wave+210,wave);
                wave[209]=fx.meter.exchange(0);
                status="Auto   /   "+String(jmin(2.,fx.duration()),3)+" s before dry"+(fx.duration()>2?" (max)":"");
            }else updateCapture();
        }
        else{
            bool live=fx.liveDelay->load()>.5f;
            knobs[0].setEnabled(fx.division->load()==0);
            knobs[4].setVisible(live);
            sliceControl.setVisible(!live);
            reverseButton.setVisible(!live);
            motionBox.setVisible(!live);
            blendControl.setVisible(!live);
            for(auto* b:std::array<TextButton*,5>{&capture,&listen,&preview,&exportButton,&save})b->setVisible(!live);
            if(!live){updateCapture();repaint();return;}
            {
                SpinLock::ScopedLockType lock(fx.transfer);
                fx.play=-1;
                if(fx.recording){fx.recording=false;++fx.revision;}
            }
            seen=-1;
            std::move(wave+1,wave+210,wave);
            wave[209]=fx.meter.exchange(0);
            status="Reverse delay   /   "+String(roundToInt(fx.duration()*1000))+" ms";
        }
        repaint();
    }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff13131e));SonmooBrand::draw(g,21,14,30);
        auto text=[&](String str,int x,int y,int w,float size,Colour color){
            g.setColour(color);g.setFont(FontOptions(size,Font::bold));
            g.drawText(str,x,y,w,24,Justification::centred);
        };
        text(name,218,16,274,25,Colours::white);
        text(String(fx.bpm.load(),1)+" BPM",558,16,126,14,accent);
        g.setColour(Colour(0xff212132));g.fillRoundedRectangle(23,62,662,130,10);
        text(status,32,69,646,15,accent);
        for(int j=0;j<210;++j){
            float h=1+39*jlimit(0.f,1.f,std::sqrt(wave[j]));
            g.setColour(accent.withAlpha(h>1?.9f:.25f));g.drawVerticalLine(41+j*3,140-h,140+h);
        }
        text(verb?"Length":"Sync",23,208,82,15,Colours::white);
        if(verb){
            if(fx.tremolo->load()>0)text("1/2 bar",109,208,127,15,accent);
            if(fx.active.load()){
                text("Wet level",233,386,126,15,accent);
                text("2 s lookahead   /   Start playback 2 s before the vocal",23,433,660,15,accent);
            }
            text("Tremolo",276,208,95,15,Colours::white);
            text(fx.tremolo->load()>0?"1/2 bar locked":(fx.active.load()?"Auto":"Stereo WAV  /  24 bit"),491,208,194,14,accent);
        }else if(fx.liveDelay->load()>.5f){
            text("Previous slice played backwards",310,208,370,14,accent);
        }else{
            text("Repeats",267,208,103,15,Colours::white);
            text("Output",284,386,79,15,accent);
            int actual=jmin(lastSlice,roundToInt(fx.duration()*1000));
            if(take.getNumSamples() && sr>0)actual=jmin(actual,roundToInt(1000.*take.getNumSamples()/sr));
            text("First "+String(actual)+" ms",172,386,115,14,accent);
        }
        for(int i=0;i<5;++i)text(i==4 && !verb && sliceControl.isVisible()?"Slice":dials[i].label,32+i*134,246,110,15,Colours::white);
    }
};
AudioProcessorEditor* Processor::createEditor(){return new Panel(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}
