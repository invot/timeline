#include "core/TimeEngine.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
void check(bool condition, const char* message)
{
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
bool near(float a, float b, float epsilon = 0.0001f) { return std::abs(a - b) < epsilon; }
std::vector<float> signal(int count)
{
    std::vector<float> x(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) x[static_cast<std::size_t>(i)] = 0.3f * std::sin(static_cast<float>(i) * 0.037f);
    return x;
}
}

int main()
{
    for (const double rate : { 8000.0, 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        timeline::TimeEngine engine;
        engine.prepare(rate);
        timeline::Settings settings;
        settings.smoothMs = 0.0f;
        auto x = signal(4096);
        auto original = x;
        engine.process(x.data(), nullptr, static_cast<int>(x.size()), settings, 0.0, true);
        check(x == original, "zero delay must be transparent at every sample rate");
        std::array<float, 17> curve;
        curve.fill(0.5f);
        engine.setCurve(curve);
        settings.mix = 0.0f;
        engine.reset();
        x = original;
        engine.process(x.data(), nullptr, static_cast<int>(x.size()), settings, -10.0, true);
        check(x == original, "dry mix must be transparent");
        check(engine.phase() >= 0.0f && engine.phase() < 1.0f, "negative PPQ phase wraps correctly");
    }

    timeline::Settings settings;
    settings.bpm = 120.0;
    settings.cycleBeats = 1.0;
    settings.smoothMs = 0.0f;
    timeline::TimeEngine delay;
    delay.prepare(8000.0);
    std::array<float, 17> curve;
    curve.fill(1.0e-20f);
    delay.setCurve(curve);
    float firstSample = 1.0f;
    delay.process(&firstSample, nullptr, 1, settings, 0.0, true);
    check(near(firstSample, 1.0f), "tiny positive delay at the ring boundary reads the current sample");
    delay.reset();

    curve.fill(0.25f); // 1000 samples at 8 kHz, 120 BPM, one beat
    delay.setCurve(curve);
    std::vector<float> left(3000, 0.0f), right(3000, 0.0f);
    left[0] = 1.0f; right[10] = -0.5f;
    delay.process(left.data(), right.data(), 3000, settings, 0.0, true);
    check(near(left[1000], 1.0f) && near(right[1010], -0.5f), "delay uses exact tempo length and independent channels");
    check(near(left[0], 0.0f) && near(right[0], 0.0f), "delay does not expose unwritten history");
    delay.reset();
    std::fill(left.begin(), left.end(), 0.0f);
    delay.process(left.data(), nullptr, 3000, settings, 0.0, true);
    check(std::all_of(left.begin(), left.end(), [](float v) { return v == 0.0f; }), "reset removes stale audio");

    // Read position = time - delay. A slope of two yields reverse playback.
    timeline::TimeEngine reverse;
    reverse.prepare(8000.0);
    for (int i = 0; i <= 16; ++i) curve[static_cast<std::size_t>(i)] = std::min(1.0f, static_cast<float>(i) / 8.0f);
    reverse.setCurve(curve);
    auto ramp = std::vector<float>(8000);
    for (int i = 0; i < 8000; ++i) ramp[static_cast<std::size_t>(i)] = static_cast<float>(i) / 8000.0f;
    reverse.process(ramp.data(), nullptr, 8000, settings, 0.0, true);
    check(ramp[4500] > ramp[4600] && ramp[4600] > ramp[4700], "delay slope two reverses source time");

    // A repeated saw-delay curve exercises loop discontinuities and read-head fades.
    for (int i = 0; i <= 16; ++i) curve[static_cast<std::size_t>(i)] = static_cast<float>(i % 4) / 16.0f;
    auto whole = signal(32000), blocks = whole;
    timeline::TimeEngine a, b;
    a.prepare(8000.0); b.prepare(8000.0);
    a.setCurve(curve); b.setCurve(curve);
    a.process(whole.data(), nullptr, static_cast<int>(whole.size()), settings, 0.0, true);
    for (int offset = 0; offset < static_cast<int>(blocks.size());)
    {
        const int count = std::min(137, static_cast<int>(blocks.size()) - offset);
        const double ppq = static_cast<double>(offset) / 4000.0;
        b.process(blocks.data() + offset, nullptr, count, settings, ppq, true);
        offset += count;
    }
    float difference = 0.0f;
    for (std::size_t i = 0; i < blocks.size(); ++i) difference = std::max(difference, std::abs(blocks[i] - whole[i]));
    check(difference < 0.0005f, "audio is invariant to host block boundaries");
    check(std::all_of(whole.begin(), whole.end(), [](float v) { return std::isfinite(v) && std::abs(v) < 0.31f; }), "stutter curves remain bounded");

    settings.midiTrigger = true;
    b.process(blocks.data(), nullptr, 100, settings, 31.0, true, true);
    check(near(b.phase(), 0.025f), "MIDI retrigger starts a fresh cycle independently of host PPQ");
    settings.midiTrigger = false;
    b.process(blocks.data(), nullptr, 100, settings, 10.5, true);
    check(near(b.phase(), 0.525f), "host seek aligns phase immediately");
    settings.bpm = std::numeric_limits<double>::quiet_NaN();
    settings.depth = std::numeric_limits<float>::infinity();
    settings.cycleBeats = 64.0;
    settings.outputDb = std::numeric_limits<float>::quiet_NaN();
    curve.fill(std::numeric_limits<float>::quiet_NaN());
    b.setCurve(curve);
    blocks[0] = std::numeric_limits<float>::quiet_NaN();
    b.process(blocks.data(), nullptr, 100, settings, std::numeric_limits<double>::quiet_NaN(), true);
    check(std::all_of(blocks.begin(), blocks.begin() + 100, [](float v) { return std::isfinite(v); }), "nonfinite settings and samples cannot poison the delay");
    check(std::isfinite(b.phase()), "nonfinite host PPQ cannot poison phase");
    std::cout << "Timeline DSP tests passed\n";
}
