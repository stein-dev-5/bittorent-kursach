#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace kursach {

class FileBytes final {
public:
  static std::vector<std::uint8_t> readAll(const std::string& path);
  static bool writeAll(const std::string& path, const std::vector<std::uint8_t>& data);
};

}
