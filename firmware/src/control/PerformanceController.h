#pragma once

#include <Arduino.h>

#include "ControlState.h"
#include "PanelSettings.h"

class PerformanceController {
public:
    static constexpr unsigned kDisplayWidth = 320;
    static constexpr unsigned kDisplayHeight = 172;
    // Key under the encoder: BACK while the menu is open.
    static constexpr unsigned kMenuBackButton = 4;

    enum class DisplayMode : uint8_t { Home, Menu };
    enum class MenuPage : uint8_t { Root, Setup, Sound, Mod, Echo, Tempo, Pot, Button, Reset, Other };

    // Legacy TRIGGER/HOLD/MOD/ECHO commands, kept separate so panel events
    // recomputing the gate from physical buttons do not cancel them.
    struct RemoteGates {
        bool trigger = false, hold = false, modUp = false, modDown = false,
             echoCut = false, echoSpin = false;
    };

    explicit PerformanceController(ControlStore &controls);
    static bool parseSound(const String &text, PanelSound &sound);
    static void applyEchoFilter(ControlState &state, float value);
    RemoteGates &remoteGates() { return remoteGates_; }
    void clearRemoteGates();

    void notifyControlsChanged() { changed(); }
    void notifyExternalChange();
    bool setPad(unsigned padNumber, bool pressed);
    bool setPot(unsigned potNumber, float position);
    // Rear Master: live; shows an overlay like the front pots.
    void setMaster(float position);
    bool tapTempo(uint32_t nowUs = micros());
    bool setTempoBpm(float bpm);
    bool setTempoSync(bool echo, bool sync);
    bool setTempoDivision(bool echo, TempoDivision division);
    void formatTempoStatus(char *buffer, unsigned size) const;
    void formatTempoJson(char *buffer, unsigned size) const;
    void setEncoderPressed(bool pressed, bool cancelClick = false);
    void rotateEncoder(int direction, uint32_t nowUs = micros());
    void resetMomentaries();

    bool savePad(unsigned padNumber);
    bool recallPad(unsigned padNumber);
    bool importPatch(unsigned padNumber, const SoundPatch &patch);
    bool patchDirty(unsigned padNumber) const;

    bool configurePotTarget(unsigned potNumber,
                            PotTarget target);
    bool configurePotMode(unsigned potNumber,
                          PotMode mode);
    bool configurePotRange(unsigned potNumber,
                           float minimum, float maximum);
    bool configurePotZones(unsigned potNumber,
                           float low, float middle, float high);
    bool configureButtonAction(unsigned buttonNumber,
                               ButtonAction action);
    bool configureButtonSound(unsigned buttonNumber,
                              PanelSound sound, unsigned variant, bool latch);
    bool beginSettingsTransaction();
    bool commitSettingsTransaction();
    void cancelSettingsTransaction();
    bool rejectSettingsChange();
    bool applySettings(const PanelSettings &settings);
    void resetDefaults();

    const PanelSettings &settings() const { return settings_; }
    unsigned settingsRevision() const { return settingsRevision_; }
    void setPersistenceStatus(const char *status);
    const char *persistenceStatus() const { return persistenceStatus_; }

    unsigned revision() const { return revision_; }
    unsigned menuRevision() const { return menuRevision_; }
    unsigned selectedPad() const { return selectedPad_ + 1; }
    unsigned currentPad() const { return currentPad_ + 1; }
    int activePad() const { return activePad_ < 0 ? 0 : activePad_ + 1; }
    const char *padSoundName(unsigned padNumber) const;
    const char *padVariantName(unsigned padNumber) const;
    // One-line name of a pad's sound, as shown on its key and in the menu.
    const char *padVoiceName(unsigned padNumber) const;
    unsigned padVariant(unsigned padNumber) const;
    bool padHold(unsigned padNumber) const;
    bool padHoldSupported(unsigned padNumber) const;
    const char *buttonActionNameFor(unsigned buttonNumber) const;
    // True when the selected button plays its own sound, not the Trigger voice.
    bool selectedIsPad() const;
    const char *voiceName() const;
    DisplayMode displayMode() const { return displayMode_; }
    const char *displayModeName() const;
    const char *menuTitle() const;
    const char *menuFooter() const;
    unsigned menuIndex() const { return menuIndex_; }
    bool menuEditing() const { return menuEditing_; }
    // MENU > COMANDI is drawn as the Home map; title and footer fill its banner.
    bool controlsMap() const {
        return displayMode_ == DisplayMode::Menu && menuPage_ == MenuPage::Setup;
    }
    // Selected cell of the map: 1..6 a pot, 7..10 a key, 11 ESCI.
    unsigned mapControl() const;
    unsigned menuItemCount() const;
    const char *menuItemKey(unsigned index) const;
    const char *menuItemLabel(unsigned index) const;
    const char *menuItemValue(unsigned index) const;
    const char *overlayTitle() const { return overlayTitle_; }
    const char *overlayValue() const { return overlayValue_; }
    // Pot (1..6) that produced the current overlay, 0 for any other source.
    unsigned overlayPot() const { return overlayTitle_[0] ? overlayPot_ : 0; }
    // Display helpers: physical input state and a pot's target position 0..1.
    bool buttonDown(unsigned buttonNumber) const;
    bool encoderPressed() const { return encoderPressed_; }
    // Key (1..4) locked on by the Hold gesture, 0 if none: it shows a padlock.
    unsigned lockedButton() const;
    // Mod Up only acts in MANUAL; with any other shape its key taps the tempo.
    bool modUpTaps() const;
    float potValueNormalized(unsigned potNumber) const;
    // What a pot has opened of its travel, 0..1: a whole step per zone or
    // division, from the centre outwards if bipolar. False without a function.
    bool potFill(unsigned potNumber, float &from, float &to) const;
    // What a pot does now: its assignment, or its stand-in for the current sound.
    PotConfig potConfig(unsigned potNumber) const;
    float classicPitchHz(unsigned index) const;
    float classicRateHz(unsigned index) const;
    void formatCurrentValue(PotTarget target, char *buffer,
                            unsigned size) const;

private:
    enum class Row : uint8_t {
        ResetDefaults, Back,
        Pot1, Pot2, Pot3, Pot4, Pot5, Pot6, Function, Mode, AllModes,
        Low, Middle, High, Minimum, Maximum,
        Button1, Button2, Button3, Button4, Action, Sound, Latch,
        Confirm,
        SoundPage, ModPage, EchoPage, TempoPage, SetupPage, OtherPage, SelectedPad, Voice,
        Tune, Rate, Depth, Decay, Sweep, SweepTime, DrumSweep,
        Length, Punch, PitchTime, Tone, Contour, ContourTime,
        Shape, Modulation, Retrigger, ClassicRate,
        EchoLevel, EchoTime, Feedback, Filter, Color, Loop, SavePatch, RecallPatch,
        Bpm, EchoSync, LfoSync, EchoDivision, LfoDivision,

    };
    struct MenuRowView {
        Row row;
        const char *key;
        const char *label;
        char value[32];
    };

    void applySound(ControlState &state, unsigned buttonIndex, bool activate);
    void applyVoice(ControlState &state, PanelSound sound, unsigned variant);
    void stepVoice(ControlState &state, int direction);
    PotConfig effectivePot(const PotConfig &config, const ControlState &state) const;
    // Count: every pot of the voice (not the echo); otherwise that target only.
    void reapplyPots(ControlState &state, PotTarget only = PotTarget::Count);
    void syncZoneValues(ControlState &state) const;
    void updateGate(ControlState &state);
    int latestPressedSoundButton() const;
    bool isRelevantButton(unsigned index) const;
    bool anyRelevantButtonDown() const;
    bool leverAvailable(const ControlState &state) const;
    void setLock(bool on, int button);
    int latestPressedRelevantButton() const;
    void openMenu();
    void pressMenuItem();
    void leaveMenuPage();
    void menuBack();
    void editMenuItem(Row item, int direction);
    static float *soundValue(ControlState &state, Row row, float &minimum, float &maximum, float &step);
    void addSoundValue(const ControlState &state, Row row, const char *key, const char *label, const char *unit) const;
    void normalizeMenuIndex();
    void setMenuPage(MenuPage page);
    void rebuildMenuView() const;
    const char *rowHelp(Row row, const ControlState &state) const;
    void setPotMode(ControlState &state, unsigned index, PotMode mode);
    void applyPot(ControlState &state, unsigned index);
    void confirmPotFunction(Row row);
    int allPotsZoned() const;
    void addMenuRow(Row row, const char *key, const char *label,
                    const char *value = "") const;
    void commitSettingsChange();
    void updateZoneFlags(ControlState &state) const;
    // potNumber: the pot (1..6) the candidate reconfigures, 0 for none.
    void acceptSettingsCandidate(const PanelSettings &candidate, unsigned potNumber = 0);
    float currentTargetNormalized(const PotConfig &config,
                                  const ControlState &state) const;
    void applyPotValue(ControlState &state, const PotConfig &config,
                       float position);
    float mapPosition(const PotConfig &config, float position) const;
    void formatTargetValue(PotTarget target, const ControlState &state,
                           char *buffer, unsigned size) const;
    void changed();

    ControlStore &controls_;
    PanelSettings settings_ = factoryPanelSettings();
    PanelSettings stagedSettings_ = factoryPanelSettings();
    bool settingsTransaction_ = false;
    bool settingsTransactionInvalid_ = false;
    bool padDown_[4] = {};
    bool consumed_[4] = {};
    unsigned pressOrder_[4] = {};
    unsigned nextOrder_ = 1;
    unsigned selectedPad_ = 0;
    uint8_t voiceIndex_ = 0;
    bool triggerVoiceApplied_ = true;
    mutable char voiceName_[24] = "";
    unsigned selectedPot_ = 0;
    unsigned selectedButton_ = 0;
    unsigned currentPad_ = 0;
    PanelSound appliedSound_ = PanelSound::Count;
    unsigned appliedVariant_ = 255;
    int activePad_ = -1;
    bool encoderPressed_ = false;
    bool modifierUsed_ = false;
    bool holdToggle_ = false;
    // Key that took the Hold gesture lock, -1 for none or for a HOLD key.
    int lockedButton_ = -1;
    // Lever of a held key turned with the encoder: -1 down, 0 centre, +1 up.
    int8_t leverPosition_ = 0;
    // Last detent of a lever turn, still going on while detents keep coming.
    uint32_t lastLeverUs_ = 0;
    bool leverTurning_ = false;
    bool soundLatchArmed_ = false;
    RemoteGates remoteGates_;
    // Per pot: false until its first reading since power-on.
    bool potReported_[6] = {};
    float potPosition_[6] = {};
    bool masterReported_ = false;
    // Per key: a Mod Up press that tapped the tempo instead.
    bool modUpTapping_[4] = {};
    bool tapStarted_ = false;
    uint32_t lastTapUs_ = 0;
    uint32_t tapIntervals_[4] = {};
    unsigned tapIntervalCount_ = 0;
    unsigned tapIntervalIndex_ = 0;
    DisplayMode displayMode_ = DisplayMode::Home;
    MenuPage menuPage_ = MenuPage::Root;
    uint8_t menuIndex_ = 0;
    bool menuEditing_ = false;
    bool resetConfirmed_ = false;
    mutable MenuRowView menuRows_[24] = {};
    mutable unsigned menuRowCount_ = 0;
    mutable char menuTitleBuffer_[32] = "SETTINGS";
    mutable char menuFooterBuffer_[48] = "RUOTA SCEGLI / PREMI APRI";
    char overlayTitle_[24] = "";
    char overlayValue_[40] = "";
    unsigned overlayPot_ = 0;
    char persistenceStatus_[40] = "";
    unsigned revision_ = 1;
    unsigned menuRevision_ = 0;
    unsigned settingsRevision_ = 1;
};
