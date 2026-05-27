#include "protocol/PeerChannel.hpp"

namespace kursach {

std::size_t PeerChannel::BlockKeyHasher::operator()(const BlockKey& key) const noexcept {
  std::size_t h = static_cast<std::size_t>(key.piece);
  h = (h * 1315423911u) ^ static_cast<std::size_t>(key.offset);
  h = (h * 1315423911u) ^ static_cast<std::size_t>(key.length);
  return h;
}

bool PeerChannel::BlockKeyEqual::operator()(const BlockKey& a, const BlockKey& b) const {
  return a.equals(b);
}

std::size_t PeerChannel::EndpointKeyHasher::operator()(const EndpointKey& key) const noexcept {
  std::size_t h = std::hash<std::string>{}(key.host);
  h = (h * 1315423911u) ^ static_cast<std::size_t>(key.port);
  return h;
}

bool PeerChannel::EndpointKeyEqual::operator()(const EndpointKey& a, const EndpointKey& b) const {
  return a.equals(b);
}

void PeerChannel::registerPeer(const PeerEndpoint& endpoint) {
  EndpointKey key{endpoint.host, endpoint.port};
  peers_[key];
}

void PeerChannel::pushBlock(const PeerEndpoint& endpoint, const Block& block) {
  EndpointKey key{endpoint.host, endpoint.port};
  peers_[key].push_back(block);
}

std::optional<Block> PeerChannel::pullBlock(const PeerEndpoint& endpoint,
                                            std::uint32_t piece,
                                            std::uint32_t offset,
                                            std::uint32_t length) const {
  EndpointKey key{endpoint.host, endpoint.port};
  auto it = peers_.find(key);
  bool foundPeer = it != peers_.end();
  if (!foundPeer) {
    return std::nullopt;
  }

  for (const Block& block : it->second) {
    bool samePiece = block.piece == piece;
    bool sameOffset = block.offset == offset;
    bool sameLength = block.data.size() == length;
    if (samePiece && sameOffset && sameLength) {
      return block;
    }
  }
  return std::nullopt;
}

}
