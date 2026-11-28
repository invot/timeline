#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout TimelineProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    auto add=[&](const char* id,const char* name,float lo,float hi,float def) {
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},name,juce::NormalisableRange<float>(lo,hi),def));
    };
    add("mix","Mix",0,1,1); add("depth","Depth",0,1,1);
    add("smooth","Smoothing (ms)",0,30,4); add("output","Output (dB)",-24,12,0);
    add("tempo","Free tempo",40,240,120);
    p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"length",1},"Cycle",juce::StringArray{"1/16","1/8","1/4","1/2","1 bar","2 bars","4 bars"},4));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"midi",1},"MIDI retrigger",false));
    for(int i=0;i<17;++i) p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"point"+juce::String(i),1},"Curve point "+juce::String(i+1),0.f,1.f,0.f));
    return p;
}
TimelineProcessor::TimelineProcessor(): AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"Timeline",layout()) {
    for(int i=0;i<17;++i)curveParameters[(size_t)i]=state.getRawParameterValue("point"+juce::String(i));
    const char* ids[]{"tempo","length","depth","mix","smooth","output","midi"};
    for(size_t i=0;i<controls.size();++i)controls[i]=state.getRawParameterValue(ids[i]);
}
void TimelineProcessor::prepareToPlay(double sr,int) { engine.prepare(sr); }
bool TimelineProcessor::isBusesLayoutSupported(const BusesLayout& l) const { return (l.getMainInputChannelSet()==juce::AudioChannelSet::mono() || l.getMainInputChannelSet()==juce::AudioChannelSet::stereo()) && l.getMainInputChannelSet()==l.getMainOutputChannelSet(); }
std::array<float,17> TimelineProcessor::curve() const { std::array<float,17> c{}; for(size_t i=0;i<c.size();++i)c[i]=curveParameters[i]->load();return c; }
void TimelineProcessor::setValue(const juce::String& id,float v) { if(auto* p=state.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v)); }
void TimelineProcessor::pattern(int n) {
    for(int i=0;i<17;++i) {
        float x=(float)i/16.f,y=0;
        switch(n) {
            case 1: y=(float)(i/4)*.25f; break;
            case 2: y=x; break;
            case 3: y=std::fmod(2*x,1.f); break;
            case 4: y=x*x*.5f; break;
            case 5: y=(i<8?0.f:.5f); break;
            default: break;
        }
        auto* p=state.getParameter("point"+juce::String(i));p->beginChangeGesture();setValue(p->paramID,y);p->endChangeGesture();
    }
}
void TimelineProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    if(b.getNumChannels()==0)return;
    double ppq=0;bool playing=false;
    tempo=controls[0]->load();
    if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()) {
        if(auto bpm=pos->getBpm())tempo=*bpm;
        if(auto q=pos->getPpqPosition()){ppq=*q;playing=pos->getIsPlaying();}
    }
    timeline::Settings s;
    constexpr double lengths[]{.25,.5,1,2,4,8,16};
    s.bpm=tempo;s.cycleBeats=lengths[juce::jlimit(0,6,(int)controls[1]->load())];
    s.depth=controls[2]->load();s.mix=controls[3]->load();s.smoothMs=controls[4]->load();s.outputDb=controls[5]->load();s.midiTrigger=controls[6]->load()>.5f;
    engine.setCurve(curve());
    bool fire=trigger.exchange(false);
    // Split at MIDI offsets so retriggers remain sample-accurate in any host block size.
    int offset=0;
    auto run=[&](int end,bool retrigger) {
        if(end<=offset)return;
        auto* l=b.getWritePointer(0,offset);auto* r=b.getNumChannels()>1?b.getWritePointer(1,offset):nullptr;
        engine.process(l,r,end-offset,s,ppq+offset*tempo/(60*getSampleRate()),playing,retrigger);
        offset=end;
    };
    for(const auto meta:midi)if(meta.getMessage().isNoteOn()&&s.midiTrigger) {
        run(juce::jlimit(offset,b.getNumSamples(),meta.samplePosition),fire);fire=true;
    }
    run(b.getNumSamples(),fire);midi.clear();
    displayPhase.store(engine.phase());displayBpm.store(tempo);
    meter.store(b.getMagnitude(0,b.getNumSamples()));
}
void TimelineProcessor::getStateInformation(juce::MemoryBlock& b) { auto xml=state.copyState().createXml();copyXmlToBinary(*xml,b); }
void TimelineProcessor::setStateInformation(const void* d,int n) { if(auto xml=getXmlFromBinary(d,n))if(xml->hasTagName(state.state.getType()))state.replaceState(juce::ValueTree::fromXml(*xml)); }
juce::AudioProcessorEditor* TimelineProcessor::createEditor(){return new TimelineEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new TimelineProcessor();}
