#pragma once

#include "core/Bitfield.hpp"

#include <cstddef>
#include <memory>
#include <vector>

namespace kursach {

class PiecePickingStrategy {
public:
  virtual ~PiecePickingStrategy() = default;
  virtual std::size_t chooseNextPiece(const Bitfield& localHave,
                                      const std::vector<Bitfield>& peersHave) const = 0;
};

class SequentialPiecePicking final : public PiecePickingStrategy {
public:
  std::size_t chooseNextPiece(const Bitfield& localHave,
                              const std::vector<Bitfield>& peersHave) const override;
};

class RarestFirstPiecePicking final : public PiecePickingStrategy {
public:
  std::size_t chooseNextPiece(const Bitfield& localHave,
                              const std::vector<Bitfield>& peersHave) const override;
};

}

