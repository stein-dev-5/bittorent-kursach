#include "core/Bitfield.hpp"

#include <stdexcept>

namespace kursach {

Bitfield::Bitfield(std::size_t bitCount) : bitCount_(bitCount) {
  std::size_t byteCount = (bitCount + 7u) / 8u;
  bytes_.assign(byteCount, 0);
}

std::size_t Bitfield::bitCount() const {
  return bitCount_;
}

bool Bitfield::has(std::size_t index) const {
  if (index >= bitCount_) {
    throw std::out_of_range("bitfield index out of range");
  }

  std::size_t byteIndex = index / 8u;
  std::size_t bitIndex = index % 8u;
  std::uint8_t mask = static_cast<std::uint8_t>(1u << bitIndex);
  return (bytes_[byteIndex] & mask) != 0;
}

void Bitfield::set(std::size_t index, bool value) {
  if (index >= bitCount_) {
    throw std::out_of_range("bitfield index out of range");
  }

  std::size_t byteIndex = index / 8u;
  std::size_t bitIndex = index % 8u;
  std::uint8_t mask = static_cast<std::uint8_t>(1u << bitIndex);

  if (value) {
    bytes_[byteIndex] = static_cast<std::uint8_t>(bytes_[byteIndex] | mask);
    return;
  }

  bytes_[byteIndex] = static_cast<std::uint8_t>(bytes_[byteIndex] & static_cast<std::uint8_t>(~mask));
}

std::size_t Bitfield::countOnes() const {
  std::size_t total = 0;
  for (std::uint8_t byte : bytes_) {
    std::uint8_t c = byte;
    for (int i = 0; i < 8; ++i) {
      total += static_cast<std::size_t>(c & 1u);
      c = static_cast<std::uint8_t>(c >> 1u);
    }
  }

  std::size_t extraBits = (bytes_.size() * 8u) - bitCount_;
  if (extraBits == 0) {
    return total;
  }

  std::size_t maxTotal = bitCount_;
  if (total > maxTotal) {
    return maxTotal;
  }
  return total;
}

}

