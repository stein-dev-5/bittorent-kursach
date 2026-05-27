#include "protocol/PeerTcpService.hpp"

#include "core/Crc32.hpp"
#include "protocol/PeerWireCodec.hpp"

namespace kursach {

PeerTcpService::ServiceState::ServiceState(TcpHub* hub, Peer peer, std::uint16_t port)
    : hub(hub), peer(std::move(peer)), port(port) {}

void PeerTcpService::attach(TcpHub& hub, std::uint16_t port, Peer peer) {
  hub.registerPort(port);
  services_.insert({port, ServiceState(&hub, std::move(peer), port)});
}

void PeerTcpService::handlePacket(ServiceState& state,
                                  std::uint16_t fromPort,
                                  std::span<const std::uint8_t> packet) {
  bool handshakePacket = packet.size() >= 68;
  if (handshakePacket) {
    std::vector<std::uint8_t> response =
        PeerWireCodec::encodeHandshake(state.peer.infoHash(), state.peer.peerId());
    state.hub->send(state.port, fromPort, response);
    return;
  }

  std::optional<RequestBlockMessage> request = PeerWireCodec::decodeRequest(packet);
  bool isRequest = request.has_value();
  if (!isRequest) {
    return;
  }

  std::optional<Block> block = state.peer.readBlock(request->index.piece,
                                                    request->index.offset,
                                                    request->index.length);
  bool hasBlock = block.has_value();
  if (!hasBlock) {
    return;
  }

  BlockMessage blockMessage;
  blockMessage.index = request->index;
  blockMessage.data = block->data;
  blockMessage.crc32 = Crc32::of(blockMessage.data);
  std::vector<std::uint8_t> response = PeerWireCodec::encodeBlock(blockMessage);
  state.hub->send(state.port, fromPort, response);
}

void PeerTcpService::poll(std::uint16_t port) {
  auto it = services_.find(port);
  bool exists = it != services_.end();
  if (!exists) {
    return;
  }

  ServiceState& state = it->second;
  std::vector<TcpPacket> packets = state.hub->takePackets(port);
  for (const TcpPacket& packet : packets) {
    handlePacket(state, packet.fromPort, packet.data);
  }
}

}
