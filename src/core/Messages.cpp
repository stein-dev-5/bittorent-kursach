#include "core/Messages.hpp"

#include <stdexcept>

namespace kursach {

Message::Message(MessageType type, MessagePayload payload) : type_(type), payload_(std::move(payload)) {}

MessageType Message::type() const {
  return type_;
}

const MessagePayload& Message::payload() const {
  return payload_;
}

std::unique_ptr<Message> MessageFactory::create(MessageType type) const {
  if (type == MessageType::Handshake) {
    return makeHandshake();
  }
  if (type == MessageType::Bitfield) {
    return makeBitfield();
  }
  if (type == MessageType::RequestBlock) {
    return makeRequestBlock();
  }
  if (type == MessageType::Block) {
    return makeBlock();
  }
  throw std::invalid_argument("unknown message type");
}

std::unique_ptr<Message> DefaultMessageFactory::makeHandshake() const {
  std::array<std::uint8_t, 20> zeroBytes{};
  HandshakeMessage hs{InfoHash::fromBytes(zeroBytes), PeerId::fromBytes(zeroBytes)};
  return std::unique_ptr<Message>(new Message(MessageType::Handshake, hs));
}

std::unique_ptr<Message> DefaultMessageFactory::makeBitfield() const {
  BitfieldMessage bf{};
  return std::unique_ptr<Message>(new Message(MessageType::Bitfield, bf));
}

std::unique_ptr<Message> DefaultMessageFactory::makeRequestBlock() const {
  RequestBlockMessage req{};
  return std::unique_ptr<Message>(new Message(MessageType::RequestBlock, req));
}

std::unique_ptr<Message> DefaultMessageFactory::makeBlock() const {
  BlockMessage blk{};
  return std::unique_ptr<Message>(new Message(MessageType::Block, blk));
}

}

