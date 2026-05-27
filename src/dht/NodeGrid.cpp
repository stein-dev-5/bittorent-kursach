#include "dht/NodeGrid.hpp"

#include <stdexcept>

namespace kursach {

namespace {

void addNeighbor(std::vector<std::size_t>& out, int x, int y, int width, int height) {
  bool inX = x >= 0 && x < width;
  bool inY = y >= 0 && y < height;
  if (!inX || !inY) {
    return;
  }
  std::size_t index = static_cast<std::size_t>(y * width + x);
  out.push_back(index);
}

}

NodeGrid::NodeGrid(int width, int height) : width_(width), height_(height) {
  if (width_ <= 0 || height_ <= 0) {
    throw std::invalid_argument("grid size must be positive");
  }
}

std::size_t NodeGrid::nodeCount() const {
  return static_cast<std::size_t>(width_ * height_);
}

GridPoint NodeGrid::pointOf(std::size_t nodeIndex) const {
  std::size_t count = nodeCount();
  if (nodeIndex >= count) {
    throw std::out_of_range("node index out of range");
  }

  int i = static_cast<int>(nodeIndex);
  GridPoint p;
  p.x = i % width_;
  p.y = i / width_;
  return p;
}

std::vector<std::size_t> NodeGrid::neighborsOf(std::size_t nodeIndex) const {
  GridPoint p = pointOf(nodeIndex);

  std::vector<std::size_t> neighbors;
  neighbors.reserve(4);

  addNeighbor(neighbors, p.x - 1, p.y, width_, height_);
  addNeighbor(neighbors, p.x + 1, p.y, width_, height_);
  addNeighbor(neighbors, p.x, p.y - 1, width_, height_);
  addNeighbor(neighbors, p.x, p.y + 1, width_, height_);

  return neighbors;
}

}

