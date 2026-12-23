#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

class Epub;
class GfxRenderer;
class Page;
struct ReaderRenderSpec;

namespace custom_reader {

// Progress stays in RAM this long after the last page turn before it goes to the SD card.
inline constexpr unsigned long kSaveIdleMs = 10000;

// Next page everywhere except the top-left corner (20% of the width and height).
inline bool inNextZone(const int x, const int y, const int width, const int height) {
  return x >= width / 5 || y >= height / 5;
}

struct Position {
  int spine = 0;
  int page = 0;
  int pageCount = 0;
  std::optional<uint32_t> offset;
};

// Custom state of one open EPUB. Use only with the render lock held, except nextVolumeReady().
class State {
 public:
  // Call before a page is displayed. True when it belongs to another chapter than the last one.
  bool enteredChapter(int spine);

  // Call when a page was shown and its position differs from the saved one. True: keep it in RAM
  // for now. False: a new chapter or the first page, save immediately.
  bool deferSave(const Epub& epub, const Position& position, unsigned long now);
  bool saveDue(const unsigned long now) const { return pending_.has_value() && now - pendingSince_ >= kSaveIdleMs; }
  // Writes a position still held in RAM.
  void flush(const Epub& epub);

  // The next shown page came from the sync server, so it is not new reading.
  void remotePositionApplied() { baseline_.reset(); }

  // Looks once for the next volume next to the finished book.
  bool findNextVolume(const std::string& bookPath);
  bool nextVolumeReady() const { return nextVolumeReady_.load(std::memory_order_acquire); }
  const std::string& nextVolume() const { return nextVolume_; }

 private:
  void noteReading(const Epub& epub, const Position& position);

  int displayedSpine_ = -1;
  int savedSpine_ = -1;
  std::optional<Position> pending_;
  unsigned long pendingSince_ = 0;
  std::optional<Position> baseline_;
  bool unsyncedMarked_ = false;
  bool volumeSearched_ = false;
  std::string nextVolume_;
  std::atomic<bool> nextVolumeReady_{false};
};

// Push guard for Sync On Sleep. A book is uploaded only after a page was read on this device since
// its last upload. Kept on the SD card, so reading done offline is still uploaded on a later sleep.
bool hasUnsyncedReading(const std::string& cachePath);
void markSynced(const std::string& cachePath);

// First page of a chapter that is not open yet, or null. Lays out its first pages if they are not on
// the SD card, stopping early once yieldNow returns true. Call with the render lock held.
std::unique_ptr<Page> firstPageOf(const std::shared_ptr<Epub>& epub, int spine, GfxRenderer& renderer,
                                  const ReaderRenderSpec& spec, bool (*yieldNow)());

}  // namespace custom_reader
