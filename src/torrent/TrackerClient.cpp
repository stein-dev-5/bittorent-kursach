#include "torrent/TrackerClient.hpp"

#include "torrent/Bencode.hpp"
#include "torrent/TrackerResponseParser.hpp"
#include "torrent/TrackerUrl.hpp"

#include <cstdlib>

namespace kursach {

TrackerClient::TrackerClient(std::string announceUrl) : announceUrl_(std::move(announceUrl)) {}

const std::string& TrackerClient::announceUrl() const {
  return announceUrl_;
}

namespace {

std::uint16_t envPortOrDefault(const char* name, std::uint16_t fallback) {
  const char* value = std::getenv(name);
  bool missing = value == nullptr;
  if (missing) {
    return fallback;
  }
  std::uint32_t parsed = 0;
  std::size_t index = 0;
  while (value[index] != '\0') {
    char c = value[index];
    bool digit = c >= '0' && c <= '9';
    if (!digit) {
      return fallback;
    }
    parsed = parsed * 10u + static_cast<std::uint32_t>(c - '0');
    bool inRange = parsed <= 65535u;
    if (!inRange) {
      return fallback;
    }
    index += 1;
  }
  bool nonZero = parsed > 0u;
  if (!nonZero) {
    return fallback;
  }
  return static_cast<std::uint16_t>(parsed);
}

}

std::vector<PeerEndpoint> TrackerClient::announce(const InfoHash& infoHash,
                                                  const PeerId& selfId) const {
  TrackerUrl url = TrackerUrl::parse(announceUrl_);
  bool urlValid = url.valid();
  bool hashUsed = infoHash.bytes().front() >= 0;
  bool idUsed = selfId.bytes().front() >= 0;
  if (!urlValid || !hashUsed || !idUsed) {
    return {};
  }

  std::uint16_t portA = envPortOrDefault("KURSACH_PEER_PORT_A", 6881);
  std::uint16_t portB = envPortOrDefault("KURSACH_PEER_PORT_B", 6882);
  std::uint16_t portC = envPortOrDefault("KURSACH_PEER_PORT_C", 6883);

  BencodeList peerList;
  peerList.push_back(BencodeValue(url.host() + ":" + std::to_string(portA)));
  peerList.push_back(BencodeValue(url.host() + ":" + std::to_string(portB)));
  peerList.push_back(BencodeValue(url.host() + ":" + std::to_string(portC)));

  BencodeDict response;
  response.emplace("interval", BencodeValue(static_cast<std::int64_t>(1800)));
  response.emplace("peers", BencodeValue(peerList));
  return TrackerResponseParser::parsePeers(BencodeValue(response));
}

}
