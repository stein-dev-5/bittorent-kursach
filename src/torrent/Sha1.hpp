#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace kursach {

using Sha1Digest = std::array<std::uint8_t, 20>;

class Sha1 final {
public:
  Sha1();
  void update(std::span<const std::uint8_t> data);
  Sha1Digest finish();

  static Sha1Digest of(std::span<const std::uint8_t> data);

private:
  void transformBlock(const std::uint8_t block[64]);

  std::uint32_t state_[5] = {};
  std::uint64_t bitCount_ = 0;
  std::uint8_t buffer_[64] = {};
  std::size_t bufferUsed_ = 0;
};

}
