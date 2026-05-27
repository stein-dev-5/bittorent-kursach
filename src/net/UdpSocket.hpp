#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace kursach {

struct Datagram final {
  std::vector<std::uint8_t> data;
  std::string host;
  std::uint16_t port = 0;
};

class UdpSocket final {
public:
  UdpSocket();
  ~UdpSocket();

  bool bindPort(std::uint16_t port);
  bool sendTo(std::span<const std::uint8_t> data, const std::string& host, std::uint16_t port);
  std::optional<Datagram> receive();

  std::uint16_t boundPort() const;

private:
  bool ready_ = false;
  std::uint16_t boundPort_ = 0;
  std::uintptr_t socketHandle_ = 0;
};

}
