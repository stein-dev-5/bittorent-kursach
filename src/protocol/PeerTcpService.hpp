#pragma once

#include "core/Identifiers.hpp"
#include "net/TcpHub.hpp"
#include "session/ConnectionManager.hpp"

#include <cstdint>
#include <unordered_map>

namespace kursach {

class PeerTcpService final {
public:
  void attach(TcpHub& hub, std::uint16_t port, Peer peer);
  void poll(std::uint16_t port);

private:
  struct ServiceState final {
    ServiceState(TcpHub* hub, Peer peer, std::uint16_t port);

    TcpHub* hub = nullptr;
    Peer peer;
    std::uint16_t port = 0;
  };

  void handlePacket(ServiceState& state, std::uint16_t fromPort, std::span<const std::uint8_t> packet);

  std::unordered_map<std::uint16_t, ServiceState> services_;
};

}
