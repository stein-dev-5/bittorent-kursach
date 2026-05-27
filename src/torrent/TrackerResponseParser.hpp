#pragma once

#include "core/Identifiers.hpp"
#include "torrent/Bencode.hpp"

#include <vector>

namespace kursach {

class TrackerResponseParser final {
public:
  static std::vector<PeerEndpoint> parsePeers(const BencodeValue& response);
};

}
