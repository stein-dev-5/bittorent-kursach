#pragma once

#include "core/Bitfield.hpp"
#include "core/Crc32.hpp"
#include "core/Identifiers.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace kursach {

class PeerNetworkStack;

struct Block final {
  std::uint32_t piece = 0;
  std::uint32_t offset = 0;
  std::vector<std::uint8_t> data;
  std::uint32_t crc32 = 0;
};

class Peer final {
public:
  Peer(PeerEndpoint endpoint, PeerId peerId, InfoHash infoHash, Bitfield availablePieces);

  const PeerEndpoint& endpoint() const;
  const PeerId& peerId() const;
  const Bitfield& pieces() const;
  const InfoHash& infoHash() const;

  void addBlock(const Block& block);
  std::optional<Block> readBlock(std::uint32_t piece, std::uint32_t offset, std::uint32_t length) const;

private:
  PeerEndpoint endpoint_;
  PeerId peerId_;
  InfoHash infoHash_;
  Bitfield pieces_;
  std::vector<Block> blocks_;
};

class ConnectionManager final {
public:
  ConnectionManager();
  ConnectionManager(ConnectionManager&& other) noexcept;
  ConnectionManager& operator=(ConnectionManager&& other) noexcept;
  ~ConnectionManager();

  void enablePeerNetwork(PeerId selfId);
  void addPeer(Peer peer);
  bool hasPeer(const PeerEndpoint& peer) const;
  std::vector<PeerEndpoint> knownPeers() const;
  std::vector<Bitfield> peersBitfields() const;
  bool peerHasPiece(const PeerEndpoint& peer, std::size_t pieceIndex) const;

  std::optional<PeerId> handshake(const PeerEndpoint& peer, const InfoHash& expectedHash) const;
  std::optional<Block> requestBlock(const PeerEndpoint& peer,
                                    const InfoHash& expectedHash,
                                    std::uint32_t piece,
                                    std::uint32_t offset,
                                    std::uint32_t length) const;

  std::size_t tcpBlockDownloads() const;
  bool peerNetworkEnabled() const;

private:
  std::optional<PeerId> handshakeLocal(const Peer* found, const InfoHash& expectedHash) const;
  std::optional<Block> requestBlockLocal(const Peer* found,
                                         std::uint32_t piece,
                                         std::uint32_t offset,
                                         std::uint32_t length) const;
  const Peer* findPeer(const PeerEndpoint& endpoint) const;

  std::unique_ptr<PeerNetworkStack> network_;
  std::vector<Peer> peers_;
  mutable std::size_t tcpBlockDownloads_ = 0;
};

}
