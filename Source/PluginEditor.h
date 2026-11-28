#pragma once
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class TimelineEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit TimelineEditor(TimelineProcessor&);
    ~TimelineEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class CurveView;
    class Theme;
    void timerCallback() override;
    TimelineProcessor& processor;
    std::unique_ptr<Theme> theme;
    std::unique_ptr<CurveView> graph;
    juce::ComboBox length;
    juce::ToggleButton midi{"MIDI retrigger"};
    juce::TextButton retrigger{"Restart"};
    std::array<juce::TextButton,6> patterns;
    std::array<juce::Slider,5> sliders;
    std::array<juce::Label,5> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lengthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> midiAttachment;
};
