#pragma once

#include "CommandParser.h"

// When the panel settings are loaded and written, without the storage itself:
// NVS in the firmware (main.cpp), a file in the app (app/native/siren_core.cpp).
class PanelSettingsSaver {
public:
    // Flash writes stall the cache (and the audio task): write only once the
    // settings have stopped changing, not on every encoder detent.
    static constexpr uint32_t kSettleMs = 2000;

    // What storage held at start-up: storedSize 0 for nothing, stored null for
    // a blob of the right size that could not be read. A blob of another size
    // or schema is an older layout: dropped, the factory settings replace it.
    void loaded(CommandParser &parser, size_t storedSize, const PanelSettings *stored) {
        saved_ = parser.panelSettingsRevision();
        if (storedSize == 0) return;
        if (storedSize != sizeof(PanelSettings) ||
            (stored != nullptr && stored->schemaVersion != PanelSettings::kSchemaVersion)) {
            saved_ = 0;
            return;
        }
        if (stored == nullptr || !parser.applyPanelSettings(*stored))
            parser.setPersistenceStatus("INVALID SAVED CONFIG");
        saved_ = parser.panelSettingsRevision();
    }

    bool changed(const CommandParser &parser) const {
        return parser.panelSettingsRevision() != saved_;
    }

    // True when the settings must be written now. A change, or a sound still
    // playing (a held key, Hold), restarts the wait.
    bool due(const CommandParser &parser, uint32_t nowMs, bool playing) {
        const unsigned revision = parser.panelSettingsRevision();
        if (revision == saved_) return false;
        if (revision != pending_ || playing) {
            pending_ = revision;
            changedMs_ = nowMs;
            return false;
        }
        return nowMs - changedMs_ >= kSettleMs;
    }

    // Outcome of writing the settings as they are now; a failure is retried
    // after another wait.
    void written(CommandParser &parser, bool ok, uint32_t nowMs) {
        if (ok) saved_ = parser.panelSettingsRevision();
        else changedMs_ = nowMs;
        parser.setPersistenceStatus(ok ? "" : "SAVE FAILED");
    }

private:
    unsigned saved_ = 0;
    unsigned pending_ = 0;
    uint32_t changedMs_ = 0;
};
