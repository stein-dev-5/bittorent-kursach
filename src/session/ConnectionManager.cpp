#include "session/ConnectionManager.hpp"

#include "protocol/PeerWireCodec.hpp"
#include "session/PeerNetworkStack.hpp"

namespace kursach {

namespace {

std::optional<PeerId> tryTcpHandshake(PeerNetworkStack* network,
                                      const PeerEndpoint& peer,
                                      const InfoHash& expectedHash) {
  if (network == nullptr) {
    return std::nullopt;
  }
  return network->handshake(peer, expectedHash);
}

std::optional<Block> tryTcpBlock(PeerNetworkStack* network,
                                 const PeerEndpoint& peer,
                                 const InfoHash& expectedHash,
                                 std::uint32_t piece,
                                 std::uint32_t offset,
                                 std::uint32_t length) {
  if (network == nullptr) {
    return std::nullopt;
  }
  return network->requestBlock(peer, expectedHash, piece, offset, length);
}

}

ConnectionManager::ConnectionManager() = default;

ConnectionManager::ConnectionManager(ConnectionManager&& other) noexcept = default;

ConnectionManager& ConnectionManager::operator=(ConnectionManager&& other) noexcept = default;

ConnectionManager::~ConnectionManager() = default;

Peer::Peer(PeerEndpoint endpoint, PeerId peerId, InfoHash infoHash, Bitfield availablePieces)
    : endpoint_(std::move(endpoint)),
      peerId_(std::move(peerId)),
      infoHash_(std::move(infoHash)),
      pieces_(std::move(availablePieces)) {}

const PeerEndpoint& Peer::endpoint() const {
  return endpoint_;
}

const PeerId& Peer::peerId() const {
  return peerId_;
}

const Bitfield& Peer::pieces() const {
  return pieces_;
}

const InfoHash& Peer::infoHash() const {
  return infoHash_;
}

void Peer::addBlock(const Block& block) {
  blocks_.push_back(block);
}

std::optional<Block> Peer::readBlock(std::uint32_t piece,
                                     std::uint32_t offset,
                                     std::uint32_t length) const {
  for (const Block& block : blocks_) {
    bool samePiece = block.piece == piece;
    bool sameOffset = block.offset == offset;
    bool sameLength = block.data.size() == length;
    if (samePiece && sameOffset && sameLength) {
      return block;
    }
  }
  return std::nullopt;
}

void ConnectionManager::enablePeerNetwork(PeerId selfId) {
  network_ = std::make_unique<PeerNetworkStack>();
  network_->configure(std::move(selfId));
}

bool ConnectionManager::peerNetworkEnabled() const {
  bool hasNetwork = network_ != nullptr;
  if (!hasNetwork) {
    return false;
  }
  return network_->enabled();
}

void ConnectionManager::addPeer(Peer peer) {
  if (network_ != nullptr) {
    network_->hostPeer(peer);
  }
  peers_.push_back(std::move(peer));
}

bool ConnectionManager::hasPeer(const PeerEndpoint& peer) const {
  return findPeer(peer) != nullptr;
}

std::vector<PeerEndpoint> ConnectionManager::knownPeers() const {
  std::vector<PeerEndpoint> out;
  out.reserve(peers_.size());
  for (const Peer& peer : peers_) {
    out.push_back(peer.endpoint());
  }
  return out;
}

std::vector<Bitfield> ConnectionManager::peersBitfields() const {
  std::vector<Bitfield> out;
  out.reserve(peers_.size());
  for (const Peer& peer : peers_) {
    out.push_back(peer.pieces());
  }
  return out;
}

bool ConnectionManager::peerHasPiece(const PeerEndpoint& peer, std::size_t pieceIndex) const {
  const Peer* found = findPeer(peer);
  bool peerExists = found != nullptr;
  if (!peerExists) {
    return false;
  }
  return found->pieces().has(pieceIndex);
}

const Peer* ConnectionManager::findPeer(const PeerEndpoint& endpoint) const {
  for (const Peer& peer : peers_) {
    if (peer.endpoint() == endpoint) {
      return &peer;
    }
  }
  return nullptr;
}

std::optional<PeerId> ConnectionManager::handshakeLocal(const Peer* found,
                                                        const InfoHash& expectedHash) const {
  std::vector<std::uint8_t> packet =
      PeerWireCodec::encodeHandshake(found->infoHash(), found->peerId());
  bool wireOk = PeerWireCodec::handshakeMatches(expectedHash, packet);
  bool hashAccepted = found->infoHash() == expectedHash;
  if (wireOk && hashAccepted) {
    return found->peerId();
  }
  return std::nullopt;
}

std::optional<PeerId> ConnectionManager::handshake(const PeerEndpoint& peer,
                                                   const InfoHash& expectedHash) const {
  const Peer* found = findPeer(peer);
  bool peerExists = found != nullptr;
  if (!peerExists) {
    return std::nullopt;
  }

  std::optional<PeerId> tcpPeerId = tryTcpHandshake(network_.get(), peer, expectedHash);
  if (tcpPeerId.has_value()) {
    return tcpPeerId;
  }

  return handshakeLocal(found, expectedHash);
}

std::optional<Block> ConnectionManager::requestBlockLocal(const Peer* found,
                                                            std::uint32_t piece,
                                                            std::uint32_t offset,
                                                            std::uint32_t length) const {
  std::optional<Block> block = found->readBlock(piece, offset, length);
  bool hasBlock = block.has_value();
  if (!hasBlock) {
    return std::nullopt;
  }

  std::uint32_t crc = Crc32::of(block->data);
  bool ok = crc == block->crc32;
  if (!ok) {
    return std::nullopt;
  }
  return block;
}

std::optional<Block> ConnectionManager::requestBlock(const PeerEndpoint& peer,
                                                       const InfoHash& expectedHash,
                                                       std::uint32_t piece,
                                                       std::uint32_t offset,
                                                       std::uint32_t length) const {
  const Peer* found = findPeer(peer);
  bool peerExists = found != nullptr;
  if (!peerExists) {
    return std::nullopt;
  }

  std::optional<Block> tcpBlock =
      tryTcpBlock(network_.get(), peer, expectedHash, piece, offset, length);
  if (tcpBlock.has_value()) {
    tcpBlockDownloads_ += 1;
    return tcpBlock;
  }

  return requestBlockLocal(found, piece, offset, length);
}

std::size_t ConnectionManager::tcpBlockDownloads() const {
  return tcpBlockDownloads_;
}

}
