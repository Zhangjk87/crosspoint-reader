#include "custom_wake.h"

#include <HalPowerManager.h>
#include <KOReaderCredentialStore.h>
#include <Logging.h>
#include <TrustedTime.h>
#include <WiFi.h>

#include <atomic>
#include <ctime>
#include <utility>

#include "WifiCredentialStore.h"
#include "sync/SyncEngine.h"

namespace custom_wake {

namespace {

constexpr time_t kMinSleepSeconds = 15 * 60;
constexpr unsigned long kConnectMs = 3000;
constexpr uint32_t kTaskStack = 16 * 1024;  // TLS handshake

RTC_DATA_ATTR time_t sleptAt = 0;  // 0 after a power loss: the length of the sleep is unknown
bool due = false;

struct Job {
  std::string bookPath;
  WifiCredential network;
  std::optional<KOReaderProgress> result;
};
Job job;  // owned by the task while `running`
std::atomic<bool> running{false};
std::atomic<bool> cancelled{false};

bool connect() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(job.network.ssid.c_str(), job.network.password.c_str());
  const unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (cancelled || millis() - started >= kConnectMs) return false;
    delay(50);
  }
  WiFi.setSleep(false);
  return true;
}

void fetch() {
  const HalPowerManager::Lock fullSpeed;
  if (!connect()) {
    LOG_INF("CUSTOM", "Pull on wake: no Wi-Fi");
    return;
  }
  trustedtime::startSync();
  const std::string document = syncEngine::documentId(job.bookPath);
  if (document.empty() || cancelled) return;
  KOReaderProgress progress;
  const auto result = KOReaderSyncClient::getProgress(document, progress);
  LOG_INF("CUSTOM", "Pull on wake: result=%d", result);
  if (result == KOReaderSyncClient::OK && !cancelled) job.result = std::move(progress);
}

void task(void*) {
  fetch();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  running.store(false, std::memory_order_release);
  vTaskDelete(nullptr);
}

}  // namespace

void noteSleep() { sleptAt = time(nullptr); }

void noteWake() {
  const time_t now = time(nullptr);
  due = sleptAt == 0 || now < sleptAt || now - sleptAt > kMinSleepSeconds;
}

void start(const std::string& bookPath) {
  if (!due) return;
  due = false;
  if (!KOREADER_STORE.getSyncOnSleep() || !KOREADER_STORE.hasCredentials() || WiFi.getMode() != WIFI_MODE_NULL) return;
  WIFI_STORE.loadFromFile();
  auto network = WIFI_STORE.findCredential(WIFI_STORE.getLastConnectedSsid());
  if (!network) network = WIFI_STORE.getCredentialAt(0);
  if (!network) return;
  job = {bookPath, std::move(*network), std::nullopt};
  cancelled = false;
  running = true;
  if (xTaskCreate(task, "wake-pull", kTaskStack, nullptr, 1, nullptr) != pdPASS) {
    LOG_ERR("CUSTOM", "Pull on wake: not enough memory");
    running = false;
  }
}

std::optional<KOReaderProgress> take() {
  if (running.load(std::memory_order_acquire)) return std::nullopt;
  return std::exchange(job.result, std::nullopt);
}

void stop() {
  due = false;
  if (running) {
    cancelled = true;
    WiFi.disconnect();  // fails a request in progress
    while (running.load(std::memory_order_acquire)) delay(20);
  }
  job.result.reset();
}

}  // namespace custom_wake
