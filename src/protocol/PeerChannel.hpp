#pragma once

#include "core/Identifiers.hpp"
#include "session/ConnectionManager.hpp"

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

namespace kursach {

class PeerChannel final {
public:
  void registerPeer(const PeerEndpoint& endpoint);
  void pushBlock(const PeerEndpoint& endpoint, const Block& block);
  std::optional<Block> pullBlock(const PeerEndpoint& endpoint,
                                 std::uint32_t piece,
                                 std::uint32_t offset,
                                 std::uint32_t length) const;

private:
  struct BlockKey final {
    std::uint32_t piece = 0;
    std::uint32_t offset = 0;
    std::uint32_t length = 0;

    bool equals(const BlockKey& other) const {
      bool samePiece = piece == other.piece;
      bool sameOffset = offset == other.offset;
      bool sameLength = length == other.length;
      return samePiece && sameOffset && sameLength;
    }
  };

  struct BlockKeyHasher final {
    std::size_t operator()(const BlockKey& key) const noexcept;
  };

  struct BlockKeyEqual final {
    bool operator()(const BlockKey& a, const BlockKey& b) const;
  };

  struct EndpointKey final {
    std::string host;
    std::uint16_t port = 0;

    bool equals(const EndpointKey& other) const {
      bool sameHost = host == other.host;
      bool samePort = port == other.port;
      return sameHost && samePort;
    }
  };

  struct EndpointKeyHasher final {
    std::size_t operator()(const EndpointKey& key) const noexcept;
  };

  struct EndpointKeyEqual final {
    bool operator()(const EndpointKey& a, const EndpointKey& b) const;
  };

  std::unordered_map<EndpointKey, std::vector<Block>, EndpointKeyHasher, EndpointKeyEqual> peers_;
};

}
