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
struct TestPlayHead : juce::AudioPlayHead {
    PositionInfo position;
    juce::Optional<PositionInfo> getPosition() const override { return position; }
};
void checkResetAndTiming() {
    constexpr double sampleRate = 8000.0;
    constexpr int blockSize = 1000;
    TestPlayHead playHead;
    TimelineProcessor processor;
    processor.setPlayConfigDetails(1, 1, sampleRate, blockSize);
    processor.prepareToPlay(sampleRate, blockSize);
    juce::AudioBuffer<float> audio(1, blockSize);
    juce::MidiBuffer midi;

    processor.setValue("length", 2.0f); // Quarter note, 4000 samples at 120 BPM.
    for (int point = 0; point < 17; ++point)
        processor.setValue("point" + juce::String(point), 0.25f);
    audio.clear();
    audio.setSample(0, 0, 1.0f);
    processor.processBlock(audio, midi);
    processor.reset();
    audio.clear();
    processor.processBlock(audio, midi);
    check(audio.getMagnitude(0, blockSize) == 0.0f, "processor reset silences the pending delay tail");

    processor.setPlayHead(&playHead);
    playHead.position.setBpm(120.0);
    playHead.position.setIsPlaying(true);
    playHead.position.setTimeSignature(juce::AudioPlayHead::TimeSignature{3, 4});
    playHead.position.setPpqPositionOfLastBarStart(7.0);
    playHead.position.setPpqPosition(7.0);
    playHead.position.setBarCount(2); // The first bar was 4/4, followed by 3/4.
    processor.setValue("length", 4.0f);
    audio.setSize(1, 1);
    audio.clear();
    processor.processBlock(audio, midi);
    check(std::abs(processor.displayPhase.load() - 1.0 / 12000.0) < 1.0e-6,
          "one-bar cycle follows the host bar start in 3/4");

    processor.setValue("length", 6.0f);
    processor.processBlock(audio, midi);
    check(std::abs(processor.displayPhase.load() - (0.5 + 1.0 / 48000.0)) < 1.0e-6,
          "four-bar cycle follows the host bar count across a meter change");

    processor.setValue("length", 5.0f);
    playHead.position.setTimeSignature(juce::AudioPlayHead::TimeSignature{7, 8});
    playHead.position.setPpqPositionOfLastBarStart(10.5);
    playHead.position.setPpqPosition(10.5);
    playHead.position.setBarCount(juce::nullopt);
    processor.processBlock(audio, midi);
    check(std::abs(processor.displayPhase.load() - (0.5 + 1.0 / 28000.0)) < 1.0e-6,
          "two-bar cycle uses 7/8 meter when the host omits its bar count");

    processor.setValue("length", 4.0f);
    playHead.position.setTimeSignature(juce::nullopt);
    playHead.position.setPpqPosition(4.0);
    processor.processBlock(audio, midi);
    check(std::abs(processor.displayPhase.load() - 1.0 / 16000.0) < 1.0e-6,
          "one-bar cycle defaults to four quarter notes without host meter");

    processor.setPlayHead(nullptr);
    processor.reset();
    processor.setValue("length", 2.0f);
    processor.setValue("midi", 1.0f);
    audio.setSize(1, 128);
    audio.clear();
    const juce::uint8 sysExData[24]{};
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 64);
    midi.addEvent(juce::MidiMessage::createSysExMessage(sysExData, sizeof(sysExData)), 80);
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.0f), 96);
    processor.processBlock(audio, midi);
    check(std::abs(processor.displayPhase.load() - 64.0 / 4000.0) < 1.0e-6,
          "MIDI retriggers at the note-on offset and ignores SysEx and zero velocity");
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
    checkResetAndTiming();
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
