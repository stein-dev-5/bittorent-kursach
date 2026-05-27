#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kursach {

class Bitfield final {
public:
  explicit Bitfield(std::size_t bitCount);

  std::size_t bitCount() const;
  bool has(std::size_t index) const;
  void set(std::size_t index, bool value);
  std::size_t countOnes() const;

private:
  std::size_t bitCount_ = 0;
  std::vector<std::uint8_t> bytes_;
};

}

