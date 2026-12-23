#pragma once

#include <string>
#include <string_view>

namespace freeink {
class SecureHttpClient;
}

// Upstream accepts any TLS certificate. This verifies the hosts that matter here: the sync server
// behind Tailscale and GitHub, which serves firmware updates. Other hosts keep upstream's behavior,
// because the device has no full list of certificate authorities.
namespace custom_tls {

// True if `url` is https on a host whose certificate must be valid.
inline bool verifies(const std::string_view url) {
  constexpr std::string_view kScheme = "https://";
  if (url.substr(0, kScheme.size()) != kScheme) return false;
  std::string_view host = url.substr(kScheme.size());
  host = host.substr(0, host.find_first_of("/?#"));
  if (const size_t at = host.rfind('@'); at != std::string_view::npos) host = host.substr(at + 1);
  host = host.substr(0, host.find(':'));
  for (const std::string_view domain : {"ts.net", "github.com", "githubusercontent.com"}) {
    if (host == domain) return true;
    if (host.size() > domain.size() && host.substr(host.size() - domain.size()) == domain &&
        host[host.size() - domain.size() - 1] == '.')
      return true;
  }
  return false;
}

// Call where upstream calls http.setInsecure(). `url` is the first URL of the request; redirects
// from a verified host are verified too.
void secure(freeink::SecureHttpClient& http, const std::string& url);

}  // namespace custom_tls
