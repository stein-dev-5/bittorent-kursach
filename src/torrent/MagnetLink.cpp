#include "torrent/MagnetLink.hpp"

#include <cstdint>

namespace kursach {

namespace {

std::uint8_t decodeHexNibble(char c) {
  if (c >= '0' && c <= '9') {
    return static_cast<std::uint8_t>(c - '0');
  }
  bool lower = c >= 'a' && c <= 'f';
  if (lower) {
    return static_cast<std::uint8_t>(c - 'a' + 10);
  }
  bool upper = c >= 'A' && c <= 'F';
  if (upper) {
    return static_cast<std::uint8_t>(c - 'A' + 10);
  }
  return 0;
}

std::array<std::uint8_t, 20> decodeHexHash(const std::string& hex) {
  std::array<std::uint8_t, 20> out{};
  for (std::size_t index = 0; index < out.size(); ++index) {
    char high = hex[index * 2];
    char low = hex[index * 2 + 1];
    std::uint8_t highNibble = decodeHexNibble(high);
    std::uint8_t lowNibble = decodeHexNibble(low);
    out[index] = static_cast<std::uint8_t>((highNibble << 4u) | lowNibble);
  }
  return out;
}

}

MagnetLink::MagnetLink(InfoHash infoHash, std::vector<std::string> trackers, bool valid)
    : infoHash_(std::move(infoHash)), trackers_(std::move(trackers)), valid_(valid) {}

MagnetLink MagnetLink::parse(const std::string& uri) {
  std::size_t xtPos = uri.find("xt=urn:btih:");
  if (xtPos == std::string::npos) {
    return MagnetLink(InfoHash::fromBytes(std::array<std::uint8_t, 20>{}), {}, false);
  }

  std::size_t hashStart = xtPos + 12;
  std::size_t hashEnd = uri.find('&', hashStart);
  std::string hashHex = uri.substr(hashStart, hashEnd - hashStart);
  bool hashSizeOk = hashHex.size() == 40;
  if (!hashSizeOk) {
    return MagnetLink(InfoHash::fromBytes(std::array<std::uint8_t, 20>{}), {}, false);
  }

  InfoHash infoHash = InfoHash::fromBytes(decodeHexHash(hashHex));
  std::vector<std::string> trackers;
  std::size_t searchPos = 0;
  while (searchPos < uri.size()) {
    std::size_t trPos = uri.find("tr=", searchPos);
    if (trPos == std::string::npos) {
      searchPos = uri.size();
    }
    if (trPos != std::string::npos) {
      std::size_t valueStart = trPos + 3;
      std::size_t valueEnd = uri.find('&', valueStart);
      std::string tracker = uri.substr(valueStart, valueEnd - valueStart);
      trackers.push_back(tracker);
      searchPos = valueEnd == std::string::npos ? uri.size() : valueEnd + 1;
    }
  }

  return MagnetLink(infoHash, trackers, true);
}

const InfoHash& MagnetLink::infoHash() const {
  return infoHash_;
}

const std::vector<std::string>& MagnetLink::trackers() const {
  return trackers_;
}

bool MagnetLink::valid() const {
  return valid_;
}

}
