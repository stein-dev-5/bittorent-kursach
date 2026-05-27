#pragma once

#include <cstdint>
#include <string>

namespace kursach {

class TrackerUrl final {
public:
  static TrackerUrl parse(const std::string& url);

  const std::string& scheme() const;
  const std::string& host() const;
  std::uint16_t port() const;
  const std::string& path() const;
  bool valid() const;

private:
  TrackerUrl(std::string scheme, std::string host, std::uint16_t port, std::string path, bool valid);

  std::string scheme_;
  std::string host_;
  std::uint16_t port_ = 0;
  std::string path_;
  bool valid_ = false;
};

}
