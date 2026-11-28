#include "PluginEditor.h"
namespace {
const juce::Colour bg{0xff101012},panel{0xff1e1e21},stroke{0xff36363c},text{0xffe8e8ec},dim{0xff8c8c94},teal{0xff4fd8c8},purple{0xffa99bff};
juce::Font font(float h,bool bold=false){return juce::Font(juce::FontOptions().withHeight(h).withStyle(bold?"Bold":"Regular"));}
void caption(juce::Graphics& g,juce::String s,juce::Rectangle<int> r){g.setFont(font(10,true));g.setColour(dim);g.drawText(s,r,juce::Justification::centredLeft);}
}
class TimelineEditor::Theme : public juce::LookAndFeel_V4 {
public:
    Theme(){setColour(juce::Label::textColourId,text);setColour(juce::Slider::textBoxTextColourId,text);setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff26262a));setColour(juce::ComboBox::textColourId,text);setColour(juce::ComboBox::outlineColourId,stroke);setColour(juce::PopupMenu::backgroundColourId,panel);setColour(juce::PopupMenu::textColourId,text);setColour(juce::PopupMenu::highlightedBackgroundColourId,purple.withAlpha(.4f));setColour(juce::ToggleButton::textColourId,text);setColour(juce::ToggleButton::tickColourId,teal);setColour(juce::TextButton::textColourOffId,text);}
    juce::Font getTextButtonFont(juce::TextButton&,int) override{return font(12,true);}
    void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool over,bool down) override {
        g.setColour(down?purple.withAlpha(.4f):over?juce::Colour(0xff303036):juce::Colour(0xff26262a));g.fillRoundedRectangle(b.getLocalBounds().toFloat(),7);g.setColour(stroke);g.drawRoundedRectangle(b.getLocalBounds().toFloat().reduced(.5f),7,1);
    }
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float position,float start,float end,juce::Slider&) override {
        auto r=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(9);float radius=juce::jmin(r.getWidth(),r.getHeight())*.5f;auto c=r.getCentre();
        juce::Path a;a.addCentredArc(c.x,c.y,radius,radius,0,start,end,true);g.setColour(stroke);g.strokePath(a,juce::PathStrokeType(3));
        juce::Path b;b.addCentredArc(c.x,c.y,radius,radius,0,start,start+position*(end-start),true);g.setColour(teal);g.strokePath(b,juce::PathStrokeType(3));
        float angle=start+position*(end-start);g.drawLine(c.x+std::sin(angle)*radius*.55f,c.y-std::cos(angle)*radius*.55f,c.x+std::sin(angle)*radius*.82f,c.y-std::cos(angle)*radius*.82f,2);
    }
};
class TimelineEditor::CurveView : public juce::Component {
public:
    explicit CurveView(TimelineProcessor& p):processor(p){setMouseCursor(juce::MouseCursor::CrosshairCursor);setTooltipText();}
    void setTooltipText(){setTitle("Time curve");setDescription("Drag to draw delay. Shift-drag for fine edits. Double click to clear. Horizontal is cycle position; vertical is delay.");}
    juce::Rectangle<float> plot()const{return getLocalBounds().toFloat().reduced(48,38);}
    void paint(juce::Graphics& g) override {
        auto r=plot();g.setColour(panel);g.fillRoundedRectangle(getLocalBounds().toFloat(),14);g.setColour(stroke);g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f),14,1);
        caption(g,"TIME CURVE / DELAY",{20,10,200,20});g.setFont(font(11));g.setColour(dim);g.drawText("drag to draw  /  double-click to clear",getWidth()-300,10,280,20,juce::Justification::centredRight);
        for(int i=0;i<=16;++i){float x=r.getX()+r.getWidth()*i/16.f;g.setColour(stroke.withAlpha(i%4==0?.8f:.3f));g.drawVerticalLine((int)x,r.getY(),r.getBottom());}
        for(int i=0;i<=4;++i){float y=r.getY()+r.getHeight()*i/4.f;g.setColour(stroke.withAlpha(.5f));g.drawHorizontalLine((int)y,r.getX(),r.getRight());g.setColour(dim);g.setFont(font(10));g.drawText(juce::String(100-i*25)+"%",2,(int)y-7,38,14,juce::Justification::centredRight);}
        auto c=processor.curve();juce::Path line;
        for(int i=0;i<17;++i){float x=r.getX()+r.getWidth()*i/16.f,y=r.getBottom()-c[(size_t)i]*r.getHeight();if(i==0)line.startNewSubPath(x,y);else line.lineTo(x,y);}
        auto fill=line;fill.lineTo(r.getRight(),r.getBottom());fill.lineTo(r.getX(),r.getBottom());fill.closeSubPath();g.setGradientFill(juce::ColourGradient(teal.withAlpha(.18f),0,r.getY(),teal.withAlpha(.02f),0,r.getBottom(),false));g.fillPath(fill);g.setColour(teal);g.strokePath(line,juce::PathStrokeType(2.5f));
        for(int i=0;i<17;++i){float x=r.getX()+r.getWidth()*i/16.f,y=r.getBottom()-c[(size_t)i]*r.getHeight();g.setColour(bg);g.fillEllipse(x-4,y-4,8,8);g.setColour(teal);g.drawEllipse(x-4,y-4,8,8,1.5f);}
        float x=r.getX()+processor.displayPhase.load()*r.getWidth();g.setColour(purple.withAlpha(.8f));g.drawLine(x,r.getY(),x,r.getBottom(),1.5f);
        caption(g,"CYCLE POSITION",{getWidth()/2-50,getHeight()-27,160,16});g.setColour(dim);g.drawText("0",(int)r.getX(),getHeight()-27,20,16,juce::Justification::centredLeft);g.drawText("1 cycle",(int)r.getRight()-60,getHeight()-27,60,16,juce::Justification::centredRight);
    }
    void mouseDown(const juce::MouseEvent& e) override {last=-1;for(int i=0;i<17;++i)processor.state.getParameter("point"+juce::String(i))->beginChangeGesture();dragging=true;mouseDrag(e);}
    void mouseDrag(const juce::MouseEvent& e) override {
        auto r=plot();int n=juce::jlimit(0,16,(int)std::round((e.position.x-r.getX())/r.getWidth()*16));float v=juce::jlimit(0.f,1.f,(r.getBottom()-e.position.y)/r.getHeight());
        if(e.mods.isShiftDown()&&last>=0)v=lastValue+(v-lastValue)*.15f;
        if(last>=0&&last!=n){for(int i=juce::jmin(last,n);i<=juce::jmax(last,n);++i){float t=(float)(i-last)/(float)(n-last);processor.setValue("point"+juce::String(i),lastValue+t*(v-lastValue));}}
        processor.setValue("point"+juce::String(n),v);last=n;lastValue=v;repaint();
    }
    void mouseUp(const juce::MouseEvent&) override {if(dragging)for(int i=0;i<17;++i)processor.state.getParameter("point"+juce::String(i))->endChangeGesture();dragging=false;}
    void mouseDoubleClick(const juce::MouseEvent&) override{processor.pattern(0);repaint();}
private:TimelineProcessor& processor;int last=-1;float lastValue=0;bool dragging=false;
};
TimelineEditor::TimelineEditor(TimelineProcessor& p):AudioProcessorEditor(p),processor(p),theme(std::make_unique<Theme>()),graph(std::make_unique<CurveView>(p)) {
    setLookAndFeel(theme.get());addAndMakeVisible(*graph);
    const char* names[]{"Clean","Repeat","Freeze","Reverse","Tape stop","Half shift"};
    for(int i=0;i<6;++i){auto& b=patterns[(size_t)i];b.setButtonText(names[i]);b.onClick=[this,i]{processor.pattern(i);graph->repaint();};addAndMakeVisible(b);}
    length.addItemList({"1/16","1/8","1/4","1/2","1 bar","2 bars","4 bars"},1);addAndMakeVisible(length);lengthAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"length",length);
    addAndMakeVisible(midi);midiAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,"midi",midi);addAndMakeVisible(retrigger);retrigger.onClick=[this]{processor.trigger.store(true);};
    const char* ids[]{"depth","mix","smooth","output","tempo"};const char* titles[]{"DEPTH","MIX","SMOOTH","OUTPUT","FREE TEMPO"};
    for(int i=0;i<5;++i){auto& s=sliders[(size_t)i];s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,90,23);s.setDoubleClickReturnValue(true,i<2?1:i==2?4:i==3?0:120);addAndMakeVisible(s);labels[(size_t)i].setText(titles[i],juce::dontSendNotification);labels[(size_t)i].setJustificationType(juce::Justification::centred);labels[(size_t)i].setFont(font(10,true));addAndMakeVisible(labels[(size_t)i]);attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state,ids[i],s));}
    sliders[0].textFromValueFunction=[](double v){return juce::String(v*100,0)+"%";};sliders[1].textFromValueFunction=sliders[0].textFromValueFunction;
    sliders[0].valueFromTextFunction=[](const juce::String& t){return t.getDoubleValue()/100.;};sliders[1].valueFromTextFunction=sliders[0].valueFromTextFunction;
    sliders[2].textFromValueFunction=[](double v){return juce::String(v,1)+" ms";};
    sliders[3].textFromValueFunction=[](double v){return juce::String(v,1)+" dB";};
    sliders[4].textFromValueFunction=[](double v){return juce::String(v,1);};
    for(auto& s:sliders)s.updateText();
    setSize(1180,740);startTimerHz(30);
}
TimelineEditor::~TimelineEditor(){stopTimer();setLookAndFeel(nullptr);}
void TimelineEditor::timerCallback(){graph->repaint();repaint(0,0,getWidth(),74);}
void TimelineEditor::paint(juce::Graphics& g){
    g.fillAll(bg);g.setColour(juce::Colour(0xff151517));g.fillRoundedRectangle(14,12,(float)getWidth()-28,54,12);
    g.setColour(teal);juce::Path logo;logo.startNewSubPath(32,42);logo.lineTo(41,29);logo.lineTo(49,49);logo.lineTo(59,31);g.strokePath(logo,juce::PathStrokeType(2.5f));g.setFont(font(22,true));g.setColour(text);g.drawText("timeline",73,20,180,36,juce::Justification::centredLeft);
    g.setFont(font(12));g.setColour(dim);g.drawText("bend the moment",230,25,250,26,juce::Justification::centredLeft);
    g.setColour(teal);g.drawText(juce::String(processor.displayBpm.load(),1)+" BPM",getWidth()-260,26,110,24,juce::Justification::centredRight);
    g.setColour(dim);g.drawText("TIME SHAPER",getWidth()-135,27,112,22,juce::Justification::centredRight);
    caption(g,"STARTING POINTS",{24,83,150,18});caption(g,"CYCLE",{getWidth()-198,83,174,18});
    auto lower=juce::Rectangle<float>(14,(float)getHeight()-198,(float)getWidth()-28,147);g.setColour(panel);g.fillRoundedRectangle(lower,14);g.setColour(stroke);g.drawRoundedRectangle(lower.reduced(.5f),14,1);
    caption(g,"PERFORMANCE",{getWidth()-315,getHeight()-184,240,18});
    g.setColour(dim);g.setFont(font(11));g.drawText("Draw delay over time. Rising lines slow playback; steep rises reverse it.",24,getHeight()-38,780,20,juce::Justification::centredLeft);g.drawText("timeline  /  0.1.0",getWidth()-200,getHeight()-38,176,20,juce::Justification::centredRight);
}
void TimelineEditor::resized(){
    int w=getWidth(),h=getHeight();for(int i=0;i<6;++i)patterns[(size_t)i].setBounds(24+i*138,108,126,32);length.setBounds(w-198,108,174,32);graph->setBounds(14,156,w-28,h-370);
    for(int i=0;i<5;++i){int x=30+i*158;labels[(size_t)i].setBounds(x,h-184,130,20);sliders[(size_t)i].setBounds(x,h-165,130,104);}
    midi.setBounds(w-320,h-150,270,28);retrigger.setBounds(w-312,h-110,270,32);
}
