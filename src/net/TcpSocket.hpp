#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace kursach {

class TcpSocket final {
public:
  TcpSocket();
  ~TcpSocket();

  bool listenOn(std::uint16_t port);
  bool connectTo(const std::string& host, std::uint16_t port);
  bool sendBytes(std::span<const std::uint8_t> data);
  std::vector<std::uint8_t> receiveAvailable();

  std::uint16_t localPort() const;

private:
  bool ready_ = false;
  std::uint16_t localPort_ = 0;
  std::uintptr_t socketHandle_ = 0;
};

}
