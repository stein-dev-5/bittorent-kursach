#include "net/Winsock.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#endif

#include <stdexcept>

namespace kursach {

namespace {

bool winsockReady = false;

}

void ensureWinsock() {
#ifdef _WIN32
  if (!winsockReady) {
    WSADATA data{};
    int code = WSAStartup(MAKEWORD(2, 2), &data);
    if (code != 0) {
      throw std::runtime_error("wsastartup failed");
    }
    winsockReady = true;
  }
#endif
}

}
