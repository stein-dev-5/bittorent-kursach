#include "session/PeerNetworkStack.hpp"

namespace kursach {

PeerNetworkStack::PeerNetworkStack()
    : selfId_(PeerId::fromBytes(std::array<std::uint8_t, 20>{})),
      transport_(hub_) {}

void PeerNetworkStack::configure(PeerId selfId) {
  selfId_ = std::move(selfId);
  enabled_ = true;
}

bool PeerNetworkStack::enabled() const {
  return enabled_;
}

std::uint16_t PeerNetworkStack::allocateClientPort() {
  std::uint16_t port = nextClientPort_;
  nextClientPort_ += 1;
  return port;
}

void PeerNetworkStack::hostPeer(const Peer& peer) {
  Peer hosted = peer;
  service_.attach(hub_, peer.endpoint().port, std::move(hosted));
}

std::optional<PeerId> PeerNetworkStack::handshake(const PeerEndpoint& peer,
                                                  const InfoHash& expectedHash) {
  if (!enabled_) {
    return std::nullopt;
  }
  std::uint16_t clientPort = allocateClientPort();
  return transport_.handshake(peer, expectedHash, selfId_, clientPort, service_, peer.port);
}

std::optional<Block> PeerNetworkStack::requestBlock(const PeerEndpoint& peer,
                                                    const InfoHash& expectedHash,
                                                    std::uint32_t piece,
                                                    std::uint32_t offset,
                                                    std::uint32_t length) {
  if (!enabled_) {
    return std::nullopt;
  }
  std::uint16_t clientPort = allocateClientPort();
  return transport_.requestBlock(peer,
                                 expectedHash,
                                 selfId_,
                                 clientPort,
                                 service_,
                                 peer.port,
                                 piece,
                                 offset,
                                 length);
}

}
