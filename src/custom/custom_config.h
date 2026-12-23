#pragma once

#include <cstdint>
#include <string>

// Options without a Settings row, read once from /custom_x4pro.txt on the SD card.
// One "key=value" per line, for example: night_start=20
namespace custom_config {

struct Config {
  uint8_t nightStart = 20;    // night_start: first hour of the warm preset, 0-23
  uint8_t nightEnd = 7;       // night_end: hour it ends; the same as night_start turns it off
  uint8_t nightWarmth = 85;   // night_warmth: 0 = cool, 100 = warm
  uint8_t downloadHours = 5;  // download_hours: least time between checks for new volumes, 0 = never
};

Config parse(const std::string& text);

// True if `hour` falls in the night period, which may cross midnight.
bool isNightHour(const Config& config, int hour);

}  // namespace custom_config
