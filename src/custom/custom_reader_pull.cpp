#include <GfxRenderer.h>
#include <KOReaderSyncClient.h>
#include <Logging.h>
#include <ProgressComparison.h>
#include <ProgressMapper.h>

#include "activities/reader/EpubReaderActivity.h"
#include "components/UITheme.h"
#include "custom_reader.h"
#include "custom_wake.h"

namespace {
constexpr unsigned long kToastMs = 2000;
}

// Pull On Wake: moves the open book to a newer position from another device.
void EpubReaderActivity::customPullOnWake() {
  if (customToastShownAt != 0 && millis() - customToastShownAt >= kToastMs) {
    customToastShownAt = 0;
    requestUpdate();
  }

  ProgressChangeResult jump;
  std::string device;
  {
    RenderLock lock(RenderLock::Mode::Try);
    if (!lock.ownsLock() || !section || section->isBuilding() || isAtEndOfBook()) return;
    custom_wake::start(epub->getPath());
    const auto remote = custom_wake::take();
    if (!remote || remote->deviceId == KOReaderSyncClient::DEVICE_ID) return;

    const CrossPointPosition local = getCurrentPosition();
    const CrossPointPosition target = ProgressMapper::toCrossPoint(epub, {remote->progress, remote->percentage},
                                                                   renderer, local.spineIndex, local.totalPages);
    const float localPercentage = ProgressMapper::toSavedProgress(epub, local).percentage;
    const ProgressComparison order = compareProgress(local, localPercentage, target, remote->percentage);
    // Without unsent reading on this device the server has the later position, even if it is
    // further back in the book. Otherwise only a position further ahead counts as newer.
    const bool newer =
        order == ProgressComparison::RemoteAhead ||
        (order == ProgressComparison::LocalAhead && !custom_reader::hasUnsyncedReading(epub->getCachePath()));
    LOG_INF("CUSTOM", "Pull on wake: local=%.4f remote=%.4f jump=%d", localPercentage, remote->percentage, newer);
    if (!newer) return;

    jump.spineIndex = target.spineIndex;
    jump.page = target.pageNumber;
    jump.xpath = remote->progress;
    jump.percentage = remote->percentage;
    jump.hasSavedProgress = true;
    jump.hasVisibleTextOffset = target.hasVisibleTextOffset;
    jump.visibleTextOffset = target.visibleTextOffset;
    device = remote->device;
  }
  applyProgressChange(jump);
  requestUpdateAndWait();
  RenderLock lock;
  GUI.drawPopup(renderer, ("Synced from " + (device.empty() ? "iPhone" : device)).c_str());
  customToastShownAt = millis();
}
