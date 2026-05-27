#include "core/Crc32.hpp"

namespace kursach {

namespace {

constexpr std::uint32_t polynomial = 0xEDB88320u;

std::uint32_t update(std::uint32_t crc, std::uint8_t data) {
  std::uint32_t c = crc ^ data;
  for (int i = 0; i < 8; ++i) {
    std::uint32_t mask = static_cast<std::uint32_t>(-(static_cast<std::int32_t>(c & 1u)));
    c = (c >> 1u) ^ (polynomial & mask);
  }
  return c;
}

}

std::uint32_t Crc32::of(std::span<const std::uint8_t> bytes) {
  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::uint8_t b : bytes) {
    crc = update(crc, b);
  }
  return crc ^ 0xFFFFFFFFu;
}

}

