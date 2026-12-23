#pragma once

// Update source and version rules for the custom X4 Pro build.
// Releases are tagged "<upstream version>+custom.<build>", e.g. 2.1.0+custom.3.

namespace custom_ota {

inline constexpr char kLatestReleaseUrl[] = "https://api.github.com/repos/Zhangjk87/crosspoint-reader/releases/latest";

// Build number after "+custom.", or 0 when the version has none.
int buildNumber(const char* version);

// For two versions with the same major.minor.patch: true if `latest` is a newer custom build.
bool isNewerBuild(const char* latest, const char* current);

}  // namespace custom_ota
