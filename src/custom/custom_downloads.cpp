#include "custom_downloads.h"

#include <HalStorage.h>
#include <LibraryBuilder.h>
#include <Logging.h>
#include <OpdsClient.h>
#include <OpdsFeedParser.h>

#include <algorithm>
#include <ctime>
#include <string>
#include <vector>

#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "OpdsServerStore.h"
#include "custom_device.h"
#include "custom_volume.h"
#include "network/HttpDownloader.h"
#include "network/OpdsHttpTransport.h"
#include "util/BookCacheUtils.h"
#include "util/OpdsFilename.h"
#include "util/UrlUtils.h"

namespace custom_downloads {

namespace {

constexpr size_t kMaxDownloads = 3;

RTC_DATA_ATTR time_t checkedAt = 0;

std::vector<std::string> bookNames(const std::string& folder) {
  std::vector<std::string> names;
  auto dir = Storage.open(folder.empty() ? "/" : folder.c_str());
  if (!dir || !dir.isDirectory()) return names;
  char name[500];
  for (auto file = dir.openNextFile(); file; file = dir.openNextFile()) {
    if (file.isDirectory()) continue;
    file.getName(name, sizeof(name));
    if (custom_volume::parse(name)) names.emplace_back(name);
  }
  return names;
}

bool isEpub(const std::string& path) {
  uint8_t magic[4] = {};
  HalFile file;
  if (Storage.openFileForRead("CUSTOM", path.c_str(), file)) file.read(magic, sizeof(magic));
  if (file.isOpen()) file.close();
  return magic[0] == 'P' && magic[1] == 'K' && magic[2] == 3 && magic[3] == 4;
}

// The books of the feed, or of its "recent" section when the feed is only a menu.
std::vector<OpdsEntry> newestBooks(freeink::opds::OpdsClient& client, std::string& feedUrl) {
  for (int level = 0; level < 2; ++level) {
    OpdsFeedParser parser;
    if (client.fetchFeed(feedUrl, parser) != freeink::opds::OpdsClient::FetchStatus::Ok) {
      LOG_ERR("CUSTOM", "New volumes: could not read the catalog");
      return {};
    }
    std::vector<OpdsEntry> entries = parser.takeEntries();
    const auto isBook = [](const OpdsEntry& entry) { return entry.type == OpdsEntryType::BOOK; };
    if (std::any_of(entries.begin(), entries.end(), isBook)) return entries;
    const auto recent = std::find_if(entries.begin(), entries.end(), [](const OpdsEntry& entry) {
      return custom_volume::isRecentSection(entry.title) || custom_volume::isRecentSection(entry.href);
    });
    if (recent == entries.end()) break;
    feedUrl = UrlUtils::buildUrl(feedUrl, recent->href);
  }
  LOG_INF("CUSTOM", "New volumes: the catalog lists no recent books");
  return {};
}

}  // namespace

bool due() {
  const int hours = custom_device::config().downloadHours;
  if (hours == 0 || !OPDS_STORE.hasServers()) return false;
  const time_t now = time(nullptr);
  return checkedAt == 0 || now < checkedAt || now - checkedAt >= hours * 3600;
}

void run() {
  checkedAt = time(nullptr);
  const OpdsServer server = OPDS_STORE.getServers().front();
  OpdsHttpTransport transport;
  freeink::opds::OpdsClient client(transport);
  client.setServer(UrlUtils::ensureProtocol(server.url), server.username, server.password,
                   server.activeCustomHeaders());

  std::string feedUrl = UrlUtils::buildUrl(server.url, "");
  const std::vector<OpdsEntry> entries = newestBooks(client, feedUrl);

  // New volumes go next to the volumes already there: the folder of the open book, then the
  // download folder.
  const std::string& open = APP_STATE.openEpubPath;
  std::vector<std::string> folders;
  if (!open.empty()) folders.push_back(open.substr(0, open.rfind('/')));
  if (folders.empty() || folders.front() != SETTINGS.opdsDownloadFolder) {
    folders.emplace_back(SETTINGS.opdsDownloadFolder);
  }

  size_t downloaded = 0;
  for (const std::string& folder : folders) {
    const std::vector<std::string> local = bookNames(folder);
    std::vector<std::pair<std::string, const OpdsEntry*>> wanted;
    for (const OpdsEntry& entry : entries) {
      if (entry.type != OpdsEntryType::BOOK || entry.indirect || entry.lcpLicense || entry.purchase) continue;
      std::string name = opdsBookFilename("", entry.title, OpdsFilenameFormat::TitleOnly);
      if (custom_volume::isNewVolume(local, name)) wanted.emplace_back(std::move(name), &entry);
    }
    std::sort(wanted.begin(), wanted.end(), [](const auto& a, const auto& b) {
      return custom_volume::parse(a.first)->number < custom_volume::parse(b.first)->number;
    });
    for (const auto& [name, entry] : wanted) {
      if (downloaded == kMaxDownloads) return;
      const std::string path = folder + "/" + name;
      if (Storage.exists(path.c_str())) continue;
      const std::string url = UrlUtils::buildUrl(feedUrl, entry->href);
      const freeink::opds::HttpAuth auth = client.downloadAuth(url);
      std::vector<HttpDownloader::Header> headers = auth.headers;
      if (!auth.bearer.empty()) headers.emplace_back("Authorization", "Bearer " + auth.bearer);
      const auto result =
          HttpDownloader::downloadToFile(url, path, nullptr, nullptr, auth.username, auth.password, headers);
      LOG_INF("CUSTOM", "New volume %s: result=%d", name.c_str(), result);
      if (result != HttpDownloader::OK) return;
      if (!isEpub(path)) {
        LOG_ERR("CUSTOM", "New volume is not an EPUB");
        Storage.remove(path.c_str());
        return;
      }
      clearBookCache(path);
      library::markLibraryIndexDirty();
      ++downloaded;
    }
  }
}

}  // namespace custom_downloads
