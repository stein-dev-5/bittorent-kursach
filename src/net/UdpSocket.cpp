#include "net/UdpSocket.hpp"

#include "net/Winsock.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

namespace kursach {

UdpSocket::UdpSocket() {
  ensureWinsock();
}

UdpSocket::~UdpSocket() {
#ifdef _WIN32
  if (socketHandle_ != 0) {
    closesocket(static_cast<SOCKET>(socketHandle_));
    socketHandle_ = 0;
  }
#endif
}

bool UdpSocket::bindPort(std::uint16_t port) {
#ifdef _WIN32
  SOCKET sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock == INVALID_SOCKET) {
    return false;
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(port);

  int bindResult = ::bind(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address));
  if (bindResult != 0) {
    closesocket(sock);
    return false;
  }

  socketHandle_ = static_cast<std::uintptr_t>(sock);
  boundPort_ = port;
  ready_ = true;
  return true;
#else
  return false;
#endif
}

bool UdpSocket::sendTo(std::span<const std::uint8_t> data, const std::string& host, std::uint16_t port) {
#ifdef _WIN32
  if (!ready_) {
    return false;
  }

  SOCKET sock = static_cast<SOCKET>(socketHandle_);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  inet_pton(AF_INET, host.c_str(), &address.sin_addr);

  int sent = ::sendto(sock,
                      reinterpret_cast<const char*>(data.data()),
                      static_cast<int>(data.size()),
                      0,
                      reinterpret_cast<sockaddr*>(&address),
                      sizeof(address));
  return sent == static_cast<int>(data.size());
#else
  return false;
#endif
}

std::optional<Datagram> UdpSocket::receive() {
#ifdef _WIN32
  if (!ready_) {
    return std::nullopt;
  }

  SOCKET sock = static_cast<SOCKET>(socketHandle_);
  u_long pending = 0;
  ioctlsocket(sock, FIONREAD, &pending);
  if (pending == 0) {
    return std::nullopt;
  }

  std::vector<std::uint8_t> buffer(pending);
  sockaddr_in from{};
  int fromLength = sizeof(from);
  int received = ::recvfrom(sock,
                            reinterpret_cast<char*>(buffer.data()),
                            static_cast<int>(buffer.size()),
                            0,
                            reinterpret_cast<sockaddr*>(&from),
                            &fromLength);
  if (received <= 0) {
    return std::nullopt;
  }

  buffer.resize(static_cast<std::size_t>(received));
  Datagram datagram;
  datagram.data = std::move(buffer);
  datagram.host = "127.0.0.1";
  datagram.port = ntohs(from.sin_port);
  return datagram;
#else
  return std::nullopt;
#endif
}

std::uint16_t UdpSocket::boundPort() const {
  return boundPort_;
}

}
