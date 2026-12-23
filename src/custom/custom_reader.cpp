#include "custom_reader.h"

#include <Epub.h>
#include <Epub/Page.h>
#include <Epub/Section.h>
#include <HalStorage.h>
#include <Logging.h>

#include "activities/reader/EpubReaderUtils.h"
#include "custom_volume.h"
#include "util/NextBookFinder.h"

namespace custom_reader {

namespace {
std::string unsyncedPath(const std::string& cachePath) { return cachePath + "/custom_unsynced"; }
}  // namespace

bool hasUnsyncedReading(const std::string& cachePath) { return Storage.exists(unsyncedPath(cachePath).c_str()); }

void markSynced(const std::string& cachePath) {
  const std::string path = unsyncedPath(cachePath);
  if (Storage.exists(path.c_str()) && !Storage.remove(path.c_str())) {
    LOG_ERR("CUSTOM", "Could not clear %s", path.c_str());
  }
}

bool State::enteredChapter(const int spine) {
  const bool entered = displayedSpine_ >= 0 && displayedSpine_ != spine;
  displayedSpine_ = spine;
  return entered;
}

void State::noteReading(const Epub& epub, const Position& position) {
  if (!baseline_) {
    baseline_ = position;
    return;
  }
  if (unsyncedMarked_) return;
  const bool samePlace = baseline_->spine == position.spine &&
                         (baseline_->offset && position.offset ? *baseline_->offset == *position.offset
                                                               : baseline_->page == position.page);
  if (samePlace) return;
  unsyncedMarked_ =
      hasUnsyncedReading(epub.getCachePath()) || Storage.writeFile(unsyncedPath(epub.getCachePath()).c_str(), "1");
  if (!unsyncedMarked_) LOG_ERR("CUSTOM", "Could not mark the book as unsynced");
}

bool State::deferSave(const Epub& epub, const Position& position, const unsigned long now) {
  noteReading(epub, position);
  if (savedSpine_ != position.spine) {
    savedSpine_ = position.spine;
    pending_.reset();
    return false;
  }
  pending_ = position;
  pendingSince_ = now;
  return true;
}

void State::flush(const Epub& epub) {
  if (!pending_) return;
  EpubReaderUtils::saveProgress(epub, pending_->spine, pending_->page, pending_->pageCount, pending_->offset);
  pending_.reset();
}

bool State::findNextVolume(const std::string& bookPath) {
  if (!volumeSearched_) {
    volumeSearched_ = true;
    const size_t slash = bookPath.rfind('/');
    const std::string folder = slash == std::string::npos ? "/" : bookPath.substr(0, slash + 1);
    const std::string name = slash == std::string::npos ? bookPath : bookPath.substr(slash + 1);
    for (const std::string& candidate : NextBookFinder::findNextBooks(bookPath, 3)) {
      if (!custom_volume::isNextVolume(name, candidate)) continue;
      nextVolume_ = folder + candidate;
      nextVolumeReady_.store(true, std::memory_order_release);
      break;
    }
  }
  return nextVolumeReady();
}

std::unique_ptr<Page> firstPageOf(const std::shared_ptr<Epub>& epub, const int spine, GfxRenderer& renderer,
                                  const ReaderRenderSpec& spec, bool (*yieldNow)()) {
  constexpr int kPages = 4;
  if (!epub || spine < 0 || spine >= epub->getSpineItemsCount()) return nullptr;
  // Destroying the section keeps its finished pages on the SD card, also when the build stopped early.
  Section next(epub, spine, renderer);
  if (!next.loadSectionFile(spec)) {
    const auto start = millis();
    if (!next.startBuild(spec) || !next.buildSomeMore(kPages, yieldNow)) return nullptr;
    LOG_INF("CUSTOM", "Prepared chapter %d: %u pages in %lums", spine, next.pageCount, millis() - start);
  }
  return next.pageCount > 0 ? next.loadPage(0) : nullptr;
}

}  // namespace custom_reader
