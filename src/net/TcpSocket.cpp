#include "net/TcpSocket.hpp"

#include "net/Winsock.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

namespace kursach {

TcpSocket::TcpSocket() {
  ensureWinsock();
}

TcpSocket::~TcpSocket() {
#ifdef _WIN32
  if (socketHandle_ != 0) {
    closesocket(static_cast<SOCKET>(socketHandle_));
    socketHandle_ = 0;
  }
#endif
}

bool TcpSocket::listenOn(std::uint16_t port) {
#ifdef _WIN32
  SOCKET sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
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

  int listenResult = ::listen(sock, 4);
  if (listenResult != 0) {
    closesocket(sock);
    return false;
  }

  socketHandle_ = static_cast<std::uintptr_t>(sock);
  localPort_ = port;
  ready_ = true;
  return true;
#else
  return false;
#endif
}

bool TcpSocket::connectTo(const std::string& host, std::uint16_t port) {
#ifdef _WIN32
  SOCKET sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock == INVALID_SOCKET) {
    return false;
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  inet_pton(AF_INET, host.c_str(), &address.sin_addr);

  int connectResult = ::connect(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address));
  if (connectResult != 0) {
    closesocket(sock);
    return false;
  }

  sockaddr_in local{};
  int localLength = sizeof(local);
  getsockname(sock, reinterpret_cast<sockaddr*>(&local), &localLength);
  localPort_ = ntohs(local.sin_port);

  socketHandle_ = static_cast<std::uintptr_t>(sock);
  ready_ = true;
  return true;
#else
  return false;
#endif
}

bool TcpSocket::sendBytes(std::span<const std::uint8_t> data) {
#ifdef _WIN32
  if (!ready_) {
    return false;
  }
  SOCKET sock = static_cast<SOCKET>(socketHandle_);
  int sent = ::send(sock, reinterpret_cast<const char*>(data.data()), static_cast<int>(data.size()), 0);
  return sent == static_cast<int>(data.size());
#else
  return false;
#endif
}

std::vector<std::uint8_t> TcpSocket::receiveAvailable() {
#ifdef _WIN32
  if (!ready_) {
    return {};
  }
  SOCKET sock = static_cast<SOCKET>(socketHandle_);
  u_long pending = 0;
  ioctlsocket(sock, FIONREAD, &pending);
  if (pending == 0) {
    return {};
  }
  std::vector<std::uint8_t> buffer(pending);
  int received = ::recv(sock, reinterpret_cast<char*>(buffer.data()), static_cast<int>(buffer.size()), 0);
  if (received <= 0) {
    return {};
  }
  buffer.resize(static_cast<std::size_t>(received));
  return buffer;
#else
  return {};
#endif
}

std::uint16_t TcpSocket::localPort() const {
  return localPort_;
}

}
