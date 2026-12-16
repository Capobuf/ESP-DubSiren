#pragma once

#include <Arduino.h>
#include "audio/PerformanceConfig.h"
#include "Tempo.h"

enum class SirenMode {
    Sine1,
    Sine2,
    TestTone,
    Square,
    Lickshot,
    Sonar,
    Syndrum,
    Gunshot,
    Saw,
    Triangle,
    Count,
};

// ShotRoll is the live LICKSHOT: a full hit, repeated at Rate while held.
enum class LickshotArticulation { Legacy, Shot, Roll, Horn, ShotRoll };

enum class SyndrumWave {
    Sine,
    Triangle,
    Square,
};

enum class LfoShape {
    Classic,
    Triangle,
    Square,
    SawUp,
    SawDown,
    AsymUp,
    AsymDown,
    Pulse25,
    Pulse75,
    Manual,
};

enum class ClassicPitch { Low, Mid, High };
enum class ClassicModulation { Slow, Medium, Fast, Manual };

struct SoundState {
    SirenMode mode = SirenMode::Sine2;
    float tuneHz = PerformanceConfig::kClassicPitchHz[1];
    LfoShape lfoShape = LfoShape::Classic;
    float lfoRateHz = PerformanceConfig::kClassicRateHz[1];
    float lfoDepthOctaves = 1.0f;
    LickshotArticulation lickshotArticulation = LickshotArticulation::Legacy;
    float lickshotLengthMs = 150.0f;
    float lickshotPunchOctaves = 2.0f;
    float lickshotPitchMs = 70.0f;
    // Zero selects the short anti-click gate instead of an exponential tail.
    float decayMs = 0.0f;
    float dryToneHz = 19000.0f;
    float filterContourOctaves = 0.0f;
    float filterContourMs = 150.0f;
    float sweepAmount = 0.0f;
    float sweepMs = 650.0f;
    SyndrumWave syndrumWave = SyndrumWave::Sine;
    float syndrumSweepOctaves = 2.0f;
    // The P3 characters without an older field: SIREN RANGE, TWO TONE
    // INTERVAL, SONAR LENGTH.
    float sirenRangeOctaves = PerformanceConfig::kSirenRangeOctaves;
    float twoToneIntervalSemitones = PerformanceConfig::kTwoToneIntervalSemitones;
    float sonarPulseMs = PerformanceConfig::kSonarPulseDecayMs;
    uint8_t modulationEnabled = 1;
    uint8_t retrigger = 0;
};

struct ActivationEvent : SoundState {
    uint32_t timestampUs = 0;
};

constexpr unsigned kActivationEventCapacity = 8;

struct ControlState : SoundState {
    TempoState tempo;
    ClassicPitch classicPitch = ClassicPitch::Mid;
    ClassicModulation classicModulation = ClassicModulation::Medium;
    float pitchPosition = 0.5f;
    float ratePosition = 0.375f;
    bool pitchZonesActive = true;
    bool rateZonesActive = true;
    bool trigger = false;
    uint32_t activationSequence = 0;
    ActivationEvent activationEvents[kActivationEventCapacity];
    bool hold = false;
    bool modUp = false;
    bool modDown = false;
    // Pad held + encoder: x1/2, x1 or x2 on the cadence, free or synced, while held.
    float rateScale = 1.0f;
    float delayMs = 360.0f;
    float feedback = 0.62f;
    float echoLevel = 0.45f;
    float echoColor = 0.0f;
    float highPassHz = 60.0f;
    float lowPassHz = 7000.0f;
    float echoFilterPosition = 0.0f;
    bool echoFilterFlat = true;
    bool echoCut = false;
    bool echoSpin = false;
    bool echoLoop = false;
    float masterVolume = 0.50f;
};

inline bool liveLickshot(const SoundState &state) {
    return state.mode == SirenMode::Lickshot &&
           state.lickshotArticulation == LickshotArticulation::ShotRoll;
}

// Sonar (one ping per cycle) and the live LICKSHOT (one hit per cycle) use
// Rate as a cadence: they have no MANUAL.
inline bool rateIsCadence(const SoundState &state) {
    return state.mode == SirenMode::Sonar || liveLickshot(state);
}

// The pitch a voice plays for the Pitch value: the live LICKSHOT lands lower.
inline float voiceTuneHz(const SoundState &state) {
    return liveLickshot(state) ? state.tuneHz * PerformanceConfig::kLickshotPitchRatio
                               : state.tuneHz;
}

// The MANUAL position of a zoned Rate control overrides the stored shape.
inline LfoShape effectiveLfoShape(const ControlState &state) {
    const LfoShape shape = state.rateZonesActive && !state.tempo.lfoSync &&
           state.classicModulation == ClassicModulation::Manual
        ? LfoShape::Manual : state.lfoShape;
    // The MANUAL zone leaves a cadence at the last rate; a stored MANUAL
    // shape becomes SIREN.
    if (rateIsCadence(state) && shape == LfoShape::Manual)
        return state.lfoShape == LfoShape::Manual ? LfoShape::Classic : state.lfoShape;
    return shape;
}

// SIREN and MANUAL share the capacitor-like pitch model instead of Depth.
inline bool sirenShape(LfoShape shape) {
    return shape == LfoShape::Classic || shape == LfoShape::Manual;
}

inline bool tempoLfoActive(const ControlState &state) {
    if (state.mode == SirenMode::Gunshot || state.mode == SirenMode::Syndrum) return false;
    if (state.mode == SirenMode::Lickshot && state.lickshotArticulation != LickshotArticulation::Legacy)
        return state.lickshotArticulation == LickshotArticulation::Roll ||
               state.lickshotArticulation == LickshotArticulation::ShotRoll;
    // Sonar pings at Rate also with pitch modulation off, and is never manual.
    if (state.mode == SirenMode::Sonar) return true;
    return state.modulationEnabled && state.lfoShape != LfoShape::Manual;
}

inline const char *pitchName(ClassicPitch pitch) {
    static const char *names[] = {"LOW", "MID", "HIGH"};
    return names[static_cast<unsigned>(pitch)];
}

// Zones of a zoned Rate control: SLOW, MID, FAST and, except for a cadence
// that is never manual, MANUAL.
inline int rateZoneCount(const ControlState &state) {
    return rateIsCadence(state) ? 3 : 4;
}

inline const char *rateName(ClassicModulation rate) {
    static const char *names[] = {"SLOW", "MID", "FAST", "MANUAL"};
    return names[static_cast<unsigned>(rate)];
}

inline const char *modeName(SirenMode mode) {
    static const char *names[] = {"SINE 1", "SIREN", "TEST TONE", "SQUARE",
        "LICKSHOT", "SONAR", "SYNDRUM", "GUNSHOT", "SAW", "TRIANGLE"};
    return names[static_cast<unsigned>(mode)];
}

inline void recordActivation(ControlState &state, uint32_t timestampUs = micros()) {
    ActivationEvent &event = state.activationEvents[
        state.activationSequence % kActivationEventCapacity];
    static_cast<SoundState &>(event) = state;
    event.timestampUs = timestampUs;
    ++state.activationSequence;
}

class ControlStore {
public:
    ControlStore() : mutex_(xSemaphoreCreateMutex()) {}

    ~ControlStore() {
        if (mutex_ != nullptr) {
            vSemaphoreDelete(mutex_);
        }
    }

    ControlState snapshot() const {
        ControlState copy;
        if (mutex_ != nullptr &&
            xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            copy = state_;
            xSemaphoreGive(mutex_);
        }
        return copy;
    }

    void set(const ControlState &state) {
        if (mutex_ != nullptr &&
            xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            state_ = state;
            xSemaphoreGive(mutex_);
        }
    }

private:
    mutable SemaphoreHandle_t mutex_;
    ControlState state_;
};
