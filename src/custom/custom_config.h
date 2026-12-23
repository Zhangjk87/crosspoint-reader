#pragma once

#include <cstdint>
#include <string>

// Options without a Settings row, read once from /custom_x4pro.txt on the SD card.
// One "key=value" per line, for example: download_hours=5
namespace custom_config {

struct Config {
  uint8_t downloadHours = 5;  // download_hours: least time between checks for new volumes, 0 = never
};

Config parse(const std::string& text);

// True if `hour` is in the period from `start` to `end`, which may cross midnight. Never if they are equal.
bool isNightHour(int start, int end, int hour);

}  // namespace custom_config
