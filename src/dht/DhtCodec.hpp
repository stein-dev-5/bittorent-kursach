#pragma once

#include "core/Identifiers.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace kursach {

enum class DhtMessageType : std::uint8_t {
  Ping = 1,
  GetPeers = 2,
  AnnouncePeer = 3,
  PeersResponse = 4,
};

struct DhtMessage final {
  DhtMessage();

  DhtMessageType type = DhtMessageType::Ping;
  std::string transactionId;
  InfoHash infoHash;
  PeerEndpoint peer;
};

class DhtCodec final {
public:
  static std::vector<std::uint8_t> encode(const DhtMessage& message);
  static std::optional<DhtMessage> decode(std::span<const std::uint8_t> bytes);
};

}
