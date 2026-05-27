#include "torrent/PieceVerifier.hpp"

namespace kursach {

PieceVerifier::PieceVerifier(Metainfo metainfo) : metainfo_(std::move(metainfo)) {}

bool PieceVerifier::verifyPiece(std::uint32_t pieceIndex, std::span<const std::uint8_t> pieceData) const {
  std::size_t index = static_cast<std::size_t>(pieceIndex);
  if (index >= metainfo_.pieceCount()) {
    return false;
  }
  Sha1Digest expected = metainfo_.pieceHash(index);
  Sha1Digest actual = Sha1::of(pieceData);
  return expected == actual;
}

}
