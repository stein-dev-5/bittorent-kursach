#pragma once

#include "core/Identifiers.hpp"
#include "net/TcpHub.hpp"
#include "protocol/PeerTcpService.hpp"
#include "protocol/PeerTransport.hpp"
#include "session/ConnectionManager.hpp"

#include <cstdint>
#include <optional>

namespace kursach {

class PeerNetworkStack final {
public:
  PeerNetworkStack();

  void configure(PeerId selfId);
  void hostPeer(const Peer& peer);
  std::optional<PeerId> handshake(const PeerEndpoint& peer, const InfoHash& expectedHash);
  std::optional<Block> requestBlock(const PeerEndpoint& peer,
                                    const InfoHash& expectedHash,
                                    std::uint32_t piece,
                                    std::uint32_t offset,
                                    std::uint32_t length);
  bool enabled() const;

private:
  std::uint16_t allocateClientPort();

  bool enabled_ = false;
  PeerId selfId_;
  TcpHub hub_;
  PeerTcpService service_;
  PeerTransport transport_;
  std::uint16_t nextClientPort_ = 30000;
};

}
