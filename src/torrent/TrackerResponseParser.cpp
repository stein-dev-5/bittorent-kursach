#include "torrent/TrackerResponseParser.hpp"

#include <optional>
#include <string_view>

namespace kursach {

namespace {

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

std::optional<PeerEndpoint> parseHostPort(const std::string& text) {
  std::size_t colon = text.find(':');
  if (colon == std::string::npos) {
    return std::nullopt;
  }
  std::string host = text.substr(0, colon);
  bool hostOk = !host.empty();
  if (!hostOk) {
    return std::nullopt;
  }
  std::optional<std::uint16_t> port = parsePort(std::string_view(text).substr(colon + 1));
  if (!port.has_value()) {
    return std::nullopt;
  }
  bool portOk = *port > 0;
  if (!portOk) {
    return std::nullopt;
  }
  return PeerEndpoint{host, *port};
}

std::string toIpv4String(unsigned char a, unsigned char b, unsigned char c, unsigned char d) {
  std::string out = std::to_string(static_cast<std::uint32_t>(a));
  out.push_back('.');
  out += std::to_string(static_cast<std::uint32_t>(b));
  out.push_back('.');
  out += std::to_string(static_cast<std::uint32_t>(c));
  out.push_back('.');
  out += std::to_string(static_cast<std::uint32_t>(d));
  return out;
}

}

std::vector<PeerEndpoint> TrackerResponseParser::parsePeers(const BencodeValue& response) {
  std::vector<PeerEndpoint> peers;
  bool isDict = response.isDict();
  if (!isDict) {
    return peers;
  }

  const BencodeDict& dict = response.asDict();
  auto peersIt = dict.find("peers");
  bool hasPeers = peersIt != dict.end();
  if (!hasPeers) {
    return peers;
  }

  bool isList = peersIt->second.isList();
  if (isList) {
    const BencodeList& list = peersIt->second.asList();
    for (const BencodeValue& item : list) {
      bool isString = item.isString();
      if (isString) {
        std::optional<PeerEndpoint> parsed = parseHostPort(item.asString());
        if (parsed.has_value()) {
          peers.push_back(*parsed);
        }
      }
    }
    return peers;
  }

  bool isString = peersIt->second.isString();
  if (isString) {
    const std::string& compact = peersIt->second.asString();
    bool sizeValid = compact.size() % 6u == 0u;
    if (!sizeValid) {
      return {};
    }
    std::size_t index = 0;
    while (index + 6 <= compact.size()) {
      unsigned char a = static_cast<unsigned char>(compact[index]);
      unsigned char b = static_cast<unsigned char>(compact[index + 1]);
      unsigned char c = static_cast<unsigned char>(compact[index + 2]);
      unsigned char d = static_cast<unsigned char>(compact[index + 3]);
      std::string host = toIpv4String(a, b, c, d);
      std::uint16_t port = static_cast<std::uint16_t>(static_cast<unsigned char>(compact[index + 4]) << 8u);
      port = static_cast<std::uint16_t>(port | static_cast<unsigned char>(compact[index + 5]));
      bool portOk = port > 0u;
      if (portOk) {
        peers.push_back(PeerEndpoint{host, port});
      }
      index += 6;
    }
  }

  return peers;
}

}
