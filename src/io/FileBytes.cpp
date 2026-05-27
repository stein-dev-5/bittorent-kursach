#include "io/FileBytes.hpp"

#include <cstdio>
#include <stdexcept>

namespace kursach {

std::vector<std::uint8_t> FileBytes::readAll(const std::string& path) {
  FILE* file = std::fopen(path.c_str(), "rb");
  if (file == nullptr) {
    throw std::runtime_error("cannot open file for read");
  }

  if (std::fseek(file, 0, SEEK_END) != 0) {
    std::fclose(file);
    throw std::runtime_error("cannot seek file");
  }

  long fileSize = std::ftell(file);
  if (fileSize < 0) {
    std::fclose(file);
    throw std::runtime_error("cannot determine file size");
  }

  if (std::fseek(file, 0, SEEK_SET) != 0) {
    std::fclose(file);
    throw std::runtime_error("cannot rewind file");
  }

  std::vector<std::uint8_t> data(static_cast<std::size_t>(fileSize));
  std::size_t readCount = 0;
  if (fileSize > 0) {
    readCount = std::fread(data.data(), 1, data.size(), file);
  }
  std::fclose(file);

  if (readCount != data.size()) {
    throw std::runtime_error("incomplete file read");
  }

  return data;
}

bool FileBytes::writeAll(const std::string& path, const std::vector<std::uint8_t>& data) {
  FILE* file = std::fopen(path.c_str(), "wb");
  if (file == nullptr) {
    return false;
  }

  bool ok = true;
  if (!data.empty()) {
    std::size_t written = std::fwrite(data.data(), 1, data.size(), file);
    ok = written == data.size();
  }

  std::fclose(file);
  return ok;
}

}
