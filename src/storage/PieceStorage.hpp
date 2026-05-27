#pragma once

#include "core/Bitfield.hpp"
#include "session/ConnectionManager.hpp"
#include "torrent/PieceVerifier.hpp"

#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace kursach {

class PieceStorage final {
public:
  PieceStorage(Bitfield have, PieceVerifier verifier, std::uint32_t pieceLength);

  const Bitfield& have() const;
  bool storeVerifiedBlock(const Block& block);

private:
  struct PieceKey final {
    std::uint32_t piece = 0;
    std::uint32_t offset = 0;

    bool equals(const PieceKey& other) const {
      bool samePiece = piece == other.piece;
      bool sameOffset = offset == other.offset;
      return samePiece && sameOffset;
    }
  };

  struct PieceKeyHasher final {
    std::size_t operator()(const PieceKey& key) const noexcept;
  };

  struct PieceKeyEqual final {
    bool operator()(const PieceKey& a, const PieceKey& b) const;
  };

  bool verifyWholePiece(std::uint32_t pieceIndex) const;
  std::vector<std::uint8_t> readPieceData(std::uint32_t piece) const;

  Bitfield have_;
  PieceVerifier verifier_;
  std::uint32_t pieceLength_ = 0;
  std::unordered_map<PieceKey, std::vector<std::uint8_t>, PieceKeyHasher, PieceKeyEqual> blocks_;
};

}
