#pragma once

#include <Arduino.h>
#include "CommandParser.h"

// The panel ADC after averaging, shared with the app (app/native/siren_core.cpp),
// which feeds it the millivolts of its on-screen pots. Channels are the mux
// inputs: 0..5 the pots, 6 the rear Master.
namespace PanelAdc {
constexpr unsigned kChannels = 7;
constexpr unsigned kMasterChannel = 6;
// Measured on the first assembled PCB with the knobs still: single reads
// swing up to 27 mV peak-to-peak, the mean of 16 stays within 5 mV.
constexpr int kThresholdMv = 8;
// The travel that every PCB covers from stop to stop, each part at the worst of
// its tolerance (datasheets): pot +/-20 % with 1 % left at the stops, 4.7k and
// 3.3 V +/-1 %, calibrated ADC +/-50 mV, then the threshold above. A nominal
// pot reaches the ends about 10 degrees before the left stop and 27 before the
// right one (36 the Master).
constexpr float kMinimumMv = 86.0f;
inline float maximumMv(unsigned channel) {
    return channel == kMasterChannel ? 1971.0f : 2436.0f;
}
// Passes a reading on to the controller once it has moved the threshold away
// from `last`, the reading passed on before (negative: none yet).
inline void report(CommandParser &parser, unsigned channel, int millivolts, int &last) {
    if (last >= 0 && abs(millivolts - last) < kThresholdMv) return;
    last = millivolts;
    const float position = fminf(1.0f, fmaxf(0.0f,
        (millivolts - kMinimumMv) / (maximumMv(channel) - kMinimumMv)));
    if (channel == kMasterChannel) parser.setPhysicalMaster(position);
    else parser.setPhysicalPot(channel + 1, position);
}
}  // namespace PanelAdc

// Native GPIO/ADC/PCNT adapter for the saved schematic, enabled explicitly.
class PanelInputs {
public:
    PanelInputs(ControlStore &controls, CommandParser &parser)
        : controls_(controls), parser_(parser) {}
    bool begin();
    void poll();
    bool ready() const { return ready_; }
    uint32_t maximumPollGapUs() const { return maximumPollGapUs_; }
private:
    struct Button { bool raw = false, stable = false, armed = false; uint32_t changed = 0; };
    ControlStore &controls_;
    CommandParser &parser_;
    Button buttons_[5];
    bool ready_ = false;
    unsigned channel_ = PanelAdc::kMasterChannel;
    uint32_t selectedAt_ = 0, lastPoll_ = 0, maximumPollGapUs_ = 0;
    int lastMillivolts_[PanelAdc::kChannels] = {-1, -1, -1, -1, -1, -1, -1};
    int16_t previousEncoderCount_ = 0;
    int encoderRemainder_ = 0;
    void selectChannel(unsigned channel);
};
