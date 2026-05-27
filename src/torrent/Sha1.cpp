#include "torrent/Sha1.hpp"

namespace kursach {

namespace {

std::uint32_t rotateLeft(std::uint32_t value, std::uint32_t bits) {
  return (value << bits) | (value >> (32u - bits));
}

std::uint32_t chooseF(std::uint32_t index, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
  bool first = index < 20u;
  if (first) {
    return (b & c) | ((~b) & d);
  }
  bool second = index < 40u;
  if (second) {
    return b ^ c ^ d;
  }
  bool third = index < 60u;
  if (third) {
    return (b & c) | (b & d) | (c & d);
  }
  return b ^ c ^ d;
}

std::uint32_t chooseK(std::uint32_t index) {
  bool first = index < 20u;
  if (first) {
    return 0x5A827999u;
  }
  bool second = index < 40u;
  if (second) {
    return 0x6ED9EBA1u;
  }
  bool third = index < 60u;
  if (third) {
    return 0x8F1BBCDCu;
  }
  return 0xCA62C1D6u;
}

}

Sha1::Sha1() {
  state_[0] = 0x67452301u;
  state_[1] = 0xEFCDAB89u;
  state_[2] = 0x98BADCFEu;
  state_[3] = 0x10325476u;
  state_[4] = 0xC3D2E1F0u;
}

void Sha1::transformBlock(const std::uint8_t block[64]) {
  std::uint32_t words[80] = {};
  for (std::size_t index = 0; index < 16; ++index) {
    std::size_t offset = index * 4;
    words[index] = (static_cast<std::uint32_t>(block[offset]) << 24u) |
                   (static_cast<std::uint32_t>(block[offset + 1]) << 16u) |
                   (static_cast<std::uint32_t>(block[offset + 2]) << 8u) |
                   static_cast<std::uint32_t>(block[offset + 3]);
  }
  for (std::size_t index = 16; index < 80; ++index) {
    words[index] = rotateLeft(words[index - 3] ^ words[index - 8] ^ words[index - 14] ^ words[index - 16], 1u);
  }

  std::uint32_t a = state_[0];
  std::uint32_t b = state_[1];
  std::uint32_t c = state_[2];
  std::uint32_t d = state_[3];
  std::uint32_t e = state_[4];

  for (std::size_t index = 0; index < 80; ++index) {
    std::uint32_t i = static_cast<std::uint32_t>(index);
    std::uint32_t f = chooseF(i, b, c, d);
    std::uint32_t k = chooseK(i);
    std::uint32_t temp = rotateLeft(a, 5u) + f + e + k + words[index];
    e = d;
    d = c;
    c = rotateLeft(b, 30u);
    b = a;
    a = temp;
  }

  state_[0] += a;
  state_[1] += b;
  state_[2] += c;
  state_[3] += d;
  state_[4] += e;
}

void Sha1::update(std::span<const std::uint8_t> data) {
  std::size_t offset = 0;
  while (offset < data.size()) {
    std::size_t space = 64u - bufferUsed_;
    std::size_t toCopy = data.size() - offset;
    if (toCopy > space) {
      toCopy = space;
    }
    for (std::size_t index = 0; index < toCopy; ++index) {
      buffer_[bufferUsed_ + index] = data[offset + index];
    }
    bufferUsed_ += toCopy;
    offset += toCopy;
    bitCount_ += static_cast<std::uint64_t>(toCopy) * 8u;
    if (bufferUsed_ == 64u) {
      transformBlock(buffer_);
      bufferUsed_ = 0;
    }
  }
}

Sha1Digest Sha1::finish() {
  std::uint8_t padding[64] = {0x80};
  std::size_t paddingLength = 1;
  if (bufferUsed_ < 56) {
    paddingLength = 56 - bufferUsed_;
  }
  if (bufferUsed_ >= 56) {
    paddingLength = 64 + 56 - bufferUsed_;
  }
  update(std::span<const std::uint8_t>(padding, paddingLength));

  std::uint64_t totalBits = bitCount_;
  std::uint8_t lengthBytes[8] = {};
  for (int index = 0; index < 8; ++index) {
    lengthBytes[7 - index] = static_cast<std::uint8_t>((totalBits >> (index * 8u)) & 0xFFu);
  }
  update(std::span<const std::uint8_t>(lengthBytes, 8));

  Sha1Digest digest{};
  for (std::size_t index = 0; index < 5; ++index) {
    digest[index * 4] = static_cast<std::uint8_t>((state_[index] >> 24u) & 0xFFu);
    digest[index * 4 + 1] = static_cast<std::uint8_t>((state_[index] >> 16u) & 0xFFu);
    digest[index * 4 + 2] = static_cast<std::uint8_t>((state_[index] >> 8u) & 0xFFu);
    digest[index * 4 + 3] = static_cast<std::uint8_t>(state_[index] & 0xFFu);
  }
  return digest;
}

Sha1Digest Sha1::of(std::span<const std::uint8_t> data) {
  Sha1 hasher;
  hasher.update(data);
  return hasher.finish();
}

}
