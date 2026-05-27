#include "torrent/TrackerUrl.hpp"

#include <optional>
#include <string_view>

namespace kursach {

namespace {

std::uint16_t defaultPortForScheme(const std::string& scheme) {
  if (scheme == "https") {
    return 443;
  }
  return 80;
}

bool isSupportedScheme(const std::string& scheme) {
  bool http = scheme == "http";
  bool https = scheme == "https";
  return http || https;
}

std::optional<std::uint16_t> parsePort(std::string_view text) {
  if (text.empty()) {
    return std::nullopt;
  }
  std::uint32_t value = 0;
  for (char c : text) {
    bool isDigit = c >= '0' && c <= '9';
    if (!isDigit) {
      return std::nullopt;
    }
    value = value * 10u + static_cast<std::uint32_t>(c - '0');
    bool inRange = value <= 65535u;
    if (!inRange) {
      return std::nullopt;
    }
  }
  return static_cast<std::uint16_t>(value);
}

}

TrackerUrl::TrackerUrl(std::string scheme, std::string host, std::uint16_t port, std::string path, bool valid)
    : scheme_(std::move(scheme)),
      host_(std::move(host)),
      port_(port),
      path_(std::move(path)),
      valid_(valid) {}

TrackerUrl TrackerUrl::parse(const std::string& url) {
  std::size_t schemeEnd = url.find("://");
  if (schemeEnd == std::string::npos) {
    return TrackerUrl("", "", 0, "", false);
  }

  std::string scheme = url.substr(0, schemeEnd);
  bool supportedScheme = isSupportedScheme(scheme);
  if (!supportedScheme) {
    return TrackerUrl("", "", 0, "", false);
  }
  std::size_t hostStart = schemeEnd + 3;
  std::size_t pathStart = url.find('/', hostStart);
  std::string hostPort = url.substr(hostStart, pathStart - hostStart);
  std::string path = "/";
  if (pathStart != std::string::npos) {
    path = url.substr(pathStart);
  }

  std::size_t colon = hostPort.find(':');
  std::string host = hostPort;
  std::uint16_t port = defaultPortForScheme(scheme);
  if (colon != std::string::npos) {
    host = hostPort.substr(0, colon);
    std::optional<std::uint16_t> parsedPort = parsePort(std::string_view(hostPort).substr(colon + 1));
    if (!parsedPort.has_value()) {
      return TrackerUrl("", "", 0, "", false);
    }
    port = *parsedPort;
  }
  bool portOk = port > 0u;
  if (!portOk) {
    return TrackerUrl("", "", 0, "", false);
  }

  bool hostOk = !host.empty();
  if (!hostOk) {
    return TrackerUrl("", "", 0, "", false);
  }

  return TrackerUrl(scheme, host, port, path, true);
}

const std::string& TrackerUrl::scheme() const {
  return scheme_;
}

const std::string& TrackerUrl::host() const {
  return host_;
}

std::uint16_t TrackerUrl::port() const {
  return port_;
}

const std::string& TrackerUrl::path() const {
  return path_;
}

bool TrackerUrl::valid() const {
  return valid_;
}

}
