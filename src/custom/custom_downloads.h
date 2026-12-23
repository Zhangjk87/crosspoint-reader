#pragma once

// Fetches new volumes of the series already on the SD card from the first OPDS server while the
// device goes to sleep.
namespace custom_downloads {

// True if a server is configured and the last check is long enough ago.
bool due();

// Needs a Wi-Fi connection.
void run();

}  // namespace custom_downloads
