#pragma once

#include <KOReaderSyncClient.h>

#include <optional>
#include <string>

// Pull On Wake: after a long sleep, fetches the reading position from the sync server in the
// background while the book is already on screen.
namespace custom_wake {

// Call when deep sleep starts and when the device wakes from it.
void noteSleep();
void noteWake();

// Starts the fetch if one is due after this wake. Does nothing on later calls.
void start(const std::string& bookPath);

// The fetched position, once.
std::optional<KOReaderProgress> take();

// Ends a running fetch and turns Wi-Fi off. Call before anything else uses Wi-Fi.
void stop();

}  // namespace custom_wake
