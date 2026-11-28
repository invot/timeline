#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <vector>

namespace timeline
{
struct Settings
{
    double bpm = 120.0;
    double cycleBeats = 4.0;
    float depth = 1.0f, mix = 1.0f, smoothMs = 4.0f, outputDb = 0.0f;
    bool midiTrigger = false;
};

// Original variable-delay implementation. Curves describe delay, not source position:
// flat = unchanged speed; slope +1 = freeze; slope +2 = reverse (at full depth).
// The available history is 32 seconds. Long cycles are capped to that history.
// prepare() allocates; all other methods are allocation-free. Call setCurve on the
// audio thread (publish editor changes via a separate parameter/snapshot mechanism).
class TimeEngine
{
public:
    void prepare(double sampleRate);
    void reset();
    void setCurve(const std::array<float, 17>& delayNormalized);
    void process(float* left, float* right, int numSamples, const Settings& settings,
                 double ppq, bool hostPlaying, bool retrigger = false);
    float phase() const noexcept { return displayedPhase.load(std::memory_order_relaxed); }

private:
    float read(std::size_t channel, double delay) const noexcept;
    double curveAt(double phase) const noexcept;
    std::array<std::vector<float>, 2> history;
    std::array<float, 17> curve {};
    std::size_t writeIndex = 0, samplesWritten = 0;
    double rate = 44100.0, runningPhase = 0.0;
    double delayNow = 0.0, oldDelay = 0.0, previousTarget = 0.0, previousStep = 0.0;
    float mixNow = 1.0f, gainNow = 1.0f;
    int fadeRemaining = 0, fadeLength = 1;
    bool initialised = false;
    std::atomic<float> displayedPhase { 0.0f };
};
}
