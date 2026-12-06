#pragma once

#include "display_manager.h"

enum SyncMode {
    SYNC_OFF = 0,
    SYNC_BLE,
    SYNC_WIFI_AP,
    SYNC_WIFI_STA
};

// Builds the status bar data plus the management-interface info (QR payload and
// caption lines) used by the empty-queue screen, based on the active sync mode.
StatusBarContext buildStatusBarContext(SyncMode mode, bool sleepEnabled, bool sleeping);
