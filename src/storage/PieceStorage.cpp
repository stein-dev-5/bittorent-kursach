#include "storage/PieceStorage.hpp"

#include "core/Crc32.hpp"

namespace kursach {

std::size_t PieceStorage::PieceKeyHasher::operator()(const PieceKey& key) const noexcept {
  std::size_t h = static_cast<std::size_t>(key.piece);
  h = (h * 1315423911u) ^ static_cast<std::size_t>(key.offset);
  return h;
}

bool PieceStorage::PieceKeyEqual::operator()(const PieceKey& a, const PieceKey& b) const {
  return a.equals(b);
}

PieceStorage::PieceStorage(Bitfield have, PieceVerifier verifier, std::uint32_t pieceLength)
    : have_(std::move(have)), verifier_(std::move(verifier)), pieceLength_(pieceLength) {}

const Bitfield& PieceStorage::have() const {
  return have_;
}

std::vector<std::uint8_t> PieceStorage::readPieceData(std::uint32_t piece) const {
  std::vector<std::uint8_t> out;
  for (const auto& entry : blocks_) {
    bool samePiece = entry.first.piece == piece;
    if (samePiece) {
      out.insert(out.end(), entry.second.begin(), entry.second.end());
    }
  }
  return out;
}

bool PieceStorage::verifyWholePiece(std::uint32_t pieceIndex) const {
  std::vector<std::uint8_t> data = readPieceData(pieceIndex);
  bool fullSize = data.size() == pieceLength_;
  if (!fullSize) {
    return false;
  }
  return verifier_.verifyPiece(pieceIndex, data);
}

bool PieceStorage::storeVerifiedBlock(const Block& block) {
  std::uint32_t crc = Crc32::of(block.data);
  bool validCrc = crc == block.crc32;
  if (!validCrc) {
    return false;
  }

  PieceKey key;
  key.piece = block.piece;
  key.offset = block.offset;
  blocks_.insert({key, block.data});

  bool pieceReady = verifyWholePiece(block.piece);
  if (pieceReady) {
    have_.set(static_cast<std::size_t>(block.piece), true);
  }
  return pieceReady;
}

}
