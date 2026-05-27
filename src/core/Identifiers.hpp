#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace kursach {

class PeerId final {
public:
  static PeerId fromBytes(const std::array<std::uint8_t, 20>& bytes);
  const std::array<std::uint8_t, 20>& bytes() const;
  std::string hex() const;

private:
  explicit PeerId(std::array<std::uint8_t, 20> bytes);
  std::array<std::uint8_t, 20> bytes_;
};

class InfoHash final {
public:
  static InfoHash fromBytes(const std::array<std::uint8_t, 20>& bytes);
  const std::array<std::uint8_t, 20>& bytes() const;
  std::string hex() const;

  friend bool operator==(const InfoHash& a, const InfoHash& b);

private:
  explicit InfoHash(std::array<std::uint8_t, 20> bytes);
  std::array<std::uint8_t, 20> bytes_;
};

struct PeerEndpoint final {
  std::string host;
  std::uint16_t port = 0;

  friend bool operator==(const PeerEndpoint& a, const PeerEndpoint& b);
};

std::string toHex(std::span<const std::uint8_t> bytes);

}

