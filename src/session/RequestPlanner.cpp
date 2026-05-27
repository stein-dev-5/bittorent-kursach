#include "session/RequestPlanner.hpp"

namespace kursach {

RequestPlanner::RequestPlanner(TorrentDescriptor torrent,
                               const ConnectionManager& connectionManager,
                               PieceStorage storage,
                               const PiecePickingStrategy& strategy,
                               std::unique_ptr<MessageFactory> messageFactory)
    : torrent_(std::move(torrent)),
      connectionManager_(connectionManager),
      storage_(std::move(storage)),
      strategy_(strategy),
      messageFactory_(std::move(messageFactory)) {}

bool RequestPlanner::isTorrentComplete() const {
  return torrent_.isComplete(storage_.have());
}

const PieceStorage& RequestPlanner::storage() const {
  return storage_;
}

std::optional<PeerEndpoint> RequestPlanner::pickPeerForPiece(std::size_t pieceIndex) const {
  std::vector<PeerEndpoint> peers = connectionManager_.knownPeers();
  for (const PeerEndpoint& peer : peers) {
    bool hasPiece = connectionManager_.peerHasPiece(peer, pieceIndex);
    if (hasPiece) {
      return peer;
    }
  }
  return std::nullopt;
}

std::optional<Block> RequestPlanner::requestFromPeer(const PeerEndpoint& peer,
                                                     std::size_t pieceIndex) const {
  std::unique_ptr<Message> requestMessage = messageFactory_->create(MessageType::RequestBlock);
  bool requestCreated = requestMessage != nullptr;
  if (!requestCreated) {
    return std::nullopt;
  }

  std::uint32_t piece = static_cast<std::uint32_t>(pieceIndex);
  std::uint32_t blockSize = torrent_.blockSize();
  return connectionManager_.requestBlock(peer, torrent_.infoHash(), piece, 0, blockSize);
}

bool RequestPlanner::planAndDownloadOneBlock(PeerEndpoint& usedPeer, std::uint32_t& downloadedPiece) {
  std::vector<Bitfield> peerFields = connectionManager_.peersBitfields();
  std::size_t pieceIndex = strategy_.chooseNextPiece(storage_.have(), peerFields);
  bool noPiece = pieceIndex >= storage_.have().bitCount();
  if (noPiece) {
    return false;
  }

  std::optional<PeerEndpoint> peer = pickPeerForPiece(pieceIndex);
  bool peerFound = peer.has_value();
  if (!peerFound) {
    return false;
  }

  std::optional<Block> block = requestFromPeer(peer.value(), pieceIndex);
  bool blockReceived = block.has_value();
  if (!blockReceived) {
    return false;
  }

  bool stored = storage_.storeVerifiedBlock(block.value());
  if (stored) {
    usedPeer = peer.value();
    downloadedPiece = static_cast<std::uint32_t>(pieceIndex);
  }
  return stored;
}

}
