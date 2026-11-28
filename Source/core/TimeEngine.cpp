#include "TimeEngine.h"
#include <algorithm>
#include <cmath>

namespace timeline
{
namespace
{
double bounded(double value, double fallback, double lo, double hi)
{
    return std::clamp(std::isfinite(value) ? value : fallback, lo, hi);
}
double wrap(double p) { return p - std::floor(p); }
float safeSample(float x) { return std::isfinite(x) && std::abs(x) >= 1.0e-30f ? x : 0.0f; }
}

void TimeEngine::prepare(double sampleRate)
{
    rate = bounded(sampleRate, 44100.0, 8000.0, 384000.0);
    const auto size = static_cast<std::size_t>(std::ceil(rate * 32.0)) + 4;
    for (auto& channel : history) channel.assign(size, 0.0f);
    fadeLength = std::max(1, static_cast<int>(rate * 0.004));
    reset();
}

void TimeEngine::reset()
{
    writeIndex = samplesWritten = 0;
    runningPhase = delayNow = oldDelay = previousTarget = previousStep = 0.0;
    mixNow = gainNow = 1.0f;
    fadeRemaining = 0;
    initialised = false;
    displayedPhase.store(0.0f, std::memory_order_relaxed);
}

void TimeEngine::setCurve(const std::array<float, 17>& values)
{
    for (std::size_t i = 0; i < curve.size(); ++i)
        curve[i] = static_cast<float>(bounded(values[i], 0.0, 0.0, 1.0));
}

double TimeEngine::curveAt(double p) const noexcept
{
    const double index = wrap(p) * 16.0;
    const auto i = static_cast<std::size_t>(index);
    return curve[i] + (curve[i + 1] - curve[i]) * (index - static_cast<double>(i));
}

float TimeEngine::read(std::size_t channel, double delay) const noexcept
{
    const auto size = history[channel].size();
    delay = std::clamp(delay, 0.0, static_cast<double>(size - 3));
    const auto whole = static_cast<std::size_t>(delay);
    if (whole >= samplesWritten) return 0.0f;

    const auto newer = (writeIndex + size - whole) % size;
    const auto older = newer == 0 ? size - 1 : newer - 1;
    const auto fraction = static_cast<float>(delay - static_cast<double>(whole));
    const float olderSample = whole + 1 < samplesWritten ? history[channel][older] : 0.0f;
    return history[channel][newer] * (1.0f - fraction) + olderSample * fraction;
}

void TimeEngine::process(float* left, float* right, int count, const Settings& s,
                         double ppq, bool hostPlaying, bool retrigger)
{
    if (left == nullptr || count <= 0 || history[0].empty()) return;
    const double bpm = bounded(s.bpm, 120.0, 20.0, 999.0);
    const double beats = std::max(std::isfinite(s.cycleBeats) ? s.cycleBeats : 4.0, 0.0625);
    const double cycleSamples = rate * 60.0 * beats / bpm;
    const double delayRange = std::min(cycleSamples, static_cast<double>(history[0].size() - 3));
    const double depth = bounded(s.depth, 1.0, 0.0, 1.0);
    const float mixTarget = static_cast<float>(bounded(s.mix, 1.0, 0.0, 1.0));
    const float gainTarget = static_cast<float>(std::pow(10.0, bounded(s.outputDb, 0.0, -60.0, 12.0) / 20.0));
    const double smoothMs = bounded(s.smoothMs, 4.0, 0.0, 100.0);
    const double slew = smoothMs <= 0.0 ? 1.0 : 1.0 - std::exp(-1.0 / (rate * smoothMs * 0.001));
    const float gainSlew = static_cast<float>(1.0 - std::exp(-1.0 / (rate * 0.005)));
    if (retrigger) runningPhase = 0.0;
    if (hostPlaying && !s.midiTrigger && std::isfinite(ppq)) runningPhase = wrap(std::fmod(ppq, beats) / beats);
    if (!initialised) { mixNow = mixTarget; gainNow = gainTarget; }

    for (int sample = 0; sample < count; ++sample)
    {
        const float dryL = safeSample(left[sample]);
        const float dryR = right != nullptr ? safeSample(right[sample]) : dryL;
        history[0][writeIndex] = dryL;
        history[1][writeIndex] = dryR;
        if (samplesWritten < history[0].size()) ++samplesWritten;
        const double target = curveAt(runningPhase) * depth * delayRange;
        const double step = target - previousTarget;
        if (!initialised)
        {
            delayNow = target;
            previousStep = 0.0;
            initialised = true;
        }
        else if (fadeRemaining == 0 && std::abs(step - previousStep) > 32.0)
        {
            // Keep the outgoing voice moving at its preceding speed while the new
            // read head fades in. This bounds clicks at loop wraps and edited steps.
            oldDelay = delayNow;
            delayNow = target;
            fadeRemaining = fadeLength;
        }
        delayNow += (target - delayNow) * slew;
        float wetL = read(0, delayNow), wetR = read(1, delayNow);
        if (fadeRemaining > 0)
        {
            const float blend = 1.0f - static_cast<float>(fadeRemaining) / static_cast<float>(fadeLength);
            wetL = read(0, oldDelay) * (1.0f - blend) + wetL * blend;
            wetR = read(1, oldDelay) * (1.0f - blend) + wetR * blend;
            oldDelay = std::clamp(oldDelay + previousStep, 0.0, delayRange);
            --fadeRemaining;
        }
        mixNow += (mixTarget - mixNow) * gainSlew;
        gainNow += (gainTarget - gainNow) * gainSlew;
        left[sample] = safeSample((dryL + mixNow * (wetL - dryL)) * gainNow);
        if (right != nullptr) right[sample] = safeSample((dryR + mixNow * (wetR - dryR)) * gainNow);
        writeIndex = (writeIndex + 1) % history[0].size();
        runningPhase = wrap(runningPhase + 1.0 / cycleSamples);
        if (fadeRemaining == 0) previousStep = std::clamp(step, -8.0, 8.0);
        previousTarget = target;
    }
    displayedPhase.store(static_cast<float>(runningPhase), std::memory_order_relaxed);
}
}
