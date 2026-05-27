#include "torrent/Metainfo.hpp"

#include "io/FileBytes.hpp"

#include <stdexcept>

namespace kursach {

namespace {

std::array<std::uint8_t, 20> digestToInfoHash(const Sha1Digest& digest) {
  std::array<std::uint8_t, 20> out{};
  for (std::size_t index = 0; index < out.size(); ++index) {
    out[index] = digest[index];
  }
  return out;
}

const BencodeDict* findInfoDict(const BencodeDict& root) {
  auto infoIt = root.find("info");
  bool hasInfo = infoIt != root.end();
  if (!hasInfo || !infoIt->second.isDict()) {
    return nullptr;
  }
  return &infoIt->second.asDict();
}

std::vector<Sha1Digest> parsePieceHashes(const std::string& piecesData) {
  bool validSize = piecesData.size() % 20u == 0u;
  if (!validSize) {
    throw std::invalid_argument("invalid pieces field size");
  }

  std::vector<Sha1Digest> hashes;
  hashes.reserve(piecesData.size() / 20u);
  for (std::size_t offset = 0; offset < piecesData.size(); offset += 20u) {
    Sha1Digest digest{};
    for (std::size_t index = 0; index < digest.size(); ++index) {
      digest[index] = static_cast<std::uint8_t>(piecesData[offset + index]);
    }
    hashes.push_back(digest);
  }
  return hashes;
}

std::uint32_t chooseBlockSize(std::uint32_t pieceLength) {
  std::uint32_t blockSize = pieceLength;
  if (blockSize > 16384u) {
    blockSize = 16384u;
  }
  return blockSize;
}

std::string concatPieceHashes(const std::vector<Sha1Digest>& hashes) {
  std::string out;
  out.reserve(hashes.size() * 20u);
  for (const Sha1Digest& digest : hashes) {
    for (std::uint8_t byte : digest) {
      out.push_back(static_cast<char>(byte));
    }
  }
  return out;
}

}

Metainfo::Metainfo(InfoHash infoHash,
                   std::string name,
                   std::size_t pieceCount,
                   std::uint32_t pieceLength,
                   std::uint32_t blockSize,
                   std::vector<Sha1Digest> pieceHashes,
                   std::vector<std::uint8_t> raw)
    : infoHash_(std::move(infoHash)),
      name_(std::move(name)),
      pieceCount_(pieceCount),
      pieceLength_(pieceLength),
      blockSize_(blockSize),
      pieceHashes_(std::move(pieceHashes)),
      raw_(std::move(raw)) {}

Metainfo Metainfo::parseFromRoot(const BencodeDict& root, std::vector<std::uint8_t> raw) {
  const BencodeDict* info = findInfoDict(root);
  if (info == nullptr) {
    throw std::invalid_argument("torrent has no info dict");
  }

  auto nameIt = info->find("name");
  auto pieceLengthIt = info->find("piece length");
  auto piecesIt = info->find("pieces");
  bool hasRequired = nameIt != info->end() && pieceLengthIt != info->end() && piecesIt != info->end();
  if (!hasRequired) {
    throw std::invalid_argument("torrent info dict is incomplete");
  }

  std::vector<std::uint8_t> infoBytes = BencodeEncoder::encode(BencodeValue(*info));
  Sha1Digest infoDigest = Sha1::of(infoBytes);
  InfoHash infoHash = InfoHash::fromBytes(digestToInfoHash(infoDigest));

  std::vector<Sha1Digest> pieceHashes = parsePieceHashes(piecesIt->second.asString());
  std::uint32_t pieceLength = static_cast<std::uint32_t>(pieceLengthIt->second.asInt());
  std::uint32_t blockSize = chooseBlockSize(pieceLength);

  return Metainfo(infoHash,
                  nameIt->second.asString(),
                  pieceHashes.size(),
                  pieceLength,
                  blockSize,
                  std::move(pieceHashes),
                  std::move(raw));
}

Metainfo Metainfo::buildDemo() {
  std::vector<std::vector<std::uint8_t>> pieceData = {
      {1, 2, 3, 4},
      {9, 8, 7, 6},
      {5, 6, 7, 8},
      {4, 3, 2, 1},
  };

  std::vector<Sha1Digest> pieceHashes;
  pieceHashes.reserve(pieceData.size());
  for (const std::vector<std::uint8_t>& data : pieceData) {
    pieceHashes.push_back(Sha1::of(data));
  }

  BencodeDict info;
  info.emplace("name", BencodeValue(std::string("demo.torrent")));
  info.emplace("piece length", BencodeValue(static_cast<std::int64_t>(4)));
  info.emplace("pieces", BencodeValue(concatPieceHashes(pieceHashes)));

  std::vector<std::uint8_t> infoBytes = BencodeEncoder::encode(BencodeValue(info));
  Sha1Digest infoDigest = Sha1::of(infoBytes);
  InfoHash infoHash = InfoHash::fromBytes(digestToInfoHash(infoDigest));

  BencodeDict root;
  root.emplace("info", BencodeValue(info));
  std::vector<std::uint8_t> torrentBytes = BencodeEncoder::encode(BencodeValue(root));

  return Metainfo(infoHash, "demo.torrent", pieceData.size(), 4, 4, std::move(pieceHashes), std::move(torrentBytes));
}

const InfoHash& Metainfo::infoHash() const {
  return infoHash_;
}

const std::string& Metainfo::name() const {
  return name_;
}

std::size_t Metainfo::pieceCount() const {
  return pieceCount_;
}

std::uint32_t Metainfo::pieceLength() const {
  return pieceLength_;
}

std::uint32_t Metainfo::blockSize() const {
  return blockSize_;
}

Sha1Digest Metainfo::pieceHash(std::size_t index) const {
  return pieceHashes_.at(index);
}

const std::vector<std::uint8_t>& Metainfo::raw() const {
  return raw_;
}

Metainfo Metainfo::loadFromBytes(const std::vector<std::uint8_t>& bytes) {
  BencodeValue decoded = BencodeDecoder::decode(bytes);
  bool isDict = decoded.isDict();
  if (!isDict) {
    throw std::invalid_argument("torrent root must be dict");
  }
  return Metainfo::parseFromRoot(decoded.asDict(), bytes);
}

Metainfo Metainfo::loadFromPath(const std::string& path) {
  std::vector<std::uint8_t> bytes = FileBytes::readAll(path);
  return loadFromBytes(bytes);
}

bool Metainfo::verifyRoundtrip() const {
  BencodeValue decoded = BencodeDecoder::decode(raw_);
  bool isDict = decoded.isDict();
  if (!isDict) {
    return false;
  }
  const BencodeDict& root = decoded.asDict();
  return findInfoDict(root) != nullptr;
}

bool Metainfo::saveToPath(const std::string& path) const {
  return FileBytes::writeAll(path, raw_);
}

bool Metainfo::matchesInfoHash(const InfoHash& other) const {
  return infoHash_ == other;
}

}
