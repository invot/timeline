#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include <cmath>
#include <cstdio>
#include <memory>

namespace {
int failures = 0;
void check(bool condition, const char* description) {
    std::fprintf(stderr, "%s %s\n", condition ? "[ok]" : "[FAIL]", description);
    if (!condition) ++failures;
}
void render(TimelineProcessor& processor, int channels) {
    constexpr double sampleRate = 48000;
    constexpr int blockSize = 512;
    processor.setPlayConfigDetails(channels, channels, sampleRate, blockSize);
    processor.prepareToPlay(sampleRate, blockSize);
    juce::AudioBuffer<float> audio(channels, blockSize);
    juce::MidiBuffer midi;
    bool finite = true;
    float peak = 0;
    for (int block = 0; block < 100; ++block) {
        for (int channel = 0; channel < channels; ++channel)
            for (int i = 0; i < blockSize; ++i)
                audio.setSample(channel, i, 0.25f * std::sin(float((block * blockSize + i) * 440.0 * 6.283185307 / sampleRate)));
        if (block == 50) midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 127);
        processor.processBlock(audio, midi);
        for (int channel = 0; channel < channels; ++channel)
            for (int i = 0; i < blockSize; ++i) {
                const float sample = audio.getSample(channel, i);
                finite = finite && std::isfinite(sample);
                peak = std::max(peak, std::abs(sample));
            }
    }
    check(finite, channels == 1 ? "mono output is finite" : "stereo output is finite");
    check(peak > 0.001f && peak < 2.0f, "output remains audible and bounded");
    processor.releaseResources();
}
bool saveSnapshot(juce::AudioProcessorEditor& editor, const juce::File& file) {
    file.getParentDirectory().createDirectory();
    const auto image = editor.createComponentSnapshot(editor.getLocalBounds());
    file.deleteFile();
    juce::FileOutputStream stream(file);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream);
}
struct StartingPoint {
    const char* name;
    int pattern;
};
// A few distinctive curve shapes for the README gallery; names match the editor buttons.
constexpr StartingPoint startingPoints[]{{ "clean", 0 }, { "freeze", 2 }, { "reverse", 3 }, { "tape-stop", 4 }};
}
int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI initialise;
    TimelineProcessor processor;
    processor.pattern(2);
    processor.setValue("mix", 0.73f);
    processor.setValue("depth", 0.63f);
    processor.setValue("midi", 1.0f);
    const auto curve = processor.curve();
    juce::MemoryBlock state;
    processor.getStateInformation(state);
    check(state.getSize() > 0, "state serialization produces data");
    processor.pattern(0);
    processor.setValue("mix", 0.1f);
    processor.setStateInformation(state.getData(), int(state.getSize()));
    check(std::abs(processor.value("mix") - 0.73f) < 0.0001f, "mix survives state round trip");
    check(processor.curve() == curve, "curve survives state round trip");
    render(processor, 1);
    render(processor, 2);
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    check(editor != nullptr && editor->getWidth() > 0 && editor->getHeight() > 0, "editor creates at a usable size");
    juce::File snapshotFile, snapshotDir;
    for (int i = 1; i < argc; ++i) {
        const juce::String arg(argv[i]);
        if (arg == "--snapshot" && i + 1 < argc) snapshotFile = juce::File(juce::String::fromUTF8(argv[++i]));
        else if (arg == "--snapshot-dir" && i + 1 < argc) snapshotDir = juce::File(juce::String::fromUTF8(argv[++i]));
    }
    if (snapshotFile != juce::File{}) check(saveSnapshot(*editor, snapshotFile), "editor snapshot saved");
    if (snapshotDir != juce::File{}) {
        for (const auto& point : startingPoints) {
            processor.pattern(point.pattern);
            editor->repaint();
            const auto file = snapshotDir.getChildFile(juce::String("timeline-") + point.name + ".png");
            const juce::String description = juce::String("starting pattern snapshot saved: ") + point.name;
            check(saveSnapshot(*editor, file), description.toRawUTF8());
        }
    }
    std::fprintf(stderr, "%d smoke check failures\n", failures);
    return failures == 0 ? 0 : 1;
}
