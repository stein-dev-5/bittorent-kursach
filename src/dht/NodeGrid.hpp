#pragma once

#include "core/Identifiers.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace kursach {

struct GridPoint final {
  int x = 0;
  int y = 0;
};

class NodeGrid final {
public:
  NodeGrid(int width, int height);

  std::size_t nodeCount() const;
  GridPoint pointOf(std::size_t nodeIndex) const;
  std::vector<std::size_t> neighborsOf(std::size_t nodeIndex) const;

private:
  int width_ = 0;
  int height_ = 0;
};

}

