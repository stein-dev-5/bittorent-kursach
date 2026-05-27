#include "net/DatagramHub.hpp"

namespace kursach {

void DatagramHub::registerPort(std::uint16_t port) {
  mailboxes_[port];
}

bool DatagramHub::route(std::uint16_t targetPort, Datagram datagram) {
  auto it = mailboxes_.find(targetPort);
  bool exists = it != mailboxes_.end();
  if (!exists) {
    return false;
  }
  it->second.push_back(std::move(datagram));
  return true;
}

std::vector<Datagram> DatagramHub::drain(std::uint16_t port) {
  auto it = mailboxes_.find(port);
  bool exists = it != mailboxes_.end();
  if (!exists) {
    return {};
  }
  std::vector<Datagram> out = std::move(it->second);
  it->second.clear();
  return out;
}

}
