#pragma once

#include "core/Bitfield.hpp"
#include "core/Identifiers.hpp"
#include "dht/DistributedHashTable.hpp"
#include "session/ConnectionManager.hpp"
#include "session/PeerDiscovery.hpp"
#include "session/PiecePicking.hpp"
#include "session/RequestPlanner.hpp"
#include "torrent/Metainfo.hpp"
#include "torrent/TorrentDescriptor.hpp"
#include "torrent/TrackerClient.hpp"

#include <cstddef>
#include <memory>
#include <vector>

namespace kursach {

class SessionObserver {
public:
  virtual ~SessionObserver() = default;
  virtual void onHandshakeOk(const PeerEndpoint& peer) = 0;
  virtual void onBlockVerified(const PeerEndpoint& peer, std::uint32_t piece) = 0;
  virtual void onTorrentComplete() = 0;
};

class SessionEventBus final {
public:
  void addObserver(SessionObserver* observer);
  void notifyHandshakeOk(const PeerEndpoint& peer) const;
  void notifyBlockVerified(const PeerEndpoint& peer, std::uint32_t piece) const;
  void notifyTorrentComplete() const;

private:
  std::vector<SessionObserver*> observers_;
};

class TorrentSession final {
public:
  class Builder final {
  public:
    Builder();

    Builder& withDht(DistributedHashTable dht);
    Builder& withConnectionManager(ConnectionManager manager);
    Builder& withPiecePicking(std::unique_ptr<PiecePickingStrategy> strategy);
    Builder& withTorrent(TorrentDescriptor torrent);
    Builder& withMetainfo(Metainfo metainfo);
    Builder& withTracker(TrackerClient tracker);
    Builder& withSelfId(PeerId selfId);
    Builder& withDhtNodeIndex(std::size_t nodeIndex);
    Builder& withEventBus(SessionEventBus bus);

    TorrentSession build();

  private:
    DistributedHashTable dht_;
    ConnectionManager connectionManager_;
    std::unique_ptr<PiecePickingStrategy> piecePicking_;
    TorrentDescriptor torrent_;
    Metainfo metainfo_;
    TrackerClient tracker_;
    PeerId selfId_;
    std::size_t dhtNodeIndex_ = 0;
    SessionEventBus bus_;
  };

  static TorrentSession buildDemoSession();
  bool runSelfTest();

  static bool runTorrentFileTest();
  static bool runDhtNetworkTest();
  static bool runTrackerUrlTest();
  static bool runTcpPeerTest();
  static bool runMagnetLinkTest();
  static bool runTrackerResponseParserTest();
  static bool runBencodeValidationTest();
  static bool runTrackerUrlValidationTest();
  static bool runPeerWireCodecValidationTest();
  static bool runPeerDiscoveryValidationTest();

private:
  bool runDownloadTest();
  TorrentSession(DistributedHashTable dht,
                 ConnectionManager connectionManager,
                 std::unique_ptr<PiecePickingStrategy> piecePicking,
                 TorrentDescriptor torrent,
                 Metainfo metainfo,
                 TrackerClient tracker,
                 PeerId selfId,
                 std::size_t dhtNodeIndex,
                 SessionEventBus bus);

  std::vector<PeerEndpoint> discoverPeers() const;
  bool doHandshakes(const std::vector<PeerEndpoint>& peers) const;
  bool downloadAllPieces();
  RequestPlanner makePlanner();

  Metainfo metainfo_;
  TrackerClient tracker_;
  DistributedHashTable dht_;
  PeerDiscovery peerDiscovery_;
  ConnectionManager connectionManager_;
  std::unique_ptr<PiecePickingStrategy> piecePicking_;
  TorrentDescriptor torrent_;
  PeerId selfId_;
  std::size_t dhtNodeIndex_ = 0;
  SessionEventBus bus_;
};

}
