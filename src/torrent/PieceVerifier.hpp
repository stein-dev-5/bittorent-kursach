#pragma once

#include "torrent/Metainfo.hpp"
#include "torrent/Sha1.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace kursach {

class PieceVerifier final {
public:
  explicit PieceVerifier(Metainfo metainfo);

  bool verifyPiece(std::uint32_t pieceIndex, std::span<const std::uint8_t> pieceData) const;

private:
  Metainfo metainfo_;
};

}
