#pragma once

#include "net/UdpSocket.hpp"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace kursach {

class DatagramHub final {
public:
  void registerPort(std::uint16_t port);
  bool route(std::uint16_t targetPort, Datagram datagram);
  std::vector<Datagram> drain(std::uint16_t port);

private:
  std::unordered_map<std::uint16_t, std::vector<Datagram>> mailboxes_;
};

}
