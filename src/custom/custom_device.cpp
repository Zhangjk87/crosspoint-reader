#include "custom_device.h"

#include <HalClock.h>
#include <HalGPIO.h>
#include <HalStorage.h>
#include <Logging.h>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"

namespace custom_device {

namespace {

constexpr char kConfigPath[] = "/custom_x4pro.txt";

}  // namespace

const custom_config::Config& config() {
  static const custom_config::Config loaded = [] {
    std::string text;
    if (Storage.exists(kConfigPath)) Storage.readFileToString("CUSTOM", kConfigPath, 1024, text);
    return custom_config::parse(text);
  }();
  return loaded;
}

namespace {

bool isNight() {
  struct tm local;
  // An unset clock reads as a year long before this firmware existed.
  if (!halClock.localTime(local) || local.tm_year < 2026 - 1900) return false;
  return custom_config::isNightHour(config(), local.tm_hour);
}

}  // namespace

uint8_t warmthNow(const uint8_t daytime) { return isNight() ? config().nightWarmth : daytime; }

uint8_t warmthToStore(const uint8_t shown, const uint8_t daytime) {
  return shown == warmthNow(daytime) ? daytime : shown;
}

bool handleTouchLockChord(MappedInputManager& input) {
  static bool active = false;
  if (!active) {
    if (!gpio.isPressed(HalGPIO::BTN_POWER) || !gpio.wasPressed(HalGPIO::BTN_UP)) return false;
    active = true;
    input.consumePowerGesture();
    SETTINGS.touchReaderControls = SETTINGS.touchReaderControls == CrossPointSettings::TOUCH_READER_OFF
                                       ? CrossPointSettings::TOUCH_READER_ON
                                       : CrossPointSettings::TOUCH_READER_OFF;
    SETTINGS.saveToFile();
    LOG_INF("CUSTOM", "Reader touch %s", SETTINGS.touchReaderControls ? "on" : "off");
  }
  input.resetPowerButtonInput();
  // Swallow the releases too, so neither button also turns a page or sleeps.
  if (!gpio.isPressed(HalGPIO::BTN_POWER) && !gpio.isPressed(HalGPIO::BTN_UP)) active = false;
  return true;
}

}  // namespace custom_device
