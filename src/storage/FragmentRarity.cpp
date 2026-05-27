#include "storage/FragmentRarity.hpp"

#include <limits>

namespace kursach {

std::size_t FragmentRarity::countPeersWithPiece(const std::vector<Bitfield>& peersHave,
                                                std::size_t pieceIndex) {
  std::size_t count = 0;
  for (const Bitfield& peerField : peersHave) {
    bool hasPiece = peerField.has(pieceIndex);
    if (hasPiece) {
      count += 1;
    }
  }
  return count;
}

std::size_t FragmentRarity::findRarestPiece(const Bitfield& localHave,
                                           const std::vector<Bitfield>& peersHave) {
  std::size_t pieceCount = localHave.bitCount();
  std::size_t bestPiece = pieceCount;
  std::size_t bestRarity = std::numeric_limits<std::size_t>::max();

  for (std::size_t index = 0; index < pieceCount; ++index) {
    bool neededPiece = !localHave.has(index);
    std::size_t rarity = countPeersWithPiece(peersHave, index);
    bool availablePiece = rarity > 0;
    bool betterPiece = rarity < bestRarity;
    if (neededPiece && availablePiece && betterPiece) {
      bestRarity = rarity;
      bestPiece = index;
    }
  }

  return bestPiece;
}

}
