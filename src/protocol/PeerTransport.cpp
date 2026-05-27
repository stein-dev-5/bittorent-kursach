#include "protocol/PeerTransport.hpp"

#include "core/Crc32.hpp"
#include "protocol/PeerTcpService.hpp"
#include "protocol/PeerWireCodec.hpp"

namespace kursach {

PeerTransport::PeerTransport(TcpHub& hub) : hub_(hub) {}

std::optional<PeerId> PeerTransport::handshake(const PeerEndpoint& peer,
                                               const InfoHash& expectedHash,
                                               const PeerId& selfId,
                                               std::uint16_t localPort,
                                               PeerTcpService& service,
                                               std::uint16_t serverPort) {
  hub_.registerPort(localPort);
  std::vector<std::uint8_t> packet = PeerWireCodec::encodeHandshake(expectedHash, selfId);
  bool sent = hub_.send(localPort, peer.port, packet);
  if (!sent) {
    return std::nullopt;
  }

  service.poll(serverPort);
  std::vector<TcpPacket> packets = hub_.takePackets(localPort);
  bool hasPacket = !packets.empty();
  if (!hasPacket) {
    return std::nullopt;
  }

  const std::vector<std::uint8_t>& response = packets.front().data;
  bool matches = PeerWireCodec::handshakeMatches(expectedHash, response);
  if (!matches) {
    return std::nullopt;
  }

  std::optional<HandshakeMessage> decoded = PeerWireCodec::decodeHandshake(response);
  if (decoded.has_value()) {
    return decoded->peerId;
  }
  return std::nullopt;
}

std::optional<Block> PeerTransport::requestBlock(const PeerEndpoint& peer,
                                                 const InfoHash& expectedHash,
                                                 const PeerId& selfId,
                                                 std::uint16_t localPort,
                                                 PeerTcpService& service,
                                                 std::uint16_t serverPort,
                                                 std::uint32_t piece,
                                                 std::uint32_t offset,
                                                 std::uint32_t length) {
  std::optional<PeerId> peerId = handshake(peer, expectedHash, selfId, localPort, service, serverPort);
  bool handshakeOk = peerId.has_value();
  if (!handshakeOk) {
    return std::nullopt;
  }

  RequestBlockMessage request;
  request.index.piece = piece;
  request.index.offset = offset;
  request.index.length = length;
  std::vector<std::uint8_t> packet = PeerWireCodec::encodeRequest(request);
  bool sent = hub_.send(localPort, peer.port, packet);
  if (!sent) {
    return std::nullopt;
  }

  service.poll(serverPort);
  std::vector<TcpPacket> packets = hub_.takePackets(localPort);
  bool hasPacket = !packets.empty();
  if (!hasPacket) {
    return std::nullopt;
  }

  std::optional<BlockMessage> blockMessage = PeerWireCodec::decodeBlock(packets.front().data);
  bool decoded = blockMessage.has_value();
  if (!decoded) {
    return std::nullopt;
  }

  Block block;
  block.piece = blockMessage->index.piece;
  block.offset = blockMessage->index.offset;
  block.data = blockMessage->data;
  block.crc32 = Crc32::of(block.data);
  return block;
}

}
