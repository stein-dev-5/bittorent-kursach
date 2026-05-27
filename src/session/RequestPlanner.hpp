#pragma once

#include "core/Messages.hpp"
#include "session/ConnectionManager.hpp"
#include "session/PiecePicking.hpp"
#include "storage/PieceStorage.hpp"
#include "torrent/TorrentDescriptor.hpp"

#include <memory>
#include <optional>

namespace kursach {

class RequestPlanner final {
public:
  RequestPlanner(TorrentDescriptor torrent,
                 const ConnectionManager& connectionManager,
                 PieceStorage storage,
                 const PiecePickingStrategy& strategy,
                 std::unique_ptr<MessageFactory> messageFactory);

  bool planAndDownloadOneBlock(PeerEndpoint& usedPeer, std::uint32_t& downloadedPiece);
  bool isTorrentComplete() const;
  const PieceStorage& storage() const;

private:
  std::optional<PeerEndpoint> pickPeerForPiece(std::size_t pieceIndex) const;
  std::optional<Block> requestFromPeer(const PeerEndpoint& peer, std::size_t pieceIndex) const;

  TorrentDescriptor torrent_;
  const ConnectionManager& connectionManager_;
  PieceStorage storage_;
  const PiecePickingStrategy& strategy_;
  std::unique_ptr<MessageFactory> messageFactory_;
};

}
