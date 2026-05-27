#include "session/PiecePicking.hpp"

#include "storage/FragmentRarity.hpp"

#include <stdexcept>

namespace kursach {

namespace {

std::size_t pieceCountFrom(const Bitfield& localHave, const std::vector<Bitfield>& peersHave) {
  std::size_t count = localHave.bitCount();
  for (const auto& bf : peersHave) {
    if (bf.bitCount() != count) {
      throw std::invalid_argument("bitfield sizes must match");
    }
  }
  return count;
}

bool anyPeerHas(const std::vector<Bitfield>& peersHave, std::size_t pieceIndex) {
  for (const auto& bf : peersHave) {
    if (bf.has(pieceIndex)) {
      return true;
    }
  }
  return false;
}

}

std::size_t SequentialPiecePicking::chooseNextPiece(const Bitfield& localHave,
                                                    const std::vector<Bitfield>& peersHave) const {
  std::size_t pieceCount = pieceCountFrom(localHave, peersHave);

  for (std::size_t i = 0; i < pieceCount; ++i) {
    bool neededPiece = !localHave.has(i);
    bool availablePiece = anyPeerHas(peersHave, i);
    if (neededPiece && availablePiece) {
      return i;
    }
  }

  return pieceCount;
}

std::size_t RarestFirstPiecePicking::chooseNextPiece(const Bitfield& localHave,
                                                     const std::vector<Bitfield>& peersHave) const {
  pieceCountFrom(localHave, peersHave);
  return FragmentRarity::findRarestPiece(localHave, peersHave);
}

}

