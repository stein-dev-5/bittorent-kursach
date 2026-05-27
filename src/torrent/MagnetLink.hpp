#pragma once

#include "core/Identifiers.hpp"

#include <string>
#include <vector>

namespace kursach {

class MagnetLink final {
public:
  static MagnetLink parse(const std::string& uri);

  const InfoHash& infoHash() const;
  const std::vector<std::string>& trackers() const;
  bool valid() const;

private:
  MagnetLink(InfoHash infoHash, std::vector<std::string> trackers, bool valid);

  InfoHash infoHash_;
  std::vector<std::string> trackers_;
  bool valid_ = false;
};

}
