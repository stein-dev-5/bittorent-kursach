#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace kursach {

class Crc32 final {
public:
  static std::uint32_t of(std::span<const std::uint8_t> bytes);
};

}

