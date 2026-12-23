#include "custom_ota.h"

#include <cstdlib>
#include <cstring>

namespace custom_ota {

int buildNumber(const char* version) {
  static constexpr char kMarker[] = "+custom.";
  const char* marker = version ? strstr(version, kMarker) : nullptr;
  if (!marker) return 0;
  const long build = strtol(marker + sizeof(kMarker) - 1, nullptr, 10);
  return build > 0 ? static_cast<int>(build) : 0;
}

bool isNewerBuild(const char* latest, const char* current) { return buildNumber(latest) > buildNumber(current); }

}  // namespace custom_ota
