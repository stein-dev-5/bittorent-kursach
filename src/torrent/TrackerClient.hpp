#pragma once

#include "core/Identifiers.hpp"

#include <string>
#include <vector>

namespace kursach {

class TrackerClient final {
public:
  explicit TrackerClient(std::string announceUrl);

  const std::string& announceUrl() const;
  std::vector<PeerEndpoint> announce(const InfoHash& infoHash, const PeerId& selfId) const;

private:
  std::string announceUrl_;
};

}
