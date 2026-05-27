#pragma once

#include "core/Identifiers.hpp"
#include "torrent/Bencode.hpp"
#include "torrent/Sha1.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace kursach {

class Metainfo final {
public:
  static Metainfo buildDemo();
  static Metainfo loadFromPath(const std::string& path);
  static Metainfo loadFromBytes(const std::vector<std::uint8_t>& bytes);

  const InfoHash& infoHash() const;
  const std::string& name() const;
  std::size_t pieceCount() const;
  std::uint32_t pieceLength() const;
  std::uint32_t blockSize() const;
  Sha1Digest pieceHash(std::size_t index) const;
  const std::vector<std::uint8_t>& raw() const;

  bool verifyRoundtrip() const;
  bool saveToPath(const std::string& path) const;
  bool matchesInfoHash(const InfoHash& other) const;

private:
  Metainfo(InfoHash infoHash,
           std::string name,
           std::size_t pieceCount,
           std::uint32_t pieceLength,
           std::uint32_t blockSize,
           std::vector<Sha1Digest> pieceHashes,
           std::vector<std::uint8_t> raw);

  static Metainfo parseFromRoot(const BencodeDict& root, std::vector<std::uint8_t> raw);

  InfoHash infoHash_;
  std::string name_;
  std::size_t pieceCount_ = 0;
  std::uint32_t pieceLength_ = 0;
  std::uint32_t blockSize_ = 0;
  std::vector<Sha1Digest> pieceHashes_;
  std::vector<std::uint8_t> raw_;
};

}
