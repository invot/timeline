#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/TimeEngine.h"
#include <atomic>

class TimelineProcessor : public juce::AudioProcessor {
public:
    TimelineProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "timeline"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 32; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Custom"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    void pattern(int);
    float value(const juce::String& id) const { return state.getRawParameterValue(id)->load(); }
    void setValue(const juce::String&, float);
    std::array<float,17> curve() const;
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> displayPhase{0}, meter{0};
    std::atomic<double> displayBpm{120};
    std::atomic<bool> trigger{false};
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    timeline::TimeEngine engine;
    std::array<std::atomic<float>*,17> curveParameters{};
    std::array<std::atomic<float>*,7> controls{};
};
