#pragma once

#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace kursach {

struct TcpPacket final {
  std::uint16_t fromPort = 0;
  std::vector<std::uint8_t> data;
};

class TcpHub final {
public:
  void registerPort(std::uint16_t port);
  bool send(std::uint16_t fromPort, std::uint16_t toPort, std::span<const std::uint8_t> data);
  std::vector<TcpPacket> takePackets(std::uint16_t port);

private:
  std::unordered_map<std::uint16_t, std::vector<TcpPacket>> mailboxes_;
};

}
