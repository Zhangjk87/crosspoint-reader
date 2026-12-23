#pragma once

#include <optional>
#include <string>
#include <vector>

// File names of split novels: "<series>_Vol<number>_<anything>.epub" or "<series>_Vol<number>.epub".
namespace custom_volume {

struct Volume {
  std::string series;
  long number = 0;
};

std::optional<Volume> parse(const std::string& name);

// True if `candidate` is the volume after `current`.
bool isNextVolume(const std::string& current, const std::string& candidate);

// True if `local` has earlier volumes of the candidate's series and none as late as it.
bool isNewVolume(const std::vector<std::string>& local, const std::string& candidate);

// True if a catalog section's title or link names its newest books.
bool isRecentSection(const std::string& text);

}  // namespace custom_volume
