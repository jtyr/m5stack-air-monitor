// Keeps the 24 h history in flash, so that it survives restarts.
#pragma once

#include <stdint.h>

namespace historyStore {
// Mounts the file system and checks for a saved history.
void begin();
// True until the saved history was restored. New minutes must not be added
// to the history before that, so that they end up after the restored ones.
bool pending();
// Restores once the clock is synced (to know how long the device was off)
// and saves every 10 minutes.
void loop(uint32_t now);
// Saves straight away (before a restart or an update).
void save();
}  // namespace historyStore
