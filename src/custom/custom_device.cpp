#include "custom_device.h"

#include <HalClock.h>
#include <HalFrontlight.h>
#include <HalGPIO.h>
#include <HalStorage.h>
#include <Logging.h>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"

#if FREEINK_DEVICE_X4PRO
namespace freeink {
extern uint8_t customTextSpeed;  // added to the display driver by scripts/patch_freeink_sdk.py
}
#endif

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
  return custom_config::isNightHour(SETTINGS.warmLightStart, SETTINGS.warmLightEnd, local.tm_hour);
}

}  // namespace

uint8_t warmthNow(const uint8_t daytime) { return isNight() ? SETTINGS.warmLightWarmth : daytime; }

uint8_t warmthToStore(const uint8_t shown, const uint8_t daytime) {
  return shown == warmthNow(daytime) ? daytime : shown;
}

void applySettings() {
#if FREEINK_DEVICE_X4PRO
  freeink::customTextSpeed = SETTINGS.pageTurnSpeed;
#endif
  static unsigned long checkedAt = 0;
  static int applied = -1;
  if (applied >= 0 && millis() - checkedAt < 5000) return;
  checkedAt = millis();
  const int scheduled = warmthNow(SETTINGS.frontlightWarmth);
  if (applied >= 0 && applied != scheduled && Frontlight.present() && Frontlight.isOn()) {
    Frontlight.setWarmth(static_cast<uint8_t>(scheduled));
  }
  applied = scheduled;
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
