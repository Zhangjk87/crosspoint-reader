#pragma once

#include <cstdint>

#include "custom_config.h"

class MappedInputManager;

namespace custom_device {

const custom_config::Config& config();

// Night Shift: the warmth to use now, `daytime` outside the night hours or without a set clock.
uint8_t warmthNow(uint8_t daytime);
// Call from the main loop: changes a lit light when the schedule or its settings change.
void followSchedule();
// The warmth to store when the light panel closes: an untouched night preset keeps `daytime`.
uint8_t warmthToStore(uint8_t shown, uint8_t daytime);

// Hold Power, then press Up: turns reader touch on or off without a message.
// True while the chord owns the buttons.
bool handleTouchLockChord(MappedInputManager& input);

}  // namespace custom_device
