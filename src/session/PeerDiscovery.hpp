#pragma once

#include "core/Identifiers.hpp"
#include "dht/DistributedHashTable.hpp"
#include "torrent/TrackerClient.hpp"

#include <cstddef>
#include <vector>

namespace kursach {

class PeerDiscovery final {
public:
  PeerDiscovery(TrackerClient tracker, const DistributedHashTable& dht);

  std::vector<PeerEndpoint> discover(const InfoHash& infoHash,
                                     const PeerId& selfId,
                                     std::size_t dhtNodeIndex) const;

private:
  std::vector<PeerEndpoint> mergeUnique(const std::vector<PeerEndpoint>& left,
                                        const std::vector<PeerEndpoint>& right) const;

  TrackerClient tracker_;
  const DistributedHashTable& dht_;
};

}
