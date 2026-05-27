#pragma once

#include "core/Identifiers.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace kursach {

enum class MessageType : std::uint8_t {
  Handshake = 1,
  Bitfield = 2,
  RequestBlock = 3,
  Block = 4,
};

struct BlockIndex final {
  std::uint32_t piece = 0;
  std::uint32_t offset = 0;
  std::uint32_t length = 0;
};

struct HandshakeMessage final {
  InfoHash infoHash;
  PeerId peerId;
};

struct BitfieldMessage final {
  std::vector<std::uint8_t> bits;
};

struct RequestBlockMessage final {
  BlockIndex index;
};

struct BlockMessage final {
  BlockIndex index;
  std::vector<std::uint8_t> data;
  std::uint32_t crc32 = 0;
};

using MessagePayload =
    std::variant<HandshakeMessage, BitfieldMessage, RequestBlockMessage, BlockMessage>;

class Message final {
public:
  MessageType type() const;
  const MessagePayload& payload() const;

private:
  friend class MessageFactory;
  friend class DefaultMessageFactory;
  Message(MessageType type, MessagePayload payload);

  MessageType type_;
  MessagePayload payload_;
};

class MessageFactory {
public:
  virtual ~MessageFactory() = default;
  std::unique_ptr<Message> create(MessageType type) const;

protected:
  virtual std::unique_ptr<Message> makeHandshake() const = 0;
  virtual std::unique_ptr<Message> makeBitfield() const = 0;
  virtual std::unique_ptr<Message> makeRequestBlock() const = 0;
  virtual std::unique_ptr<Message> makeBlock() const = 0;
};

class DefaultMessageFactory final : public MessageFactory {
protected:
  std::unique_ptr<Message> makeHandshake() const override;
  std::unique_ptr<Message> makeBitfield() const override;
  std::unique_ptr<Message> makeRequestBlock() const override;
  std::unique_ptr<Message> makeBlock() const override;
};

}

