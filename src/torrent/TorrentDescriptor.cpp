#include "torrent/TorrentDescriptor.hpp"

namespace kursach {

TorrentDescriptor::TorrentDescriptor(InfoHash infoHash, std::size_t pieceCount, std::uint32_t blockSize)
    : infoHash_(std::move(infoHash)), pieceCount_(pieceCount), blockSize_(blockSize), pieceLength_(blockSize) {}

TorrentDescriptor TorrentDescriptor::fromMetainfo(const Metainfo& metainfo) {
  std::vector<Sha1Digest> hashes;
  hashes.reserve(metainfo.pieceCount());
  for (std::size_t index = 0; index < metainfo.pieceCount(); ++index) {
    hashes.push_back(metainfo.pieceHash(index));
  }

  TorrentDescriptor descriptor(metainfo.infoHash(), metainfo.pieceCount(), metainfo.blockSize());
  descriptor.pieceLength_ = metainfo.pieceLength();
  descriptor.pieceHashes_ = std::move(hashes);
  return descriptor;
}

const InfoHash& TorrentDescriptor::infoHash() const {
  return infoHash_;
}

std::size_t TorrentDescriptor::pieceCount() const {
  return pieceCount_;
}

std::uint32_t TorrentDescriptor::blockSize() const {
  return blockSize_;
}

std::uint32_t TorrentDescriptor::pieceLength() const {
  return pieceLength_;
}

Sha1Digest TorrentDescriptor::pieceHash(std::size_t index) const {
  return pieceHashes_.at(index);
}

bool TorrentDescriptor::isComplete(const Bitfield& have) const {
  bool sameSize = have.bitCount() == pieceCount_;
  bool allPieces = have.countOnes() == pieceCount_;
  return sameSize && allPieces;
}

}
