#include "net/TcpHub.hpp"

namespace kursach {

void TcpHub::registerPort(std::uint16_t port) {
  mailboxes_[port];
}

bool TcpHub::send(std::uint16_t fromPort, std::uint16_t toPort, std::span<const std::uint8_t> data) {
  registerPort(fromPort);
  registerPort(toPort);
  auto it = mailboxes_.find(toPort);
  bool exists = it != mailboxes_.end();
  if (!exists) {
    return false;
  }
  TcpPacket packet;
  packet.fromPort = fromPort;
  packet.data.assign(data.begin(), data.end());
  it->second.push_back(std::move(packet));
  return true;
}

std::vector<TcpPacket> TcpHub::takePackets(std::uint16_t port) {
  auto it = mailboxes_.find(port);
  bool exists = it != mailboxes_.end();
  if (!exists) {
    return {};
  }
  std::vector<TcpPacket> out = std::move(it->second);
  it->second.clear();
  return out;
}

}
