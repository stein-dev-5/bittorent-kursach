#include "session/TorrentSession.hpp"

#include "core/Crc32.hpp"
#include "core/Messages.hpp"
#include "dht/DhtNetwork.hpp"
#include "net/DatagramHub.hpp"
#include "net/TcpHub.hpp"
#include "protocol/PeerTcpService.hpp"
#include "protocol/PeerTransport.hpp"
#include "protocol/PeerWireCodec.hpp"
#include "torrent/MagnetLink.hpp"
#include "torrent/PieceVerifier.hpp"
#include "torrent/TrackerResponseParser.hpp"
#include "torrent/TrackerUrl.hpp"

#include <array>
#include <cstdlib>

namespace kursach {

void SessionEventBus::addObserver(SessionObserver* observer) {
  observers_.push_back(observer);
}

void SessionEventBus::notifyHandshakeOk(const PeerEndpoint& peer) const {
  for (SessionObserver* observer : observers_) {
    observer->onHandshakeOk(peer);
  }
}

void SessionEventBus::notifyBlockVerified(const PeerEndpoint& peer, std::uint32_t piece) const {
  for (SessionObserver* observer : observers_) {
    observer->onBlockVerified(peer, piece);
  }
}

void SessionEventBus::notifyTorrentComplete() const {
  for (SessionObserver* observer : observers_) {
    observer->onTorrentComplete();
  }
}

TorrentSession::Builder::Builder()
    : dht_(NodeGrid(1, 1)),
      piecePicking_(std::make_unique<RarestFirstPiecePicking>()),
      torrent_(InfoHash::fromBytes(std::array<std::uint8_t, 20>{}), 1, 4),
      metainfo_(Metainfo::buildDemo()),
      tracker_("http://127.0.0.1:6969/announce"),
      selfId_(PeerId::fromBytes(std::array<std::uint8_t, 20>{})) {}

TorrentSession::Builder& TorrentSession::Builder::withDht(DistributedHashTable dht) {
  dht_ = std::move(dht);
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withConnectionManager(ConnectionManager manager) {
  connectionManager_ = std::move(manager);
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withPiecePicking(
    std::unique_ptr<PiecePickingStrategy> strategy) {
  piecePicking_ = std::move(strategy);
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withTorrent(TorrentDescriptor torrent) {
  torrent_ = std::move(torrent);
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withMetainfo(Metainfo metainfo) {
  metainfo_ = std::move(metainfo);
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withTracker(TrackerClient tracker) {
  tracker_ = std::move(tracker);
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withSelfId(PeerId selfId) {
  selfId_ = std::move(selfId);
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withDhtNodeIndex(std::size_t nodeIndex) {
  dhtNodeIndex_ = nodeIndex;
  return *this;
}

TorrentSession::Builder& TorrentSession::Builder::withEventBus(SessionEventBus bus) {
  bus_ = std::move(bus);
  return *this;
}

TorrentSession TorrentSession::Builder::build() {
  return TorrentSession(std::move(dht_),
                        std::move(connectionManager_),
                        std::move(piecePicking_),
                        std::move(torrent_),
                        std::move(metainfo_),
                        std::move(tracker_),
                        std::move(selfId_),
                        dhtNodeIndex_,
                        std::move(bus_));
}

TorrentSession::TorrentSession(DistributedHashTable dht,
                               ConnectionManager connectionManager,
                               std::unique_ptr<PiecePickingStrategy> piecePicking,
                               TorrentDescriptor torrent,
                               Metainfo metainfo,
                               TrackerClient tracker,
                               PeerId selfId,
                               std::size_t dhtNodeIndex,
                               SessionEventBus bus)
    : metainfo_(std::move(metainfo)),
      tracker_(std::move(tracker)),
      dht_(std::move(dht)),
      peerDiscovery_(tracker_, dht_),
      connectionManager_(std::move(connectionManager)),
      piecePicking_(std::move(piecePicking)),
      torrent_(std::move(torrent)),
      selfId_(std::move(selfId)),
      dhtNodeIndex_(dhtNodeIndex),
      bus_(std::move(bus)) {}

namespace {

class CountingObserver final : public SessionObserver {
public:
  void onHandshakeOk(const PeerEndpoint&) override {
    handshakes_ += 1;
  }

  void onBlockVerified(const PeerEndpoint&, std::uint32_t) override {
    blocks_ += 1;
  }

  void onTorrentComplete() override {
    completed_ = true;
  }

  std::size_t handshakes() const {
    return handshakes_;
  }

  std::size_t blocks() const {
    return blocks_;
  }

  bool completed() const {
    return completed_;
  }

private:
  std::size_t handshakes_ = 0;
  std::size_t blocks_ = 0;
  bool completed_ = false;
};

void notifyHandshakeIfOk(const SessionEventBus& bus, const PeerEndpoint& peer, bool ok) {
  if (ok) {
    bus.notifyHandshakeOk(peer);
  }
}

std::array<std::uint8_t, 20> makeBytes(std::uint8_t seed) {
  std::array<std::uint8_t, 20> out{};
  for (std::size_t index = 0; index < out.size(); ++index) {
    out[index] = static_cast<std::uint8_t>(seed + index);
  }
  return out;
}

Block makeBlock(std::uint32_t piece, std::vector<std::uint8_t> data) {
  Block block;
  block.piece = piece;
  block.offset = 0;
  block.data = std::move(data);
  block.crc32 = Crc32::of(block.data);
  return block;
}

std::string bytesToHex(const std::array<std::uint8_t, 20>& bytes) {
  static const char digits[] = "0123456789abcdef";
  std::string out;
  out.reserve(40);
  for (std::uint8_t value : bytes) {
    out.push_back(digits[value >> 4u]);
    out.push_back(digits[value & 0x0Fu]);
  }
  return out;
}

std::string envStringOrDefault(const char* name, const char* fallback) {
  const char* value = std::getenv(name);
  bool missing = value == nullptr;
  if (missing) {
    return std::string(fallback);
  }
  bool empty = value[0] == '\0';
  if (empty) {
    return std::string(fallback);
  }
  return std::string(value);
}

std::uint16_t envPortOrDefault(const char* name, std::uint16_t fallback) {
  const char* value = std::getenv(name);
  bool missing = value == nullptr;
  if (missing) {
    return fallback;
  }
  std::uint32_t parsed = 0;
  std::size_t index = 0;
  while (value[index] != '\0') {
    char c = value[index];
    bool digit = c >= '0' && c <= '9';
    if (!digit) {
      return fallback;
    }
    parsed = parsed * 10u + static_cast<std::uint32_t>(c - '0');
    bool inRange = parsed <= 65535u;
    if (!inRange) {
      return fallback;
    }
    index += 1;
  }
  bool nonZero = parsed > 0u;
  if (!nonZero) {
    return fallback;
  }
  return static_cast<std::uint16_t>(parsed);
}

}

TorrentSession TorrentSession::buildDemoSession() {
  Metainfo metainfo = Metainfo::buildDemo();
  InfoHash infoHash = metainfo.infoHash();

  NodeGrid grid(3, 3);
  DistributedHashTable dht(grid);

  std::string publicIp = envStringOrDefault("KURSACH_PUBLIC_IP", "127.0.0.1");
  std::uint16_t portA = envPortOrDefault("KURSACH_PEER_PORT_A", 6881);
  std::uint16_t portB = envPortOrDefault("KURSACH_PEER_PORT_B", 6882);
  std::uint16_t portC = envPortOrDefault("KURSACH_PEER_PORT_C", 6883);
  PeerEndpoint peerA{publicIp, portA};
  PeerEndpoint peerB{publicIp, portB};
  PeerEndpoint peerC{publicIp, portC};

  dht.announcePeer(infoHash, peerA, 0);
  dht.announcePeer(infoHash, peerB, 4);
  dht.announcePeer(infoHash, peerC, 8);

  Bitfield peerAHave(4);
  peerAHave.set(0, true);
  peerAHave.set(2, true);

  Bitfield peerBHave(4);
  peerBHave.set(1, true);

  Bitfield peerCHave(4);
  peerCHave.set(3, true);

  Peer peerAObj(peerA, PeerId::fromBytes(makeBytes(10)), infoHash, peerAHave);
  peerAObj.addBlock(makeBlock(0, {1, 2, 3, 4}));
  peerAObj.addBlock(makeBlock(2, {5, 6, 7, 8}));

  Peer peerBObj(peerB, PeerId::fromBytes(makeBytes(20)), infoHash, peerBHave);
  peerBObj.addBlock(makeBlock(1, {9, 8, 7, 6}));

  Peer peerCObj(peerC, PeerId::fromBytes(makeBytes(30)), infoHash, peerCHave);
  peerCObj.addBlock(makeBlock(3, {4, 3, 2, 1}));

  ConnectionManager manager;
  PeerId selfId = PeerId::fromBytes(makeBytes(99));
  manager.enablePeerNetwork(selfId);
  manager.addPeer(std::move(peerAObj));
  manager.addPeer(std::move(peerBObj));
  manager.addPeer(std::move(peerCObj));

  TorrentDescriptor torrent = TorrentDescriptor::fromMetainfo(metainfo);
  auto strategy = std::make_unique<RarestFirstPiecePicking>();
  std::string trackerUrl = envStringOrDefault("KURSACH_TRACKER_URL", "http://127.0.0.1:6969/announce");
  TrackerClient tracker(trackerUrl);

  TorrentSession::Builder builder;
  builder.withDht(std::move(dht));
  builder.withConnectionManager(std::move(manager));
  builder.withPiecePicking(std::move(strategy));
  builder.withTorrent(std::move(torrent));
  builder.withMetainfo(std::move(metainfo));
  builder.withTracker(std::move(tracker));
  builder.withSelfId(std::move(selfId));
  builder.withDhtNodeIndex(4);
  return builder.build();
}

std::vector<PeerEndpoint> TorrentSession::discoverPeers() const {
  return peerDiscovery_.discover(torrent_.infoHash(), selfId_, dhtNodeIndex_);
}

bool TorrentSession::doHandshakes(const std::vector<PeerEndpoint>& peers) const {
  bool allOk = true;
  std::size_t checkedPeers = 0;
  for (const PeerEndpoint& peer : peers) {
    bool peerKnown = connectionManager_.hasPeer(peer);
    if (peerKnown) {
      checkedPeers += 1;
      std::optional<PeerId> peerId = connectionManager_.handshake(peer, torrent_.infoHash());
      bool handshakeOk = peerId.has_value();
      allOk = allOk && handshakeOk;
      notifyHandshakeIfOk(bus_, peer, handshakeOk);
    }
  }
  bool enoughChecks = checkedPeers >= 2;
  return allOk && enoughChecks;
}

RequestPlanner TorrentSession::makePlanner() {
  Bitfield localHave(torrent_.pieceCount());
  PieceVerifier verifier(metainfo_);
  PieceStorage storage(localHave, std::move(verifier), torrent_.pieceLength());
  auto factory = std::make_unique<DefaultMessageFactory>();
  return RequestPlanner(torrent_, connectionManager_, std::move(storage), *piecePicking_, std::move(factory));
}

bool TorrentSession::downloadAllPieces() {
  RequestPlanner planner = makePlanner();
  bool progress = true;
  while (progress) {
    PeerEndpoint peer;
    std::uint32_t piece = 0;
    bool downloaded = planner.planAndDownloadOneBlock(peer, piece);
    if (downloaded) {
      bus_.notifyBlockVerified(peer, piece);
    }
    bool complete = planner.isTorrentComplete();
    if (complete) {
      bus_.notifyTorrentComplete();
      return true;
    }
    progress = downloaded;
  }
  return planner.isTorrentComplete();
}

bool TorrentSession::runTorrentFileTest() {
  Metainfo demo = Metainfo::buildDemo();
  bool saved = demo.saveToPath("demo.torrent");
  Metainfo loaded = Metainfo::loadFromPath("demo.torrent");
  bool hashMatches = loaded.matchesInfoHash(demo.infoHash());
  bool samePieces = loaded.pieceCount() == demo.pieceCount();
  return saved && hashMatches && samePieces;
}

bool TorrentSession::runDhtNetworkTest() {
  DatagramHub hub;
  DhtNetwork sender(hub);
  DhtNetwork receiver(hub);

  bool senderBound = sender.bindNode(16881);
  bool receiverBound = receiver.bindNode(16882);
  if (!senderBound || !receiverBound) {
    return false;
  }

  DhtMessage ping;
  ping.type = DhtMessageType::Ping;
  ping.transactionId = "ping";
  ping.infoHash = InfoHash::fromBytes(makeBytes(7));
  ping.peer = PeerEndpoint{"127.0.0.1", 16882};

  bool sent = sender.sendMessage(ping, "127.0.0.1", 16882);
  std::optional<DhtMessage> received = receiver.receiveMessage();
  bool receivedOk = received.has_value();
  if (!receivedOk) {
    return false;
  }
  bool sameType = received->type == DhtMessageType::Ping;
  return sent && sameType;
}

bool TorrentSession::runDownloadTest() {
  CountingObserver observer;
  bus_.addObserver(&observer);

  bool metainfoOk = metainfo_.verifyRoundtrip();
  std::vector<PeerEndpoint> peers = discoverPeers();
  bool peersFound = peers.size() >= 2;
  bool handshakesOk = doHandshakes(peers);
  bool downloadOk = downloadAllPieces();

  bool enoughHandshakes = observer.handshakes() >= 2;
  bool enoughBlocks = observer.blocks() >= 4;
  bool torrentComplete = observer.completed();
  bool tcpDownloads = connectionManager_.tcpBlockDownloads() >= 4;
  bool networkOn = connectionManager_.peerNetworkEnabled();

  return metainfoOk && peersFound && handshakesOk && downloadOk && enoughHandshakes && enoughBlocks &&
         torrentComplete && tcpDownloads && networkOn;
}

bool TorrentSession::runTrackerUrlTest() {
  TrackerUrl url = TrackerUrl::parse("http://127.0.0.1:6969/announce");
  TrackerClient tracker("http://127.0.0.1:6969/announce");
  InfoHash hash = InfoHash::fromBytes(makeBytes(3));
  PeerId selfId = PeerId::fromBytes(makeBytes(4));
  std::vector<PeerEndpoint> peers = tracker.announce(hash, selfId);
  bool urlOk = url.valid();
  bool hostOk = url.host() == "127.0.0.1";
  bool portOk = url.port() == 6969;
  bool peersOk = peers.size() >= 2;
  return urlOk && hostOk && portOk && peersOk;
}

bool TorrentSession::runTcpPeerTest() {
  Metainfo metainfo = Metainfo::buildDemo();
  InfoHash hash = metainfo.infoHash();

  Bitfield have(4);
  have.set(0, true);
  Peer peer(PeerEndpoint{"127.0.0.1", 7901}, PeerId::fromBytes(makeBytes(11)), hash, have);
  peer.addBlock(makeBlock(0, {1, 2, 3, 4}));

  TcpHub hub;
  PeerTcpService service;
  service.attach(hub, 7901, std::move(peer));

  PeerTransport transport(hub);
  PeerEndpoint endpoint{"127.0.0.1", 7901};
  PeerId selfId = PeerId::fromBytes(makeBytes(12));
  std::optional<Block> block = transport.requestBlock(endpoint, hash, selfId, 7900, service, 7901, 0, 0, 4);
  bool received = block.has_value();
  if (!received) {
    return false;
  }
  bool sameBytes = block->data.size() == 4;
  return sameBytes;
}

bool TorrentSession::runMagnetLinkTest() {
  Metainfo demo = Metainfo::buildDemo();
  std::string hashHex = bytesToHex(demo.infoHash().bytes());
  std::string uri = "magnet:?xt=urn:btih:" + hashHex + "&tr=http://127.0.0.1:6969/announce";
  MagnetLink link = MagnetLink::parse(uri);
  bool valid = link.valid();
  bool hashMatches = link.infoHash() == demo.infoHash();
  bool hasTracker = !link.trackers().empty();
  return valid && hashMatches && hasTracker;
}

bool TorrentSession::runTrackerResponseParserTest() {
  BencodeList peerList;
  peerList.push_back(BencodeValue(std::string("127.0.0.1:6881")));
  peerList.push_back(BencodeValue(std::string("127.0.0.1:6882")));
  peerList.push_back(BencodeValue(std::string("127.0.0.1:70000")));
  BencodeDict response;
  response.emplace("peers", BencodeValue(peerList));
  std::vector<PeerEndpoint> peers = TrackerResponseParser::parsePeers(BencodeValue(response));
  bool listOk = peers.size() == 2;
  bool firstOk = peers[0].host == "127.0.0.1" && peers[0].port == 6881;

  std::string compactInvalid;
  compactInvalid.push_back(static_cast<char>(127));
  compactInvalid.push_back(static_cast<char>(0));
  compactInvalid.push_back(static_cast<char>(0));
  compactInvalid.push_back(static_cast<char>(1));
  compactInvalid.push_back(static_cast<char>(0x1A));
  compactInvalid.push_back(static_cast<char>(0xE1));
  compactInvalid.push_back(static_cast<char>(1));
  BencodeDict compactResponse;
  compactResponse.emplace("peers", BencodeValue(compactInvalid));
  std::vector<PeerEndpoint> compactPeers =
      TrackerResponseParser::parsePeers(BencodeValue(compactResponse));
  bool compactRejected = compactPeers.empty();

  return listOk && firstOk && compactRejected;
}

bool TorrentSession::runBencodeValidationTest() {
  std::vector<std::uint8_t> trailing = {'4', ':', 's', 'p', 'a', 'm', 'x'};
  bool trailingRejected = false;
  try {
    BencodeDecoder::decode(trailing);
  } catch (const std::invalid_argument&) {
    trailingRejected = true;
  }

  std::vector<std::uint8_t> leadingZeroInt = {'i', '0', '1', 'e'};
  bool leadingZeroRejected = false;
  try {
    BencodeDecoder::decode(leadingZeroInt);
  } catch (const std::invalid_argument&) {
    leadingZeroRejected = true;
  }

  return trailingRejected && leadingZeroRejected;
}

bool TorrentSession::runTrackerUrlValidationTest() {
  TrackerUrl good = TrackerUrl::parse("http://127.0.0.1:6969/announce");
  TrackerUrl badPort = TrackerUrl::parse("http://127.0.0.1:70000/announce");
  TrackerUrl badChars = TrackerUrl::parse("http://127.0.0.1:69ab/announce");
  TrackerUrl badHost = TrackerUrl::parse("http:///announce");
  TrackerUrl badScheme = TrackerUrl::parse("udp://127.0.0.1:6969/announce");
  TrackerUrl zeroPort = TrackerUrl::parse("http://127.0.0.1:0/announce");
  bool goodValid = good.valid();
  bool badPortInvalid = !badPort.valid();
  bool badCharsInvalid = !badChars.valid();
  bool badHostInvalid = !badHost.valid();
  bool badSchemeInvalid = !badScheme.valid();
  bool zeroPortInvalid = !zeroPort.valid();
  return goodValid && badPortInvalid && badCharsInvalid && badHostInvalid && badSchemeInvalid &&
         zeroPortInvalid;
}

bool TorrentSession::runPeerWireCodecValidationTest() {
  std::array<std::uint8_t, 20> hashBytes = makeBytes(31);
  std::array<std::uint8_t, 20> peerBytes = makeBytes(32);
  InfoHash hash = InfoHash::fromBytes(hashBytes);
  PeerId peerId = PeerId::fromBytes(peerBytes);

  std::vector<std::uint8_t> validHandshake = PeerWireCodec::encodeHandshake(hash, peerId);
  bool validHandshakeAccepted = PeerWireCodec::decodeHandshake(validHandshake).has_value();

  std::vector<std::uint8_t> shortHandshake = validHandshake;
  shortHandshake.pop_back();
  bool shortRejected = !PeerWireCodec::decodeHandshake(shortHandshake).has_value();

  std::vector<std::uint8_t> badHeaderHandshake = validHandshake;
  badHeaderHandshake[1] = static_cast<std::uint8_t>('X');
  bool badHeaderRejected = !PeerWireCodec::decodeHandshake(badHeaderHandshake).has_value();

  RequestBlockMessage req;
  req.index.piece = 1;
  req.index.offset = 0;
  req.index.length = 4;
  std::vector<std::uint8_t> validRequest = PeerWireCodec::encodeRequest(req);
  bool requestAccepted = PeerWireCodec::decodeRequest(validRequest).has_value();
  validRequest.push_back(0);
  bool extraRequestRejected = !PeerWireCodec::decodeRequest(validRequest).has_value();

  BlockMessage block;
  block.index.piece = 1;
  block.index.offset = 0;
  block.data = {1, 2, 3, 4};
  block.index.length = static_cast<std::uint32_t>(block.data.size());
  std::vector<std::uint8_t> validBlock = PeerWireCodec::encodeBlock(block);
  bool blockAccepted = PeerWireCodec::decodeBlock(validBlock).has_value();
  validBlock.push_back(0);
  bool extraBlockRejected = !PeerWireCodec::decodeBlock(validBlock).has_value();

  return validHandshakeAccepted && shortRejected && badHeaderRejected && requestAccepted &&
         extraRequestRejected && blockAccepted && extraBlockRejected;
}

bool TorrentSession::runPeerDiscoveryValidationTest() {
  Metainfo metainfo = Metainfo::buildDemo();
  InfoHash hash = metainfo.infoHash();
  NodeGrid grid(2, 2);
  DistributedHashTable dht(grid);
  PeerEndpoint validPeer{"127.0.0.1", 6881};
  PeerEndpoint badPort{"127.0.0.1", 0};
  PeerEndpoint badHost{"", 6882};
  dht.announcePeer(hash, validPeer, 0);

  bool badPortRejected = false;
  try {
    dht.announcePeer(hash, badPort, 0);
  } catch (const std::invalid_argument&) {
    badPortRejected = true;
  }

  bool badHostRejected = false;
  try {
    dht.announcePeer(hash, badHost, 0);
  } catch (const std::invalid_argument&) {
    badHostRejected = true;
  }

  TrackerClient tracker("http://127.0.0.1:6969/announce");
  PeerDiscovery discovery(std::move(tracker), dht);
  PeerId selfId = PeerId::fromBytes(makeBytes(50));
  std::vector<PeerEndpoint> peers = discovery.discover(hash, selfId, 0);
  bool allValid = true;
  for (const PeerEndpoint& peer : peers) {
    bool valid = !peer.host.empty() && peer.port > 0u;
    allValid = allValid && valid;
  }
  return badPortRejected && badHostRejected && allValid;
}

bool TorrentSession::runSelfTest() {
  bool fileOk = runTorrentFileTest();
  bool dhtOk = runDhtNetworkTest();
  bool trackerOk = runTrackerUrlTest();
  bool tcpOk = runTcpPeerTest();
  bool magnetOk = runMagnetLinkTest();
  bool parserOk = runTrackerResponseParserTest();
  bool bencodeValidationOk = runBencodeValidationTest();
  bool trackerValidationOk = runTrackerUrlValidationTest();
  bool codecValidationOk = runPeerWireCodecValidationTest();
  bool discoveryValidationOk = runPeerDiscoveryValidationTest();
  TorrentSession session = buildDemoSession();
  bool downloadOk = session.runDownloadTest();
  return fileOk && dhtOk && trackerOk && tcpOk && magnetOk && parserOk && bencodeValidationOk &&
         trackerValidationOk && codecValidationOk && discoveryValidationOk && downloadOk;
}

}
