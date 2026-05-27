#include "core/Identifiers.hpp"

#include <span>

namespace kursach {

namespace {

char toHexDigit(std::uint8_t value) {
  std::uint8_t masked = static_cast<std::uint8_t>(value & 0x0F);
  if (masked < 10) {
    return static_cast<char>('0' + masked);
  }
  return static_cast<char>('a' + (masked - 10));
}

}

std::string toHex(std::span<const std::uint8_t> bytes) {
  std::string out;
  out.resize(bytes.size() * 2);

  std::size_t index = 0;
  for (std::uint8_t b : bytes) {
    out[index] = toHexDigit(static_cast<std::uint8_t>(b >> 4));
    out[index + 1] = toHexDigit(b);
    index += 2;
  }

  return out;
}

PeerId PeerId::fromBytes(const std::array<std::uint8_t, 20>& bytes) {
  return PeerId(bytes);
}

PeerId::PeerId(std::array<std::uint8_t, 20> bytes) : bytes_(bytes) {}

const std::array<std::uint8_t, 20>& PeerId::bytes() const {
  return bytes_;
}

std::string PeerId::hex() const {
  return toHex(bytes_);
}

InfoHash InfoHash::fromBytes(const std::array<std::uint8_t, 20>& bytes) {
  return InfoHash(bytes);
}

InfoHash::InfoHash(std::array<std::uint8_t, 20> bytes) : bytes_(bytes) {}

const std::array<std::uint8_t, 20>& InfoHash::bytes() const {
  return bytes_;
}

std::string InfoHash::hex() const {
  return toHex(bytes_);
}

bool operator==(const InfoHash& a, const InfoHash& b) {
  return a.bytes_ == b.bytes_;
}

bool operator==(const PeerEndpoint& a, const PeerEndpoint& b) {
  if (a.port != b.port) {
    return false;
  }
  return a.host == b.host;
}

}

