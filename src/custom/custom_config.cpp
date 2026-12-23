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
    if (key == "download_hours" && value <= 240) config.downloadHours = static_cast<uint8_t>(value);
  }
  return config;
}

bool isNightHour(const int start, const int end, const int hour) {
  if (start <= end) return hour >= start && hour < end;
  return hour >= start || hour < end;
}

}  // namespace custom_config
