#pragma once

#include "dht/DhtCodec.hpp"
#include "net/DatagramHub.hpp"
#include "net/UdpSocket.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace kursach {

class DhtNetwork final {
public:
  explicit DhtNetwork(DatagramHub& hub);

  bool bindNode(std::uint16_t port);
  bool sendMessage(const DhtMessage& message, const std::string& host, std::uint16_t port);
  std::optional<DhtMessage> receiveMessage();

private:
  DatagramHub& hub_;
  UdpSocket socket_;
  std::uint16_t localPort_ = 0;
};

}
