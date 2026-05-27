#pragma once

#include "core/Identifiers.hpp"
#include "core/Messages.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace kursach {

class PeerWireCodec final {
public:
  static std::vector<std::uint8_t> encodeHandshake(const InfoHash& infoHash, const PeerId& peerId);
  static std::optional<HandshakeMessage> decodeHandshake(std::span<const std::uint8_t> bytes);

  static std::vector<std::uint8_t> encodeBitfield(const BitfieldMessage& message);
  static std::vector<std::uint8_t> encodeRequest(const RequestBlockMessage& message);
  static std::vector<std::uint8_t> encodeBlock(const BlockMessage& message);

  static bool handshakeMatches(const InfoHash& expected, std::span<const std::uint8_t> packet);

  static std::optional<RequestBlockMessage> decodeRequest(std::span<const std::uint8_t> bytes);
  static std::optional<BlockMessage> decodeBlock(std::span<const std::uint8_t> bytes);
};

}
