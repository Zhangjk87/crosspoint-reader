#include "custom_config.h"

#include <cstdlib>

namespace custom_config {

Config parse(const std::string& text) {
  Config config;
  size_t start = 0;
  while (start < text.size()) {
    size_t end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    const std::string line = text.substr(start, end - start);
    start = end + 1;
    const size_t equals = line.find('=');
    if (equals == std::string::npos) continue;
    const std::string key = line.substr(0, equals);
    const char* digits = line.c_str() + equals + 1;
    char* parsedEnd = nullptr;
    const long value = strtol(digits, &parsedEnd, 10);
    if (parsedEnd == digits || value < 0) continue;
    if (key == "night_start" && value <= 23) config.nightStart = static_cast<uint8_t>(value);
    if (key == "night_end" && value <= 23) config.nightEnd = static_cast<uint8_t>(value);
    if (key == "download_hours" && value <= 240) config.downloadHours = static_cast<uint8_t>(value);
    if (key == "night_warmth" && value <= 100) config.nightWarmth = static_cast<uint8_t>(value);
  }
  return config;
}

bool isNightHour(const Config& config, const int hour) {
  if (config.nightStart == config.nightEnd) return false;
  if (config.nightStart < config.nightEnd) return hour >= config.nightStart && hour < config.nightEnd;
  return hour >= config.nightStart || hour < config.nightEnd;
}

}  // namespace custom_config
