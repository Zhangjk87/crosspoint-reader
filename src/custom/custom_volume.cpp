#include "custom_volume.h"

#include <cctype>
#include <cstdlib>
#include <string_view>

namespace custom_volume {

std::optional<Volume> parse(const std::string& name) {
  static constexpr std::string_view kMarker = "_Vol";
  const size_t marker = name.rfind(kMarker);
  if (marker == std::string::npos || marker == 0) return std::nullopt;
  const char* digits = name.c_str() + marker + kMarker.size();
  if (*digits < '0' || *digits > '9') return std::nullopt;
  char* end = nullptr;
  const long number = strtol(digits, &end, 10);
  if (*end != '_' && *end != '.') return std::nullopt;
  return Volume{name.substr(0, marker), number};
}

bool isNextVolume(const std::string& current, const std::string& candidate) {
  const auto from = parse(current);
  const auto to = parse(candidate);
  return from && to && from->series == to->series && to->number == from->number + 1;
}

bool isNewVolume(const std::vector<std::string>& local, const std::string& candidate) {
  const auto wanted = parse(candidate);
  if (!wanted) return false;
  bool known = false;
  for (const std::string& name : local) {
    const auto volume = parse(name);
    if (!volume || volume->series != wanted->series) continue;
    if (volume->number >= wanted->number) return false;
    known = true;
  }
  return known;
}

bool isRecentSection(const std::string& text) {
  std::string lower = text;
  for (char& c : lower) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  for (const char* word : {"recent", "latest", "newest", "/new", "最近", "最新"}) {
    if (lower.find(word) != std::string::npos) return true;
  }
  return false;
}

}  // namespace custom_volume
