#include "dht/DhtCodec.hpp"

#include <array>

namespace kursach {

DhtMessage::DhtMessage() : infoHash(InfoHash::fromBytes(std::array<std::uint8_t, 20>{})) {}

namespace {

void pushString(std::vector<std::uint8_t>& out, const std::string& text) {
  out.push_back(static_cast<std::uint8_t>(text.size()));
  for (char symbol : text) {
    out.push_back(static_cast<std::uint8_t>(symbol));
  }
}

void pushBytes(std::vector<std::uint8_t>& out, const std::array<std::uint8_t, 20>& bytes) {
  out.push_back(20);
  for (std::uint8_t value : bytes) {
    out.push_back(value);
  }
}

}

std::vector<std::uint8_t> DhtCodec::encode(const DhtMessage& message) {
  std::vector<std::uint8_t> out;
  out.push_back(static_cast<std::uint8_t>(message.type));
  pushString(out, message.transactionId);
  pushBytes(out, message.infoHash.bytes());
  pushString(out, message.peer.host);
  out.push_back(static_cast<std::uint8_t>(message.peer.port & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((message.peer.port >> 8u) & 0xFFu));
  return out;
}

std::optional<DhtMessage> DhtCodec::decode(std::span<const std::uint8_t> bytes) {
  bool validSize = bytes.size() >= 25;
  if (!validSize) {
    return std::nullopt;
  }

  DhtMessage message;
  message.type = static_cast<DhtMessageType>(bytes[0]);

  std::size_t offset = 1;
  std::uint8_t txLength = bytes[offset];
  offset += 1;
  message.transactionId.assign(reinterpret_cast<const char*>(&bytes[offset]), txLength);
  offset += txLength;

  std::array<std::uint8_t, 20> hashBytes{};
  for (std::size_t index = 0; index < hashBytes.size(); ++index) {
    hashBytes[index] = bytes[offset + index];
  }
  offset += 20;
  message.infoHash = InfoHash::fromBytes(hashBytes);

  std::uint8_t hostLength = bytes[offset];
  offset += 1;
  message.peer.host.assign(reinterpret_cast<const char*>(&bytes[offset]), hostLength);
  offset += hostLength;

  std::uint16_t port = static_cast<std::uint16_t>(bytes[offset]) |
                       static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1]) << 8u);
  message.peer.port = port;

  return message;
}

}
