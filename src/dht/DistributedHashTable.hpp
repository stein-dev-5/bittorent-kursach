#pragma once

#include "core/Identifiers.hpp"
#include "dht/NodeGrid.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace kursach {

class DistributedHashTable final {
public:
  explicit DistributedHashTable(NodeGrid grid);

  void announcePeer(const InfoHash& infoHash, const PeerEndpoint& peer, std::size_t atNode);
  std::vector<PeerEndpoint> getPeers(const InfoHash& infoHash, std::size_t fromNode) const;
  std::size_t nodeCount() const;

private:
  struct InfoHashHasher final {
    std::size_t operator()(const InfoHash& value) const noexcept;
  };

  struct NodeStorage final {
    std::unordered_map<InfoHash, std::vector<PeerEndpoint>, InfoHashHasher> peersByHash;
  };

  std::vector<std::size_t> walk(std::size_t fromNode, std::size_t steps) const;
  std::vector<PeerEndpoint> mergeUnique(const std::vector<PeerEndpoint>& a,
                                        const std::vector<PeerEndpoint>& b) const;

  NodeGrid grid_;
  std::vector<NodeStorage> nodes_;
};

}

