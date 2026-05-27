#include "session/PeerDiscovery.hpp"

namespace kursach {

namespace {

bool containsPeer(const std::vector<PeerEndpoint>& list, const PeerEndpoint& peer) {
  for (const PeerEndpoint& item : list) {
    if (item == peer) {
      return true;
    }
  }
  return false;
}

bool isValidEndpoint(const PeerEndpoint& peer) {
  bool hostOk = !peer.host.empty();
  bool portOk = peer.port > 0u;
  return hostOk && portOk;
}

}

PeerDiscovery::PeerDiscovery(TrackerClient tracker, const DistributedHashTable& dht)
    : tracker_(std::move(tracker)), dht_(dht) {}

std::vector<PeerEndpoint> PeerDiscovery::mergeUnique(const std::vector<PeerEndpoint>& left,
                                                     const std::vector<PeerEndpoint>& right) const {
  std::vector<PeerEndpoint> out = left;
  for (const PeerEndpoint& peer : right) {
    bool valid = isValidEndpoint(peer);
    if (valid && !containsPeer(out, peer)) {
      out.push_back(peer);
    }
  }
  return out;
}

std::vector<PeerEndpoint> PeerDiscovery::discover(const InfoHash& infoHash,
                                                  const PeerId& selfId,
                                                  std::size_t dhtNodeIndex) const {
  std::vector<PeerEndpoint> trackerPeers = tracker_.announce(infoHash, selfId);
  std::vector<PeerEndpoint> dhtPeers = dht_.getPeers(infoHash, dhtNodeIndex);
  std::vector<PeerEndpoint> validTracker;
  for (const PeerEndpoint& peer : trackerPeers) {
    bool valid = isValidEndpoint(peer);
    if (valid) {
      validTracker.push_back(peer);
    }
  }
  return mergeUnique(validTracker, dhtPeers);
}

}
