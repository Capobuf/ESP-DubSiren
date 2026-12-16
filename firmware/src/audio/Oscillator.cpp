#include "Oscillator.h"

#include <Arduino.h>
#include <math.h>

#include "AnalogDsp.h"
#include "DspUtils.h"
#include "PerformanceConfig.h"

namespace {

using namespace PerformanceConfig;

float clampCutoff(float cutoff, float sampleRate) {
    const float maximum = sampleRate * 0.40f;
    return cutoff < 70.0f ? 70.0f : (cutoff > maximum ? maximum : cutoff);
}

}  // namespace

Oscillator::Oscillator() : phase_(0.0f) {}

IRAM_ATTR float Oscillator::next(SirenMode mode, float frequencyHz, float modulation,
                       float envelopeLevel, bool lfoGate, float sampleRate) {
    const float output = renderVoice(mode, frequencyHz, modulation,
                                     envelopeLevel, lfoGate, sampleRate);
    advance(frequencyHz / sampleRate);
    return output;
}

IRAM_ATTR float Oscillator::nextTransition(SirenMode from, SirenMode to, float mix,
                                 float frequencyHz, float modulation,
                                 float envelopeLevel, bool lfoGate,
                                 float sampleRate) {
    const float oldVoice = renderVoice(from, frequencyHz, modulation,
                                      envelopeLevel, lfoGate, sampleRate);
    const float newVoice = renderVoice(to, frequencyHz, modulation,
                                      envelopeLevel, lfoGate, sampleRate);
    advance(frequencyHz / sampleRate);
    return oldVoice + (newVoice - oldVoice) * mix;
}

IRAM_ATTR float Oscillator::nextSyndrum(SyndrumWave wave, float frequencyHz,
                              float sampleRate) {
    const float increment = frequencyHz / sampleRate;
    float output = 0.0f;
    if (wave == SyndrumWave::Sine) {
        output = sinf(phase_ * kTwoPi);
    } else {
        output = bandLimitedPulse(phase_, increment, 0.5f) * 0.72f;
    }
    advance(increment);
    return output;
}

IRAM_ATTR float Oscillator::renderVoice(SirenMode mode, float frequencyHz,
                              float modulation, float envelopeLevel,
                              bool lfoGate, float sampleRate) {
    const float increment = frequencyHz / sampleRate;
    float output;
    if (mode == SirenMode::Lickshot) {
        output = nextLickshot(frequencyHz, modulation, envelopeLevel, increment,
                              sampleRate);
    } else if (mode == SirenMode::Sonar) {
        output = nextSonar(lfoGate, sampleRate);
    } else if (mode == SirenMode::Sine2) {
        output = nextSine2(frequencyHz, modulation, envelopeLevel, increment,
                           sampleRate);
    } else if (mode == SirenMode::TestTone) {
        output = nextTestTone(frequencyHz, envelopeLevel, lfoGate, increment,
                              sampleRate);
    } else if (mode == SirenMode::Square) {
        output = nextSquare(frequencyHz, modulation, envelopeLevel, increment,
                            sampleRate);
    } else {
        output = 0.0f;  // Syndrum and Gunshot have their own renderers.
    }

    return output;
}

IRAM_ATTR void Oscillator::advance(float increment) {
    phase_ += increment;
    if (phase_ >= 1.0f) {
        phase_ -= floorf(phase_);
    }
}

IRAM_ATTR float Oscillator::nextSine2(float frequencyHz, float modulation,
                            float, float phaseIncrement,
                            float sampleRate) {
    VoiceState &state = voices_[static_cast<int>(SirenMode::Sine2)];
    float duty = kSine2Voicing.duty +
                 modulation * kSine2Voicing.dutyModAmount;
    duty = duty < kSine2MinimumDuty
               ? kSine2MinimumDuty
               : (duty > kSine2MaximumDuty ? kSine2MaximumDuty : duty);
    float value = bandLimitedPulse(phase_, phaseIncrement, duty);
    const float targetCutoff = clampCutoff(
        frequencyHz * kSine2Voicing.harmonicFactor, sampleRate);
    const float cutoffSmoothing = 1.0f / (0.004f * sampleRate);
    state.smoothedCutoff +=
        (targetCutoff - state.smoothedCutoff) * cutoffSmoothing;
    if (state.cutoffUpdateCountdown == 0) {
        state.filters[0].setCutoff(state.smoothedCutoff, sampleRate);
        state.cutoffUpdateCountdown = 15;
    } else {
        --state.cutoffUpdateCountdown;
    }
    value = state.filters[0].process(value);
    value = analogSaturate(value, kSine2Voicing.drive,
                           kSine2Voicing.asymmetry);
    return state.dcBlocker.process(value) * kSine2Voicing.outputGain;
}

IRAM_ATTR float Oscillator::nextTestTone(float, float, bool lfoGate, float, float sampleRate) {
    return sinf(phase_ * kTwoPi) * PerformanceConfig::kTestGain *
           testGate_.nextGate(lfoGate, sampleRate);
}

IRAM_ATTR float Oscillator::nextSquare(float frequencyHz, float modulation,
                             float envelopeLevel, float phaseIncrement,
                             float sampleRate) {
    VoiceState &state = voices_[static_cast<int>(SirenMode::Square)];
    const float duty =
        kSquareVoicing.duty + modulation * kSquareVoicing.dutyModAmount;
    float value = bandLimitedPulse(phase_, phaseIncrement, duty);
    const float envelopeFactor = 0.97f + 0.03f * envelopeLevel;
    const float targetCutoff = clampCutoff(
        frequencyHz * kSquareVoicing.harmonicFactor * envelopeFactor,
        sampleRate);
    const float cutoffSmoothing = 1.0f / (0.003f * sampleRate);
    state.smoothedCutoff +=
        (targetCutoff - state.smoothedCutoff) * cutoffSmoothing;
    if (state.cutoffUpdateCountdown == 0) {
        state.filters[0].setCutoff(state.smoothedCutoff, sampleRate);
        state.cutoffUpdateCountdown = 15;
    } else {
        --state.cutoffUpdateCountdown;
    }
    value = state.filters[0].process(value);
    value = analogSaturate(value, kSquareVoicing.drive,
                           kSquareVoicing.asymmetry);
    return state.dcBlocker.process(value) * kSquareVoicing.outputGain;
}

IRAM_ATTR float Oscillator::nextLickshot(float frequencyHz, float modulation,
                               float envelopeLevel, float phaseIncrement,
                               float sampleRate) {
    VoiceState &state = voices_[static_cast<int>(SirenMode::Lickshot)];
    const float duty = kLickshotVoicing.duty +
                       modulation * kLickshotVoicing.dutyModAmount;
    float value = bandLimitedPulse(phase_, phaseIncrement, duty);
    const float envelopeFactor = 0.96f + 0.04f * envelopeLevel;
    const float targetCutoff = clampCutoff(
        frequencyHz * kLickshotVoicing.harmonicFactor * envelopeFactor,
        sampleRate);
    const float cutoffSmoothing = 1.0f / (0.004f * sampleRate);
    state.smoothedCutoff +=
        (targetCutoff - state.smoothedCutoff) * cutoffSmoothing;
    if (state.cutoffUpdateCountdown == 0) {
        state.filters[0].setCutoff(state.smoothedCutoff, sampleRate);
        state.cutoffUpdateCountdown = 15;
    } else {
        --state.cutoffUpdateCountdown;
    }
    value = state.filters[0].process(value);
    value = analogSaturate(value, kLickshotVoicing.drive,
                           kLickshotVoicing.asymmetry);
    return state.dcBlocker.process(value) * kLickshotVoicing.outputGain;
}

IRAM_ATTR void Oscillator::resetSonarPulse() {
    sonarPing_.reset();
    sonarGate_ = Envelope();
    previousSonarGate_ = false;
}

IRAM_ATTR float Oscillator::nextSonar(bool lfoGate, float sampleRate) {
    if (lfoGate && !previousSonarGate_) sonarPing_.trigger();
    previousSonarGate_ = lfoGate;
    // A decaying ping on each rising LFO gate, with a finite gate for silent
    // gaps even at high rates and anti-click ramps at both edges.
    const float ping = sonarPing_.next(sonarPulseMs_, sampleRate);
    return sinf(phase_ * kTwoPi) * kSonarOutputGain * ping *
           sonarGate_.nextGate(lfoGate, sampleRate);
}
