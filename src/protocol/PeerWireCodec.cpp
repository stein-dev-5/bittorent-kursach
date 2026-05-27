#include "protocol/PeerWireCodec.hpp"

namespace kursach {

namespace {

constexpr std::size_t kProtocolLength = 19;
constexpr char kProtocolName[] = "BitTorrent protocol";

void appendU32(std::vector<std::uint8_t>& out, std::uint32_t value) {
  out.push_back(static_cast<std::uint8_t>((value >> 24u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 16u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 8u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>(value & 0xFFu));
}

std::uint32_t readU32(std::span<const std::uint8_t> bytes, std::size_t offset) {
  return (static_cast<std::uint32_t>(bytes[offset]) << 24u) |
         (static_cast<std::uint32_t>(bytes[offset + 1]) << 16u) |
         (static_cast<std::uint32_t>(bytes[offset + 2]) << 8u) |
         static_cast<std::uint32_t>(bytes[offset + 3]);
}

bool hasValidHandshakeHeader(std::span<const std::uint8_t> bytes) {
  bool exactSize = bytes.size() == 68u;
  if (!exactSize) {
    return false;
  }
  bool lengthOk = bytes[0] == static_cast<std::uint8_t>(kProtocolLength);
  if (!lengthOk) {
    return false;
  }
  for (std::size_t index = 0; index < kProtocolLength; ++index) {
    bool symbolOk = bytes[1 + index] == static_cast<std::uint8_t>(kProtocolName[index]);
    if (!symbolOk) {
      return false;
    }
  }
  return true;
}

}

std::vector<std::uint8_t> PeerWireCodec::encodeHandshake(const InfoHash& infoHash, const PeerId& peerId) {
  std::vector<std::uint8_t> out;
  out.reserve(68);
  out.push_back(static_cast<std::uint8_t>(kProtocolLength));
  for (std::size_t index = 0; index < kProtocolLength; ++index) {
    out.push_back(static_cast<std::uint8_t>(kProtocolName[index]));
  }
  for (std::size_t index = 0; index < 8; ++index) {
    out.push_back(0);
  }
  for (std::uint8_t byte : infoHash.bytes()) {
    out.push_back(byte);
  }
  for (std::uint8_t byte : peerId.bytes()) {
    out.push_back(byte);
  }
  return out;
}

std::optional<HandshakeMessage> PeerWireCodec::decodeHandshake(std::span<const std::uint8_t> bytes) {
  bool validHeader = hasValidHandshakeHeader(bytes);
  if (!validHeader) {
    return std::nullopt;
  }
  std::array<std::uint8_t, 20> hashBytes{};
  for (std::size_t index = 0; index < hashBytes.size(); ++index) {
    hashBytes[index] = bytes[28 + index];
  }
  std::array<std::uint8_t, 20> peerBytes{};
  for (std::size_t index = 0; index < peerBytes.size(); ++index) {
    peerBytes[index] = bytes[48 + index];
  }
  HandshakeMessage message{InfoHash::fromBytes(hashBytes), PeerId::fromBytes(peerBytes)};
  return message;
}

std::vector<std::uint8_t> PeerWireCodec::encodeBitfield(const BitfieldMessage& message) {
  std::vector<std::uint8_t> out;
  std::uint32_t length = static_cast<std::uint32_t>(message.bits.size() + 1u);
  appendU32(out, length);
  out.push_back(5);
  out.insert(out.end(), message.bits.begin(), message.bits.end());
  return out;
}

std::vector<std::uint8_t> PeerWireCodec::encodeRequest(const RequestBlockMessage& message) {
  std::vector<std::uint8_t> out;
  appendU32(out, 13u);
  out.push_back(6);
  appendU32(out, message.index.piece);
  appendU32(out, message.index.offset);
  appendU32(out, message.index.length);
  return out;
}

std::vector<std::uint8_t> PeerWireCodec::encodeBlock(const BlockMessage& message) {
  std::vector<std::uint8_t> payload;
  payload.push_back(7);
  appendU32(payload, message.index.piece);
  appendU32(payload, message.index.offset);
  payload.insert(payload.end(), message.data.begin(), message.data.end());

  std::vector<std::uint8_t> out;
  appendU32(out, static_cast<std::uint32_t>(payload.size()));
  out.insert(out.end(), payload.begin(), payload.end());
  return out;
}

bool PeerWireCodec::handshakeMatches(const InfoHash& expected, std::span<const std::uint8_t> packet) {
  std::optional<HandshakeMessage> decoded = decodeHandshake(packet);
  bool decodedOk = decoded.has_value();
  if (!decodedOk) {
    return false;
  }
  return decoded->infoHash == expected;
}

std::optional<RequestBlockMessage> PeerWireCodec::decodeRequest(std::span<const std::uint8_t> bytes) {
  bool validSize = bytes.size() == 17u;
  if (!validSize) {
    return std::nullopt;
  }
  std::uint32_t length = readU32(bytes, 0);
  bool lengthOk = length == 13u;
  bool idOk = bytes[4] == 6;
  if (!lengthOk || !idOk) {
    return std::nullopt;
  }
  RequestBlockMessage message;
  message.index.piece = readU32(bytes, 5);
  message.index.offset = readU32(bytes, 9);
  message.index.length = readU32(bytes, 13);
  return message;
}

std::optional<BlockMessage> PeerWireCodec::decodeBlock(std::span<const std::uint8_t> bytes) {
  bool validSize = bytes.size() >= 9;
  if (!validSize) {
    return std::nullopt;
  }
  std::uint32_t length = readU32(bytes, 0);
  bool lengthOk = length >= 9u;
  if (!lengthOk) {
    return std::nullopt;
  }
  bool idOk = bytes[4] == 7;
  std::size_t fullPacketSize = static_cast<std::size_t>(length) + 4u;
  bool sizeOk = bytes.size() == fullPacketSize;
  if (!idOk || !sizeOk) {
    return std::nullopt;
  }
  BlockMessage message;
  message.index.piece = readU32(bytes, 5);
  message.index.offset = readU32(bytes, 9);
  std::size_t dataSize = static_cast<std::size_t>(length - 9u);
  message.data.assign(bytes.begin() + 13, bytes.begin() + 13 + static_cast<std::ptrdiff_t>(dataSize));
  message.index.length = static_cast<std::uint32_t>(message.data.size());
  return message;
}

}
