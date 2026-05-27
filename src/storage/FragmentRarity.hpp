#pragma once

#include "core/Bitfield.hpp"

#include <cstddef>
#include <vector>

namespace kursach {

class FragmentRarity final {
public:
  static std::size_t countPeersWithPiece(const std::vector<Bitfield>& peersHave, std::size_t pieceIndex);
  static std::size_t findRarestPiece(const Bitfield& localHave, const std::vector<Bitfield>& peersHave);
};

}
