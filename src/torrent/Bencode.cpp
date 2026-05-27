#include "torrent/Bencode.hpp"

#include <stdexcept>

namespace kursach {

BencodeValue::BencodeValue() : data_(std::monostate{}) {}

BencodeValue::BencodeValue(std::int64_t value) : data_(value) {}

BencodeValue::BencodeValue(std::string value) : data_(std::move(value)) {}

BencodeValue::BencodeValue(BencodeList value) : data_(std::move(value)) {}

BencodeValue::BencodeValue(BencodeDict value) : data_(std::move(value)) {}

bool BencodeValue::isInt() const {
  return std::holds_alternative<std::int64_t>(data_);
}

bool BencodeValue::isString() const {
  return std::holds_alternative<std::string>(data_);
}

bool BencodeValue::isList() const {
  return std::holds_alternative<BencodeList>(data_);
}

bool BencodeValue::isDict() const {
  return std::holds_alternative<BencodeDict>(data_);
}

std::int64_t BencodeValue::asInt() const {
  return std::get<std::int64_t>(data_);
}

const std::string& BencodeValue::asString() const {
  return std::get<std::string>(data_);
}

const BencodeList& BencodeValue::asList() const {
  return std::get<BencodeList>(data_);
}

const BencodeDict& BencodeValue::asDict() const {
  return std::get<BencodeDict>(data_);
}

namespace {

void appendAscii(std::vector<std::uint8_t>& out, std::int64_t value) {
  std::string text = std::to_string(value);
  for (char symbol : text) {
    out.push_back(static_cast<std::uint8_t>(symbol));
  }
}

void encodeValue(std::vector<std::uint8_t>& out, const BencodeValue& value);

void encodeString(std::vector<std::uint8_t>& out, const std::string& text) {
  appendAscii(out, static_cast<std::int64_t>(text.size()));
  out.push_back(':');
  for (char symbol : text) {
    out.push_back(static_cast<std::uint8_t>(symbol));
  }
}

void encodeList(std::vector<std::uint8_t>& out, const BencodeList& list) {
  out.push_back('l');
  for (const BencodeValue& item : list) {
    encodeValue(out, item);
  }
  out.push_back('e');
}

void encodeDict(std::vector<std::uint8_t>& out, const BencodeDict& dict) {
  out.push_back('d');
  for (const auto& entry : dict) {
    encodeString(out, entry.first);
    encodeValue(out, entry.second);
  }
  out.push_back('e');
}

void encodeValue(std::vector<std::uint8_t>& out, const BencodeValue& value) {
  if (value.isInt()) {
    out.push_back('i');
    appendAscii(out, value.asInt());
    out.push_back('e');
    return;
  }
  if (value.isString()) {
    encodeString(out, value.asString());
    return;
  }
  if (value.isList()) {
    encodeList(out, value.asList());
    return;
  }
  if (value.isDict()) {
    encodeDict(out, value.asDict());
    return;
  }
}

std::size_t readLength(std::span<const std::uint8_t>& bytes) {
  bool hasDigits = false;
  bool hasLeadingZero = false;
  bool firstDigit = true;
  std::size_t length = 0;
  while (!bytes.empty()) {
    std::uint8_t symbol = bytes.front();
    bool isDigit = symbol >= '0' && symbol <= '9';
    if (!isDigit) {
      break;
    }
    if (firstDigit) {
      hasLeadingZero = symbol == '0';
      firstDigit = false;
    }
    if (hasLeadingZero && hasDigits) {
      throw std::invalid_argument("invalid bencode string");
    }
    length = length * 10u + static_cast<std::size_t>(symbol - '0');
    bytes = bytes.subspan(1);
    hasDigits = true;
  }
  if (!hasDigits) {
    throw std::invalid_argument("invalid bencode string");
  }
  return length;
}

BencodeValue decodeValue(std::span<const std::uint8_t>& bytes);

BencodeValue decodeString(std::span<const std::uint8_t>& bytes) {
  std::size_t length = readLength(bytes);
  if (bytes.empty() || bytes.front() != ':') {
    throw std::invalid_argument("invalid bencode string");
  }
  bytes = bytes.subspan(1);
  if (bytes.size() < length) {
    throw std::invalid_argument("truncated bencode string");
  }
  std::string text;
  text.reserve(length);
  for (std::size_t index = 0; index < length; ++index) {
    text.push_back(static_cast<char>(bytes[index]));
  }
  bytes = bytes.subspan(length);
  return BencodeValue(text);
}

BencodeValue decodeList(std::span<const std::uint8_t>& bytes) {
  if (bytes.empty() || bytes.front() != 'l') {
    throw std::invalid_argument("invalid bencode list");
  }
  bytes = bytes.subspan(1);
  BencodeList list;
  while (!bytes.empty() && bytes.front() != 'e') {
    list.push_back(decodeValue(bytes));
  }
  if (bytes.empty() || bytes.front() != 'e') {
    throw std::invalid_argument("unterminated bencode list");
  }
  bytes = bytes.subspan(1);
  return BencodeValue(std::move(list));
}

BencodeValue decodeDict(std::span<const std::uint8_t>& bytes) {
  if (bytes.empty() || bytes.front() != 'd') {
    throw std::invalid_argument("invalid bencode dict");
  }
  bytes = bytes.subspan(1);
  BencodeDict dict;
  while (!bytes.empty() && bytes.front() != 'e') {
    BencodeValue keyValue = decodeString(bytes);
    BencodeValue itemValue = decodeValue(bytes);
    dict.emplace(keyValue.asString(), std::move(itemValue));
  }
  if (bytes.empty() || bytes.front() != 'e') {
    throw std::invalid_argument("unterminated bencode dict");
  }
  bytes = bytes.subspan(1);
  return BencodeValue(std::move(dict));
}

std::int64_t readIntDigits(std::span<const std::uint8_t>& bytes) {
  std::int64_t value = 0;
  bool hasDigits = false;
  while (!bytes.empty() && bytes.front() != 'e') {
    std::uint8_t symbol = bytes.front();
    bool isDigit = symbol >= '0' && symbol <= '9';
    if (!isDigit) {
      throw std::invalid_argument("invalid bencode int");
    }
    hasDigits = true;
    value = value * 10 + static_cast<std::int64_t>(bytes.front() - '0');
    bytes = bytes.subspan(1);
  }
  if (!hasDigits) {
    throw std::invalid_argument("invalid bencode int");
  }
  return value;
}

BencodeValue decodeInt(std::span<const std::uint8_t>& bytes) {
  std::int64_t value = 0;
  bool negative = false;
  if (!bytes.empty() && bytes.front() == '-') {
    negative = true;
    bytes = bytes.subspan(1);
  }
  bool leadingZeroPrefix = bytes.size() >= 2u && bytes[0] == '0' && bytes[1] != 'e';
  if (leadingZeroPrefix) {
    throw std::invalid_argument("invalid bencode int");
  }
  value = readIntDigits(bytes);
  if (negative && value == 0) {
    throw std::invalid_argument("invalid bencode int");
  }
  if (bytes.empty() || bytes.front() != 'e') {
    throw std::invalid_argument("invalid bencode int");
  }
  bytes = bytes.subspan(1);
  if (negative) {
    value = -value;
  }
  return BencodeValue(value);
}

BencodeValue decodeValue(std::span<const std::uint8_t>& bytes) {
  if (bytes.empty()) {
    throw std::invalid_argument("empty bencode input");
  }
  std::uint8_t marker = bytes.front();
  if (marker == 'i') {
    bytes = bytes.subspan(1);
    return decodeInt(bytes);
  }
  if (marker == 'l') {
    return decodeList(bytes);
  }
  if (marker == 'd') {
    return decodeDict(bytes);
  }
  if (marker >= '0' && marker <= '9') {
    return decodeString(bytes);
  }
  throw std::invalid_argument("unknown bencode token");
}

}

std::vector<std::uint8_t> BencodeEncoder::encode(const BencodeValue& value) {
  std::vector<std::uint8_t> out;
  encodeValue(out, value);
  return out;
}

BencodeValue BencodeDecoder::decode(std::span<const std::uint8_t> bytes) {
  std::span<const std::uint8_t> cursor = bytes;
  BencodeValue root = decodeValue(cursor);
  bool fullyConsumed = cursor.empty();
  if (!fullyConsumed) {
    throw std::invalid_argument("trailing bencode bytes");
  }
  return root;
}

}
