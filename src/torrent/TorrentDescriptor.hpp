#pragma once

#include "core/Bitfield.hpp"
#include "core/Identifiers.hpp"
#include "torrent/Metainfo.hpp"
#include "torrent/Sha1.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kursach {

class TorrentDescriptor final {
public:
  TorrentDescriptor(InfoHash infoHash, std::size_t pieceCount, std::uint32_t blockSize);

  static TorrentDescriptor fromMetainfo(const Metainfo& metainfo);

  const InfoHash& infoHash() const;
  std::size_t pieceCount() const;
  std::uint32_t blockSize() const;
  std::uint32_t pieceLength() const;
  Sha1Digest pieceHash(std::size_t index) const;
  bool isComplete(const Bitfield& have) const;

private:
  InfoHash infoHash_;
  std::size_t pieceCount_ = 0;
  std::uint32_t blockSize_ = 0;
  std::uint32_t pieceLength_ = 0;
  std::vector<Sha1Digest> pieceHashes_;
};

}
