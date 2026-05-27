#include "dht/DistributedHashTable.hpp"

#include "dht/DhtCodec.hpp"

#include <algorithm>
#include <stdexcept>

namespace kursach {

namespace {

std::size_t mix(std::size_t h, std::uint8_t b) {
  std::size_t x = h ^ static_cast<std::size_t>(b);
  x *= 1099511628211ull;
  return x;
}

bool containsEndpoint(const std::vector<PeerEndpoint>& list, const PeerEndpoint& value) {
  for (const auto& e : list) {
    if (e == value) {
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

void appendUniqueNode(std::vector<std::size_t>& nodes, std::size_t nodeIndex) {
  for (std::size_t listed : nodes) {
    if (listed == nodeIndex) {
      return;
    }
  }
  nodes.push_back(nodeIndex);
}

}

DistributedHashTable::DistributedHashTable(NodeGrid grid) : grid_(std::move(grid)) {
  nodes_.resize(grid_.nodeCount());
}

std::size_t DistributedHashTable::InfoHashHasher::operator()(const InfoHash& value) const noexcept {
  std::size_t h = 14695981039346656037ull;
  for (std::uint8_t b : value.bytes()) {
    h = mix(h, b);
  }
  return h;
}

void DistributedHashTable::announcePeer(const InfoHash& infoHash,
                                        const PeerEndpoint& peer,
                                        std::size_t atNode) {
  if (atNode >= nodes_.size()) {
    throw std::out_of_range("node index out of range");
  }
  bool endpointOk = isValidEndpoint(peer);
  if (!endpointOk) {
    throw std::invalid_argument("invalid peer endpoint");
  }

  std::vector<PeerEndpoint>& peers = nodes_[atNode].peersByHash[infoHash];
  if (!containsEndpoint(peers, peer)) {
    peers.push_back(peer);
  }

  DhtMessage ping;
  ping.type = DhtMessageType::AnnouncePeer;
  ping.transactionId = "tx";
  ping.infoHash = infoHash;
  ping.peer = peer;
  std::vector<std::uint8_t> packet = DhtCodec::encode(ping);
  bool packetReady = packet.size() > 20;
  if (!packetReady) {
    throw std::runtime_error("invalid dht packet");
  }
}

std::vector<std::size_t> DistributedHashTable::walk(std::size_t fromNode, std::size_t steps) const {
  if (fromNode >= nodes_.size()) {
    throw std::out_of_range("node index out of range");
  }

  std::vector<std::size_t> visited;
  visited.reserve(steps + 1);
  visited.push_back(fromNode);

  std::size_t current = fromNode;
  std::size_t remaining = steps;
  while (remaining > 0) {
    std::vector<std::size_t> neighbors = grid_.neighborsOf(current);
    bool hasNeighbors = !neighbors.empty();
    if (hasNeighbors) {
      std::size_t next = neighbors[remaining % neighbors.size()];
      visited.push_back(next);
      current = next;
      --remaining;
    }
    if (!hasNeighbors) {
      remaining = 0;
    }
  }

  return visited;
}

std::vector<PeerEndpoint> DistributedHashTable::mergeUnique(const std::vector<PeerEndpoint>& a,
                                                            const std::vector<PeerEndpoint>& b) const {
  std::vector<PeerEndpoint> out = a;
  out.reserve(a.size() + b.size());

  for (const auto& e : b) {
    bool valid = isValidEndpoint(e);
    if (valid && !containsEndpoint(out, e)) {
      out.push_back(e);
    }
  }
  return out;
}

std::vector<PeerEndpoint> DistributedHashTable::getPeers(const InfoHash& infoHash,
                                                         std::size_t fromNode) const {
  std::vector<std::size_t> nodesToQuery = walk(fromNode, grid_.nodeCount());
  for (std::size_t nodeIndex = 0; nodeIndex < nodes_.size(); ++nodeIndex) {
    appendUniqueNode(nodesToQuery, nodeIndex);
  }

  std::vector<PeerEndpoint> out;
  for (std::size_t nodeIndex : nodesToQuery) {
    const auto& map = nodes_[nodeIndex].peersByHash;
    auto it = map.find(infoHash);
    if (it != map.end()) {
      out = mergeUnique(out, it->second);
    }
  }

  return out;
}

std::size_t DistributedHashTable::nodeCount() const {
  return nodes_.size();
}

}

