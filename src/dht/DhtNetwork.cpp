#include "dht/DhtNetwork.hpp"

namespace kursach {

DhtNetwork::DhtNetwork(DatagramHub& hub) : hub_(hub) {}

bool DhtNetwork::bindNode(std::uint16_t port) {
  hub_.registerPort(port);
  bool bound = socket_.bindPort(port);
  if (bound) {
    localPort_ = port;
  }
  return bound;
}

bool DhtNetwork::sendMessage(const DhtMessage& message, const std::string& host, std::uint16_t port) {
  std::vector<std::uint8_t> packet = DhtCodec::encode(message);
  bool sentSocket = socket_.sendTo(packet, host, port);
  Datagram datagram;
  datagram.data = packet;
  datagram.host = host;
  datagram.port = port;
  bool routed = hub_.route(port, std::move(datagram));
  return sentSocket && routed;
}

std::optional<DhtMessage> DhtNetwork::receiveMessage() {
  std::vector<Datagram> local = hub_.drain(localPort_);
  if (!local.empty()) {
    return DhtCodec::decode(local.front().data);
  }

  std::optional<Datagram> socketDatagram = socket_.receive();
  bool hasDatagram = socketDatagram.has_value();
  if (!hasDatagram) {
    return std::nullopt;
  }
  return DhtCodec::decode(socketDatagram->data);
}

}
