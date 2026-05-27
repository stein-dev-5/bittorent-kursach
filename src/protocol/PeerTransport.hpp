#pragma once

#include "core/Identifiers.hpp"
#include "net/TcpHub.hpp"
#include "session/ConnectionManager.hpp"

#include <cstdint>
#include <optional>

namespace kursach {

class PeerTcpService;

class PeerTransport final {
public:
  explicit PeerTransport(TcpHub& hub);

  std::optional<PeerId> handshake(const PeerEndpoint& peer,
                                  const InfoHash& expectedHash,
                                  const PeerId& selfId,
                                  std::uint16_t localPort,
                                  PeerTcpService& service,
                                  std::uint16_t serverPort);
  std::optional<Block> requestBlock(const PeerEndpoint& peer,
                                    const InfoHash& expectedHash,
                                    const PeerId& selfId,
                                    std::uint16_t localPort,
                                    PeerTcpService& service,
                                    std::uint16_t serverPort,
                                    std::uint32_t piece,
                                    std::uint32_t offset,
                                    std::uint32_t length);

private:
  TcpHub& hub_;
};

}
