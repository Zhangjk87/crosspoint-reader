#pragma once

#include <string>

namespace custom_tls {
template <typename Client>
void secure(Client& http, const std::string&) {
  http.setInsecure();
}
}  // namespace custom_tls
