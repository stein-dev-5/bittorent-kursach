#pragma once

#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace kursach {

class BencodeValue;

using BencodeList = std::vector<BencodeValue>;
using BencodeDict = std::map<std::string, BencodeValue>;

class BencodeValue final {
public:
  BencodeValue();
  explicit BencodeValue(std::int64_t value);
  explicit BencodeValue(std::string value);
  explicit BencodeValue(BencodeList value);
  explicit BencodeValue(BencodeDict value);

  bool isInt() const;
  bool isString() const;
  bool isList() const;
  bool isDict() const;

  std::int64_t asInt() const;
  const std::string& asString() const;
  const BencodeList& asList() const;
  const BencodeDict& asDict() const;

private:
  std::variant<std::monostate, std::int64_t, std::string, BencodeList, BencodeDict> data_;
};

class BencodeEncoder final {
public:
  static std::vector<std::uint8_t> encode(const BencodeValue& value);
};

class BencodeDecoder final {
public:
  static BencodeValue decode(std::span<const std::uint8_t> bytes);
};

}
