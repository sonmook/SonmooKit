// PrismEQ graph workspace (members of DynamicEditor).
juce::Rectangle<int> card;
bool prismReady=false, showBand=false, toolsOpen=false, expanded=false;
juce::TextButton toolsButton{"Tools"}, modeButton{"Static"}, detailsButton{"Details"}, closeBand{"×"};
juce::TextButton bandPicker{"Bands"}, audition{"Solo band"};
bool bandsOpen=false;

std::array<PrismCut,dynamicBands> cutPlots{};
std::array<bool,dynamicBands> isCutPlot{};
juce::Slider slopeControl,densityControl;
struct RangeRing final : juce::Slider {
    float movement=0;
    float radius() const {return .5f*std::min(getWidth(),getHeight())-3.f;}
    bool hitTest(int x,int y) override {
        const float r=getLocalBounds().toFloat().getCentre().getDistanceFrom({float(x),float(y)});
        return std::abs(r-radius())<=5.f;
    }
    void paint(juce::Graphics& g) override {
        auto c=getLocalBounds().toFloat().getCentre();const float r=radius();
        const float span=juce::MathConstants<float>::pi*.76f;
        const auto arc=[&](float start,float end,float thick,juce::Colour colour){
            if(std::abs(start-end)<.001f)return;
            juce::Path p;p.addCentredArc(c.x,c.y,r,r,0,std::min(start,end),std::max(start,end),true);
            g.setColour(colour);g.strokePath(p,juce::PathStrokeType(thick));
        };
        arc(-span,span,4,juce::Colour(0xff645a68));
        const float scale=span/float(getMaximum());
        arc(0,float(getValue())*scale,4,juce::Colour(0xfff07891));
        arc(0,movement*scale,2,juce::Colour(0xffffce65));
        g.setColour(juce::Colour(0xffe2d5de));g.drawLine(c.x,c.y-r-2,c.x,c.y-r+2,1);
    }
} rangeRing;
std::unique_ptr<State::SliderAttachment> rangeRingLink;juce::ToggleButton thresholdAuto{"Auto threshold"},tiltButton{"3 dB/oct tilt"};
std::unique_ptr<State::ButtonAttachment> autoThresholdLink,tiltLink;
std::unique_ptr<State::SliderAttachment> densityLink;
juce::TextButton cutPresets{"Slopes"};
std::unique_ptr<State::SliderAttachment> slopeLink;
bool cutBand(int i) const { const int s=int(value(i,"shape"));return prism && (s==3 || s==4); }
void attachCutSlope(int i) {
    autoThresholdLink.reset();tiltLink.reset();densityLink.reset();
    autoThresholdLink=std::make_unique<State::ButtonAttachment>(state,dynamicId(i,"dynAuto"),thresholdAuto);
    tiltLink=std::make_unique<State::ButtonAttachment>(state,dynamicId(i,"tilt"),tiltButton);
    densityLink=std::make_unique<State::SliderAttachment>(state,dynamicId(i,"density"),densityControl);
    rangeRingLink.reset();
    rangeRingLink=std::make_unique<State::SliderAttachment>(state,dynamicId(i,"range"),rangeRing);
    slopeLink.reset();
    slopeLink=std::make_unique<State::SliderAttachment>(state,dynamicId(i,"slope"),slopeControl);
    slopeControl.textFromValueFunction=[](double s){return s>96 ? juce::String("Brickwall") : juce::String(s,1);};
    slopeControl.valueFromTextFunction=[](const juce::String& s){return s.startsWithIgnoreCase("brick")?97.:s.getDoubleValue();};
    slopeControl.updateText();
}
int hoverBand=-1, heldBand=-1, deleteCandidate=-1;
juce::Point<float> pressPoint;
float startHz=0,startQ=1;
bool cardGesture=false;
int paletteBand=-1, editingBand=-1;
juce::TextEditor cardInput;
juce::Rectangle<int> editingBox;
void closeCardInput() {
    editingBand=-1;
    cardInput.setVisible(false);
    repaint();
}
static constexpr const char* bandFields[]={"shape","channel","freq","gain","q","slope","range","threshold","attack","release","source","detect","dynOn","dynAuto","density","tilt","bypass"};
using BandSettings=std::array<float,std::size(bandFields)>;
BandSettings clipboard{};
bool canPaste=false;
BandSettings snapshot(int i) const {
    BandSettings settings{};
    for(size_t n=0;n<settings.size();++n) settings[n]=value(i,bandFields[n]);
    return settings;
}
void restoreBand(int i,const BandSettings& settings) {
    for(size_t n=0;n<settings.size();++n) write(i,bandFields[n],settings[n]);
    write(i,"enabled",1);
}
int freeBand() const {
    for(int i=0;i<dynamicBands;++i) if(value(i,"enabled")<.5f) return i;
    return -1;
}
juce::Rectangle<int> paletteBox(int i) const {
    auto b=infoBox(i); const int width=28*shapes().size();
    int y=b.getBottom()+1;
    if(y+24>plot.getBottom()) y=b.getY()-25;
    return {juce::jlimit(int(plot.getX()),int(plot.getRight())-width,b.getX()),y,width,24};
}
void editField(int i,const char* key,juce::Rectangle<int> bounds) {
    editingBox=infoBox(i);
    editingBand=i;
    hoverBand=i;
    cardInput.setBounds(bounds);cardInput.setVisible(true);cardInput.toFront(false);
    cardInput.setText(juce::String(value(i,key),2),false);cardInput.selectAll();
    cardInput.onReturnKey=[this,i,key]{
        const auto input=cardInput.getText().trim().replaceCharacter(',','.');
        const auto* chars=input.toRawUTF8(); char* end=nullptr;
        const float v=std::strtof(chars,&end);
        if(end!=chars && *end==0 && std::isfinite(v)){
            auto range=state.getParameter(dynamicId(i,key))->getNormalisableRange();
            write(i,key,range.snapToLegalValue(juce::jlimit(range.start,range.end,v)));
        }
        closeCardInput();
    };
    cardInput.grabKeyboardFocus();
}
juce::Rectangle<int> infoBox(int i) const {
    if(i==editingBand)return editingBox;
    const auto p=node(i);
    constexpr int w=193,h=70,gap=14;
    int x=juce::jlimit(int(plot.getX()),int(plot.getRight())-w,int(p.x)-w/2);
    int y=int(p.y)+(p.y-h-gap>=plot.getY()?-h-gap:gap);
    juce::Rectangle<int> box{x,y,w,h};
    if(hasRangeHandle(i) && box.expanded(8).contains(rangeHandle(i).roundToInt())){
        const int opposite=y<p.y?int(p.y)+gap:int(p.y)-h-gap;
        if(opposite>=plot.getY() && opposite+h<=plot.getBottom())box.setY(opposite);
        else box.setX(p.x<plot.getCentreX()?int(p.x)+16:int(p.x)-w-16);
    }
    return box;
}
juce::Rectangle<int> infoButton(int i,bool remove) const {
    auto box=infoBox(i);
    return {box.getRight()-(remove?26:52),box.getY()+2,24,24};
}
bool hasInfo() const {
    return hoverBand>=0 && !toolsOpen && !bandsOpen && value(hoverBand,"enabled")>.5f;
}
juce::RangedAudioParameter* graphRange=nullptr;
float rangeDownY=0,rangeDownValue=0;
bool hasRangeHandle(int i) const {
    return value(i,"enabled")>.5f && value(i,"bypass")<.5f && value(i,"shape")<3 && value(i,"dynOn")>.5f
        && (std::abs(value(i,"range"))>.05f || int(value(i,"detect"))==2);
}
juce::Point<float> rangeHandle(int i) const {
    auto dot=node(i);
    float y=juce::jlimit(plot.getY()+7,plot.getBottom()-7,py(value(i,"gain")+value(i,"range")));
    float x=dot.x;
    if(std::abs(dot.y-y)<17) x+=x+22<plot.getRight()?20.f:-20.f;
    return {juce::jlimit(plot.getX()+7,plot.getRight()-7,x),y};
}
int rangeHandleAt(juce::Point<float> point) const {
    if(toolsOpen || bandsOpen)return -1;
    int hit=-1;float best=9.f;
    for(int i=0;i<dynamicBands;++i)if(hasRangeHandle(i)){
        const float d=point.getDistanceFrom(rangeHandle(i));
        if(d<best || (d==best && i==selected)){best=d;hit=i;}
    }
    return hit;
}
void paintRangeHandles(juce::Graphics& g){
    if(toolsOpen || bandsOpen)return;
    for(int i=0;i<dynamicBands;++i)if(hasRangeHandle(i)){
        auto p=rangeHandle(i);auto tint=colours[i%colours.size()];
        g.setColour(background.withAlpha(.9f));g.fillRoundedRectangle(p.x-7,p.y-7,14,14,4);
        juce::Path arrows;
        arrows.addTriangle(p.x-4,p.y-1,p.x+4,p.y-1,p.x,p.y-5);
        arrows.addTriangle(p.x-4,p.y+1,p.x+4,p.y+1,p.x,p.y+5);
        g.setColour(tint);g.fillPath(arrows);
    }
}void mouseMove(const juce::MouseEvent& e) override {
    if constexpr(prism) {
        if(heldBand>=0 || graphRange || editingBand>=0)return;
        if(paletteBand>=0){
            if(infoBox(paletteBand).getUnion(paletteBox(paletteBand)).expanded(3).contains(e.getPosition())) return;
            paletteBand=-1;repaint();
        }
        const bool overHandle=rangeHandleAt(e.position)>=0;
        setMouseCursor(overHandle?juce::MouseCursor::UpDownResizeCursor:juce::MouseCursor::NormalCursor);
        if(overHandle && !(hasInfo() && infoBox(hoverBand).contains(e.getPosition()))){hoverBand=-1;repaint();return;}
        if(hasInfo()){
            auto corridor=infoBox(hoverBand).getUnion(juce::Rectangle<int>(1,1).withCentre(node(hoverBand).roundToInt()));
            if(corridor.contains(e.getPosition()))return;
        }
        hoverBand=-1;float nearest=16.f;
        for(int i=0;i<dynamicBands;++i){
            if(value(i,"enabled")<.5f)continue;
            const float d=node(i).getDistanceFrom(e.position);
            if(d<nearest || (d==nearest && i==selected)){hoverBand=i;nearest=d;}
        }
        repaint();
    }
}
void mouseExit(const juce::MouseEvent&) override {
    if constexpr(prism) if(heldBand<0 && editingBand<0){hoverBand=-1;paletteBand=-1;repaint();}
}
void removeBand(int i){
    write(i,"enabled",0);
    if(selected==i){
        audition.setToggleState(false,juce::dontSendNotification);solo.setToggleState(false,juce::dontSendNotification);
        display.auditionBand.store(-1);display.listenBand.store(-1);showBand=false;
    }
    hoverBand=-1;layoutPrism();repaint();
}
bool pressInfo(const juce::MouseEvent& e){
    if(editingBand>=0)closeCardInput();
    cardGesture=false;deleteCandidate=-1;
    if(paletteBand>=0){
        int i=paletteBand;auto strip=paletteBox(i);paletteBand=-1;
        if(strip.contains(e.getPosition())){
            write(i,"shape",float((e.x-strip.getX())/28));select(i);cardGesture=true;repaint();return true;
        }
    }
    if(!hasInfo() || !infoBox(hoverBand).contains(e.getPosition()))return false;
    cardGesture=true;
    auto b=infoBox(hoverBand);int i=hoverBand;int x=e.x-b.getX(),y=e.y-b.getY();
    if(e.mods.isPopupMenu() || (x>=162 && y>=45)){bandMenu(i);return true;}
    if(x<26 && y<25){write(i,"bypass",1-value(i,"bypass"));repaint();return true;}
    if(x<77 && y>=45){paletteBand=i;repaint();return true;}
    if(x>=26 && x<139 && y<25){editField(i,"freq",{b.getX()+26,b.getY()+1,111,23});return true;}
    if(y>=25 && y<45 && (cutBand(i)||value(i,"shape")<3)){editField(i,cutBand(i)?"slope":"gain",{b.getX()+32,b.getY()+23,105,24});return true;}
    if(x>=77 && x<162 && y>=45){editField(i,"q",{b.getX()+78,b.getY()+45,82,22});return true;}
    if(infoButton(hoverBand,true).contains(e.getPosition()))deleteCandidate=hoverBand;
    if(infoButton(hoverBand,false).contains(e.getPosition())){
        heldBand=hoverBand;pressPoint=e.position;startHz=value(heldBand,"freq");startQ=value(heldBand,"q");
        state.getParameter(dynamicId(heldBand,"freq"))->beginChangeGesture();
        state.getParameter(dynamicId(heldBand,"q"))->beginChangeGesture();
        display.cardGain.store(1);display.cardListen.store(heldBand);
    }
    repaint();return true;
}
void releaseInfo(){
    if(heldBand<0)return;
    display.cardListen.store(-1);
    state.getParameter(dynamicId(heldBand,"freq"))->endChangeGesture();
    state.getParameter(dynamicId(heldBand,"q"))->endChangeGesture();
    heldBand=-1;
}
void paintBandInfo(juce::Graphics& g) {
    if(!hasInfo())return;
    const int hit=hoverBand;
    const auto bounds=infoBox(hit);
    const int x=bounds.getX(),y=bounds.getY(),w=bounds.getWidth();
    auto tint=colours[hit%colours.size()];
    auto box=bounds.toFloat();    g.setColour(juce::Colours::black.withAlpha(.28f));g.fillRoundedRectangle(box.translated(0,2),8);
    g.setColour(juce::Colour(0xf528252d));g.fillRoundedRectangle(box,8);
    g.setColour(tint.withAlpha(.65f));g.drawRoundedRectangle(box.reduced(.5f),8,1);
    auto phone=infoButton(hit,false).toFloat().getCentre();
    g.setColour(heldBand==hit?tint:ink);
    juce::Path arc;arc.addCentredArc(phone.x,phone.y+1,6,7,0,-juce::MathConstants<float>::halfPi,juce::MathConstants<float>::halfPi,true);
    g.strokePath(arc,juce::PathStrokeType(1.6f));
    for(float dx:{-7.f,4.f})g.fillRoundedRectangle(phone.x+dx,phone.y,3,6,1.2f);
    auto cross=infoButton(hit,true).toFloat().getCentre();
    g.setColour(dim);g.drawLine(cross.x-4,cross.y-4,cross.x+4,cross.y+4,1.6f);
    g.drawLine(cross.x+4,cross.y-4,cross.x-4,cross.y+4,1.6f);
    text(g,juce::String::charToString(0x23fb),x+3,y+2,22,22,16,value(hit,"bypass")>.5f?dim:tint);
    text(g,juce::String(value(hit,"freq"),1)+" Hz",x+27,y+2,110,22,14,ink);
    const int shape=int(value(hit,"shape"));
    auto level=cutBand(hit)?(value(hit,"slope")>96?juce::String("Brickwall"):juce::String(value(hit,"slope"),1)+" dB/oct")
                           :(shape<3?juce::String(value(hit,"gain"),2)+" dB":juce::String());
    text(g,level,x+32,y+24,105,20,13,ink);
    text(g,shapes()[shape],x+5,y+46,71,21,11,tint);
    text(g,"Q "+juce::String(value(hit,"q"),3),x+79,y+46,82,21,12,ink);
    const float arrowX=float(x+176), arrowY=float(y+56);
    juce::Path chevron;
    chevron.startNewSubPath(arrowX-4,arrowY-2);
    chevron.lineTo(arrowX,arrowY+2);
    chevron.lineTo(arrowX+4,arrowY-2);
    g.setColour(ink);g.strokePath(chevron,juce::PathStrokeType(1.5f));
    if(paletteBand==hit){
        auto strip=paletteBox(hit);
        g.setColour(juce::Colour(0xff302d37));g.fillRoundedRectangle(strip.toFloat(),4);
        // Small response diagrams keep the eight choices distinct at graph scale.
        constexpr float glyphs[][7]={{0,0,1,5,1,0,0},{4,4,4,2,0,0,0},{0,0,0,2,4,4,4},
            {2,2,2,2,1,-2,-5},{-5,-2,1,2,2,2,2},{2,2,1,-5,1,2,2},{-5,-1,3,4,3,-1,-5},{-3,-3,-2,0,2,3,3}};
        for(int n=0;n<shapes().size();++n){
            juce::Path line;
            for(int j=0;j<7;++j){
                float gx=float(strip.getX()+n*28+4+3*j),gy=strip.getCentreY()-glyphs[n][j];
                if(j==0)line.startNewSubPath(gx,gy);else line.lineTo(gx,gy);
            }
            g.setColour(n==shape?tint:ink);g.strokePath(line,juce::PathStrokeType(1.6f));
        }
    }
}
struct BandDialLook final : juce::LookAndFeel_V4 {
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float t,float start,float end,juce::Slider& slider) override {
        const float r=(slider.getTitle()=="Gain"?.32f:.46f)*float(std::min(w,h)),cx=x+w*.5f,cy=y+h*.5f;
        if(r<=2) return;
        auto rect=juce::Rectangle<float>(2*r,2*r).withCentre({cx,cy});
        g.setGradientFill({juce::Colour(0xff45414c),cx,cy-r,juce::Colour(0xff232129),cx,cy+r,false});
        g.fillEllipse(rect);
        g.setColour(juce::Colour(0xff605865));g.drawEllipse(rect,1.f);
        const float angle=start+t*(end-start);
        juce::Path arc;arc.addCentredArc(cx,cy,r-2,r-2,0,start,angle,true);
        g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));
        g.strokePath(arc,juce::PathStrokeType(2.3f));
        g.drawLine(cx+(r-8)*std::sin(angle),cy-(r-8)*std::cos(angle),
                   cx+(r-4)*std::sin(angle),cy-(r-4)*std::cos(angle),2);
    }
} bandDialLook;
void setupPrism()
{
    addChildComponent(cardInput);
    cardInput.setJustification(juce::Justification::centredLeft);
    cardInput.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xff27242d));
    cardInput.onEscapeKey=cardInput.onFocusLost=[this]{closeCardInput();};
    setSize(1040,520);
    plot={30,68,934,372};
    for(auto& tab:tabs) tab.setVisible(false);
    for(auto* b:{&toolsButton,&modeButton,&detailsButton,&closeBand}) addAndMakeVisible(*b);
    addAndMakeVisible(bandPicker); bandPicker.setBounds(737,13,118,26);
    bandPicker.onClick=[this]{bandsOpen=!bandsOpen; toolsOpen=false;layoutPrism();repaint();};
    for(int i=0;i<dynamicBands;++i) {
        tabs[i].setBounds(505+(i%8)*54,60+(i/8)*32,50,28);
        tabs[i].onClick=[this,i]{bandsOpen=false;select(i);};
    }
    addAndMakeVisible(audition); audition.setBounds(613,13,112,26);
    audition.setClickingTogglesState(true);
    audition.setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff24746f));
    audition.onClick=[this]{
        solo.setToggleState(false,juce::dontSendNotification);
        display.listenBand.store(-1);
        display.auditionBand.store(audition.getToggleState()?selected:-1);
    };
    toolsButton.setBounds(870,13,88,26);
    toolsButton.onClick=[this]{bandsOpen=false;toolsOpen=!toolsOpen;layoutPrism();repaint();};
    modeButton.onClick=[this]{bandMenu(selected);};
    detailsButton.onClick=[this]{expanded=!expanded;layoutPrism();repaint();};
    closeBand.onClick=[this]{showBand=false;layoutPrism();repaint();};
    engine.setBounds(18,592,130,26); character.setBounds(155,592,96,26);
    spectrumButton.setBounds(268,592,99,26); spectrumSource.setBounds(367,592,105,26);
    mix.setBounds(585,590,150,30); output.setBounds(812,590,170,30);
    showBand=false;
    for(int i=0;i<dynamicBands;++i) if(value(i,"enabled")>.5f){select(i);break;}
    addAndMakeVisible(cutPresets);
    cutPresets.onClick=[this]{
        juce::PopupMenu m;for(int s:{0,6,12,18,24,36,48,72,96,97})
            m.addItem(s+1,s==97?juce::String("Brickwall"):juce::String(s)+" dB/oct",true,std::abs(val("slope")-s)<.05);
        auto self=juce::Component::SafePointer<DynamicEditor>(this);
        const int band=selected;
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&cutPresets).withParentComponent(this),
            [safe=self,band](int choice){
                if(safe && choice>0)safe->write(band,"slope",float(choice-1));
            });
    };
    rangeRing.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    rangeRing.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    rangeRing.setTitle("Dynamic range ring");rangeRing.setTooltip("Drag up or down to set the dynamic range");
    addAndMakeVisible(rangeRing);
    control(slopeControl,"Slope (dB/oct)",{},true);
    for(auto& knob:knobs) knob.setLookAndFeel(&bandDialLook);
    slopeControl.setLookAndFeel(&bandDialLook);
    addAndMakeVisible(thresholdAuto);addAndMakeVisible(tiltButton);control(densityControl,"Spectral density",{},false);
    attachCutSlope(selected);prismReady=true; layoutPrism();
}

void setBandMode(int i,int mode)
{
    if(mode && value(i,"shape")>=3) return;
    if(mode==0) { write(i,"range",0); write(i,"detect",0); }
    else {
        if(mode==2 && dynamicValue(state,"engine")==1) {
            auto* p=state.getParameter("engine");
            p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(2));p->endChangeGesture();
        }
        if (mode==2 || int(value(i,"detect"))==2) write(i,"detect",mode==2 ? 2 : 0);
        if(std::abs(value(i,"range"))<.05f) write(i,"range",value(i,"gain")>0?2.f:-2.f);
        write(i,"dynOn",1);
        write(i,"enabled",1);
    }
    if(mode==0)expanded=false;
    select(i);
}

void bandMenu(int i)
{
    const bool supported=value(i,"shape")<3;
    juce::PopupMenu menu;
    const bool dynamic=std::abs(value(i,"range"))>.05f;
    const bool spectral=int(value(i,"detect"))==2;
    menu.addItem(10,value(i,"bypass")>.5f?"Enable":"Disable");
    menu.addItem(11,"Invert Gain",supported); menu.addSeparator();
    if(dynamic){
        menu.addItem(5,value(i,"dynOn")>.5f?"Disable Dynamics":"Enable Dynamics");
        menu.addItem(3,"Clear Dynamics");
    } else menu.addItem(1,"Make Dynamic",supported);
    menu.addItem(spectral?6:2,spectral?"Clear Spectral":"Make Spectral",supported);    menu.addSeparator();
    juce::PopupMenu shapeMenu,channelMenu,slopeMenu;
    auto addChoices=[&](juce::PopupMenu& m,const juce::StringArray& names,int base,const char* key){
        for(int n=0;n<names.size();++n)m.addItem(base+n,names[n],true,int(value(i,key))==n);
    };
    addChoices(shapeMenu,shapes(),100,"shape");addChoices(channelMenu,placements(),200,"channel");
    for(int slope:{0,6,12,18,24,36,48,72,96,97})slopeMenu.addItem(300+slope,slope==97?juce::String("Brickwall"):juce::String(slope)+" dB/oct",true,std::abs(value(i,"slope")-slope)<.05f);
    menu.addSubMenu("Shape",shapeMenu);menu.addSubMenu("Slope",slopeMenu,cutBand(i));menu.addSubMenu("Stereo Placement",channelMenu);
    menu.addSeparator();menu.addItem(12,"Cut");menu.addItem(13,"Copy");menu.addItem(14,"Paste",canPaste && freeBand()>=0);
    menu.addSeparator();menu.addItem(15,"Split",freeBand()>=0 && value(i,"channel")==0 && display.stereo.load());menu.addItem(4,"Delete");
    menu.showMenuAsync(juce::PopupMenu::Options().withParentComponent(this),
        [safe=juce::Component::SafePointer<DynamicEditor>(this),i](int result){
            if(safe==nullptr || !result) return;
            if(result>=100){
                if(result>=300)safe->write(i,"slope",float(result-300));
                else if(result>=200)safe->write(i,"channel",float(result-200));
                else safe->write(i,"shape",float(result-100));
                safe->select(i);safe->repaint();return;
            }
            if(result==10){safe->write(i,"bypass",1-safe->value(i,"bypass"));safe->repaint();return;}
            if(result==11){safe->write(i,"gain",-safe->value(i,"gain"));safe->repaint();return;}
            if(result==12 || result==13){safe->clipboard=safe->snapshot(i);safe->canPaste=true;if(result==12)safe->removeBand(i);return;}
            if(result==14 || result==15){
                int slot=safe->freeBand();if(slot<0)return;
                auto settings=result==14?safe->clipboard:safe->snapshot(i);
                if(result==15){settings[1]=4;safe->write(i,"channel",3);}
                safe->restoreBand(slot,settings);safe->select(slot);safe->repaint();return;
            }
            if(result==5){safe->write(i,"dynOn",safe->value(i,"dynOn")>.5f?0.f:1.f);safe->repaint();return;}
            if(result==6){safe->write(i,"detect",0);safe->layoutPrism();safe->repaint();return;}
            if(result==4) {
                safe->removeBand(i);
            } else safe->setBandMode(i,result==3 ? 0 : result);
        });
}

void layoutPrism()
{
    if(!prismReady) return;
    if(editingBand>=0 && (hoverBand!=editingBand || !hasInfo()))closeCardInput();
    const bool visible=showBand && !toolsOpen && !bandsOpen;
    const int w=expanded ? 684 : 476, h=expanded ? 211 : 154;
    const int x=(getWidth()-w)/2;
    const int y=int(plot.getBottom())+24;
    const int footer=y+(visible?h+8:0);
    if(getHeight()!=footer+49) setSize(getWidth(),footer+49);
    engine.setTopLeftPosition(18,footer+11); character.setTopLeftPosition(155,footer+11);
    spectrumButton.setTopLeftPosition(268,footer+11); spectrumSource.setTopLeftPosition(367,footer+11);
    mix.setTopLeftPosition(585,footer+9); output.setTopLeftPosition(812,footer+9);
    card={x,y,w,h};
    auto place=[](juce::Component& c,bool on,int left,int top,int width,int height){
        c.setVisible(on); if(on) c.setBounds(left,top,width,height);
    };
    bandPicker.setButtonText(showBand ? "Band "+juce::String(selected+1) : "Bands");
    for(auto& tab:tabs) tab.setVisible(bandsOpen);
    audition.setEnabled(value(selected,"enabled")>.5f);
    if (!audition.isEnabled() && audition.getToggleState()) {
        audition.setToggleState(false,juce::dontSendNotification); display.auditionBand.store(-1);
    }
    display.tracePlacement.store(std::max(1,int(val("channel"))));
    modeButton.setButtonText(std::abs(val("range"))<.05f?"Static":val("dynOn")<.5f?"Dynamics off":int(val("detect"))==2?"Spectral":"Dynamic");
    detailsButton.setButtonText(expanded?"Less":"Details");
    place(modeButton,visible,x+118,y+8,100,23);
    place(detailsButton,visible,x+w-109,y+8,70,23);
    place(closeBand,visible,x+w-31,y+8,22,23);
    place(enabled,visible,x+10,y+8,104,23);
    const int order[]{0,2,1,3,4,5,6};
    for(int n=0;n<7;++n) {
        int spacing=expanded ? 95 : 98;
        place(knobs[order[n]],visible&&(n<3||expanded||(n==3 && val("shape")<3)),x+10+n*spacing,y+48,spacing-4,72);
    }
    auto dial=knobs[2].getLookAndFeel().getSliderLayout(knobs[2]).sliderBounds.translated(knobs[2].getX(),knobs[2].getY());
    rangeRing.setBounds(dial);rangeRing.setVisible(visible && val("shape")<3);
    rangeRing.movement=display.activity[selected].load();rangeRing.repaint();
    if(cutBand(selected)) knobs[2].setVisible(false);
    place(cutPresets,visible&&cutBand(selected),x+w-82,y+122,72,23);
    place(slopeControl,visible&&cutBand(selected),x+10+(expanded?95:98),y+48,(expanded?95:98)-4,72);
    place(menus[0],visible,x+10,y+123,112,23);
    place(menus[1],visible,x+130,y+123,106,23);
    place(solo,visible,x+250,y+123,130,23);
    place(menus[2],visible&&expanded,x+397,y+148,127,23);
    place(menus[3],visible&&expanded,x+540,y+148,125,23);
    const bool spectralDetails=visible && expanded && int(val("detect"))==2;
    place(thresholdAuto,visible&&expanded,x+12,y+179,138,25);
    knobs[4].setEnabled(val("dynAuto")<.5f);
    place(tiltButton,spectralDetails,x+158,y+179,132,25);
    place(densityControl,spectralDetails,x+403,y+179,256,25);
    place(hp,toolsOpen,179,100,52,23); place(hpFreq,toolsOpen,232,98,148,27);
    place(slopes[0],toolsOpen,386,100,100,24);
    place(lp,toolsOpen,510,100,52,23); place(lpFreq,toolsOpen,559,98,148,27);
    place(slopes[1],toolsOpen,717,100,100,24);
    place(autoRelease,toolsOpen,178,139,155,25);
    for(int i=0;i<3;++i) place(matchButtons[i],toolsOpen,178+i*144,182,138,28);
}

void paintPrism(juce::Graphics& g)
{
    g.setGradientFill({juce::Colour(0xff15141a),0,50,juce::Colour(0xff27242e),0,568,false});
    g.fillAll(); graphContent(g);paintRangeHandles(g);paintBandInfo(g);
    if(!sketch.empty()) {
        juce::Path path;path.startNewSubPath(sketch.front());
        for(auto p:sketch)path.lineTo(p);
        g.setColour(ink);g.strokePath(path,juce::PathStrokeType(2));
    }
    g.setColour(juce::Colour(0xff19171e));g.fillRect(0,0,getWidth(),51);g.fillRect(0,getHeight()-49,getWidth(),49);
    SonmooBrand::draw(g,20,15,22);
    text(g,"PrismEQ",155,7,190,37,28,juce::Colour(0xffffc85c));
    if (hasLiveTrace()) text(g,"Live EQ",365,14,70,25,14,juce::Colour(0xff68eadc));
    text(g,"Mix",550,getHeight()-37,36,24);text(g,"Output",760,getHeight()-37,54,24);
    if(!showBand && !toolsOpen && !bandsOpen) {
        bool any=false;for(int i=0;i<dynamicBands;++i)any|=value(i,"enabled")>.5f;
        if(!any){g.setColour(dim);g.setFont(15.f);g.drawText("Double-click to create a band",0,360,965,28,juce::Justification::centred);}
    }
    if(bandsOpen) {
        g.setColour(juce::Colour(0xff302d37));g.fillRoundedRectangle(496,52,445,109,10);
    } else if(toolsOpen) {
        g.setColour(juce::Colour(0xff302d37));g.fillRoundedRectangle(160,76,680,174,12);
        text(g,matchStatus,179,215,625,23,13);
    } else if(showBand) {
        g.setGradientFill({juce::Colour(0xff35313b),0.f,float(card.getY()),juce::Colour(0xff211f27),0.f,float(card.getBottom()),false});g.fillRoundedRectangle(card.toFloat(),12);
        g.setColour(colours[selected%colours.size()].withAlpha(.65f));g.drawRoundedRectangle(card.toFloat(),12,1);
        const char* names[]{"FREQ","GAIN","Q","RANGE","THRESHOLD","ATTACK","RELEASE"};
        for(int n=0;n<(expanded?7:(val("shape")<3?4:3));++n) {
            const int step=expanded?95:98;
            g.setColour(dim);g.setFont(11.f);
            g.drawText(n==1 && cutBand(selected)?"SLOPE dB/oct":names[n],card.getX()+10+n*step,card.getY()+33,step-4,18,juce::Justification::centred);
        }
        if(expanded){
            if(int(val("detect"))==2)text(g,"DENSITY %",card.getX()+325,card.getY()+179,78,24);
            text(g,"KEY INPUT",card.getX()+397,card.getY()+128,125,18);
            text(g,"DETECTION",card.getX()+540,card.getY()+128,125,18);
            text(g,"Movement  "+juce::String(display.activity[selected].load(),1)+" dB",card.getX()+10,card.getY()+150,330,20);
        }
    }
}

template<class Filters> void drawBandCurves(juce::Graphics& g,const Filters& filters)
{
    for(int band=0;band<dynamicBands;++band) {
        if(value(band,"enabled")<.5f || value(band,"bypass")>.5f) continue;
        const auto& f=filters[band]; juce::Path path;
        for(size_t i=0;i<plotBins.size();i+=2) {
            const auto& p=plotBins[i];
            double m=std::abs((f.b0+f.b1*p.z+f.b2*p.z2)/(1.+f.a1*p.z+f.a2*p.z2));
            if(isCutPlot[band])m=cutPlots[band].magnitude(p.z);
            float x=plot.getX()+plot.getWidth()*float(i)/(plotBins.size()-1);
            float y=py(float(20*std::log10(std::max(m,1.e-9))));
            if(i==0) path.startNewSubPath(x,y);else path.lineTo(x,y);
        }
        if(band==selected && showBand) {
            auto area=path;
            const float range=value(band,"range");
            if(int(value(band,"shape"))<3 && std::abs(range)>.05f && value(band,"dynOn")>.5f){
                const auto limit=filter(graphRate,value(band,"freq"),value(band,"gain")+range,value(band,"q"),int(value(band,"shape")));
                for(int k=int(plotBins.size())-1;k>=0;k-=2){
                    const auto& p=plotBins[size_t(k)];
                    const double m=std::abs((limit.b0+limit.b1*p.z+limit.b2*p.z2)/(1.+limit.a1*p.z+limit.a2*p.z2));
                    area.lineTo(plot.getX()+plot.getWidth()*k/(plotBins.size()-1),py(float(20*std::log10(std::max(m,1.e-9)))));
                }
            } else {area.lineTo(plot.getRight(),py(0));area.lineTo(plot.getX(),py(0));}
            area.closeSubPath();
            g.setColour(colours[band%colours.size()].withAlpha(.12f));g.fillPath(area);
        }
        g.setColour(colours[band%colours.size()].withAlpha(.48f));g.strokePath(path,juce::PathStrokeType(1));
    }
}
