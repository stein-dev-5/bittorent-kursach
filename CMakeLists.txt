cmake_minimum_required(VERSION 3.20)
project(kursach LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(kursach
  src/main.cpp
  src/core/Bitfield.cpp
  src/core/Crc32.cpp
  src/core/Identifiers.cpp
  src/core/Messages.cpp
  src/dht/DhtCodec.cpp
  src/dht/DhtNetwork.cpp
  src/dht/DistributedHashTable.cpp
  src/dht/NodeGrid.cpp
  src/io/FileBytes.cpp
  src/net/DatagramHub.cpp
  src/net/TcpHub.cpp
  src/net/TcpSocket.cpp
  src/net/UdpSocket.cpp
  src/net/Winsock.cpp
  src/protocol/PeerChannel.cpp
  src/protocol/PeerTcpService.cpp
  src/protocol/PeerTransport.cpp
  src/protocol/PeerWireCodec.cpp
  src/storage/FragmentRarity.cpp
  src/storage/PieceStorage.cpp
  src/session/ConnectionManager.cpp
  src/session/PeerNetworkStack.cpp
  src/session/PeerDiscovery.cpp
  src/session/PiecePicking.cpp
  src/session/RequestPlanner.cpp
  src/session/TorrentSession.cpp
  src/torrent/Bencode.cpp
  src/torrent/MagnetLink.cpp
  src/torrent/Metainfo.cpp
  src/torrent/TrackerResponseParser.cpp
  src/torrent/PieceVerifier.cpp
  src/torrent/Sha1.cpp
  src/torrent/TorrentDescriptor.cpp
  src/torrent/TrackerClient.cpp
  src/torrent/TrackerUrl.cpp
)

target_include_directories(kursach PRIVATE src)

if (MSVC)
  target_compile_options(kursach PRIVATE /W4 /permissive-)
else()
  target_compile_options(kursach PRIVATE -Wall -Wextra -Wpedantic)
endif()

if (WIN32)
  target_link_libraries(kursach PRIVATE ws2_32)
endif()

