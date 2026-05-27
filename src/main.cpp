#include "core/Crc32.hpp"
#include "io/FileBytes.hpp"
#include "net/Winsock.hpp"
#include "session/TorrentSession.hpp"

#include <cstdint>
#include <exception>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

namespace {

constexpr std::uint32_t kMagic = 0x4B525348u;
constexpr std::uint64_t kMaxTransferSize = 512ull * 1024ull * 1024ull;
constexpr std::size_t kCoreHeaderSize = 18u;
constexpr std::uint16_t kMaxNameSize = 255u;
constexpr std::uint32_t kDefaultMaxParallel = 4u;

std::uint16_t parsePort(const char* text, bool& ok) {
  ok = false;
  std::uint32_t value = 0;
  std::size_t index = 0;
  while (text[index] != '\0') {
    char c = text[index];
    bool digit = c >= '0' && c <= '9';
    if (!digit) {
      return 0;
    }
    value = value * 10u + static_cast<std::uint32_t>(c - '0');
    bool inRange = value <= 65535u;
    if (!inRange) {
      return 0;
    }
    index += 1;
  }
  bool nonZero = value > 0u;
  if (!nonZero) {
    return 0;
  }
  ok = true;
  return static_cast<std::uint16_t>(value);
}

std::uint32_t parseCountAllowZero(const char* text, bool& ok) {
  ok = false;
  std::uint32_t value = 0;
  std::size_t index = 0;
  while (text[index] != '\0') {
    char c = text[index];
    bool digit = c >= '0' && c <= '9';
    if (!digit) {
      return 0;
    }
    std::uint32_t next = value * 10u + static_cast<std::uint32_t>(c - '0');
    bool overflow = next < value;
    if (overflow) {
      return 0;
    }
    value = next;
    index += 1;
  }
  ok = true;
  return value;
}

std::uint32_t envMaxParallelOrDefault() {
  const char* value = std::getenv("KURSACH_MAX_PARALLEL");
  bool missing = value == nullptr;
  if (missing) {
    return kDefaultMaxParallel;
  }
  bool ok = false;
  std::uint32_t parsed = parseCountAllowZero(value, ok);
  if (!ok) {
    return kDefaultMaxParallel;
  }
  bool nonZero = parsed > 0u;
  if (!nonZero) {
    return kDefaultMaxParallel;
  }
  return parsed;
}

bool sendAll(SOCKET socketHandle, const std::uint8_t* data, std::size_t size) {
  std::size_t sentTotal = 0;
  while (sentTotal < size) {
    const char* ptr = reinterpret_cast<const char*>(data + sentTotal);
    int sent = ::send(socketHandle, ptr, static_cast<int>(size - sentTotal), 0);
    bool sendOk = sent > 0;
    if (!sendOk) {
      return false;
    }
    sentTotal += static_cast<std::size_t>(sent);
  }
  return true;
}

bool sendAllWithProgress(SOCKET socketHandle,
                         const std::uint8_t* data,
                         std::size_t size,
                         const char* label) {
  std::size_t sentTotal = 0;
  std::size_t step = 8u * 1024u * 1024u;
  std::size_t nextLog = step;
  while (sentTotal < size) {
    const char* ptr = reinterpret_cast<const char*>(data + sentTotal);
    int sent = ::send(socketHandle, ptr, static_cast<int>(size - sentTotal), 0);
    bool sendOk = sent > 0;
    if (!sendOk) {
      return false;
    }
    sentTotal += static_cast<std::size_t>(sent);
    bool shouldLog = sentTotal >= nextLog || sentTotal == size;
    if (shouldLog) {
      std::uint32_t pct = 0;
      if (size > 0) {
        pct = static_cast<std::uint32_t>((sentTotal * 100u) / size);
      }
      std::printf("%s %u%%\n", label, static_cast<unsigned>(pct));
      nextLog += step;
    }
  }
  return true;
}

bool recvAll(SOCKET socketHandle, std::uint8_t* data, std::size_t size) {
  std::size_t recvTotal = 0;
  while (recvTotal < size) {
    char* ptr = reinterpret_cast<char*>(data + recvTotal);
    int received = ::recv(socketHandle, ptr, static_cast<int>(size - recvTotal), 0);
    bool recvOk = received > 0;
    if (!recvOk) {
      return false;
    }
    recvTotal += static_cast<std::size_t>(received);
  }
  return true;
}

bool recvAllWithProgress(SOCKET socketHandle,
                         std::uint8_t* data,
                         std::size_t size,
                         const char* label) {
  std::size_t recvTotal = 0;
  std::size_t step = 8u * 1024u * 1024u;
  std::size_t nextLog = step;
  while (recvTotal < size) {
    char* ptr = reinterpret_cast<char*>(data + recvTotal);
    int received = ::recv(socketHandle, ptr, static_cast<int>(size - recvTotal), 0);
    bool recvOk = received > 0;
    if (!recvOk) {
      return false;
    }
    recvTotal += static_cast<std::size_t>(received);
    bool shouldLog = recvTotal >= nextLog || recvTotal == size;
    if (shouldLog) {
      std::uint32_t pct = 0;
      if (size > 0) {
        pct = static_cast<std::uint32_t>((recvTotal * 100u) / size);
      }
      std::printf("%s %u%%\n", label, static_cast<unsigned>(pct));
      nextLog += step;
    }
  }
  return true;
}

void appendU32(std::vector<std::uint8_t>& out, std::uint32_t value) {
  out.push_back(static_cast<std::uint8_t>((value >> 24u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 16u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 8u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>(value & 0xFFu));
}

void appendU64(std::vector<std::uint8_t>& out, std::uint64_t value) {
  out.push_back(static_cast<std::uint8_t>((value >> 56u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 48u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 40u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 32u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 24u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 16u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>((value >> 8u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>(value & 0xFFu));
}

std::uint32_t readU32(const std::uint8_t* data, std::size_t offset) {
  return (static_cast<std::uint32_t>(data[offset]) << 24u) |
         (static_cast<std::uint32_t>(data[offset + 1]) << 16u) |
         (static_cast<std::uint32_t>(data[offset + 2]) << 8u) |
         static_cast<std::uint32_t>(data[offset + 3]);
}

std::uint64_t readU64(const std::uint8_t* data, std::size_t offset) {
  return (static_cast<std::uint64_t>(data[offset]) << 56u) |
         (static_cast<std::uint64_t>(data[offset + 1]) << 48u) |
         (static_cast<std::uint64_t>(data[offset + 2]) << 40u) |
         (static_cast<std::uint64_t>(data[offset + 3]) << 32u) |
         (static_cast<std::uint64_t>(data[offset + 4]) << 24u) |
         (static_cast<std::uint64_t>(data[offset + 5]) << 16u) |
         (static_cast<std::uint64_t>(data[offset + 6]) << 8u) |
         static_cast<std::uint64_t>(data[offset + 7]);
}

std::uint16_t readU16(const std::uint8_t* data, std::size_t offset) {
  return static_cast<std::uint16_t>((static_cast<std::uint16_t>(data[offset]) << 8u) |
                                    static_cast<std::uint16_t>(data[offset + 1]));
}

void appendU16(std::vector<std::uint8_t>& out, std::uint16_t value) {
  out.push_back(static_cast<std::uint8_t>((value >> 8u) & 0xFFu));
  out.push_back(static_cast<std::uint8_t>(value & 0xFFu));
}

std::string fileNameFromPath(const char* path) {
  std::size_t lastSlash = 0;
  std::size_t index = 0;
  while (path[index] != '\0') {
    bool slash = path[index] == '/' || path[index] == '\\';
    if (slash) {
      lastSlash = index + 1;
    }
    index += 1;
  }
  std::string name = std::string(path + lastSlash);
  bool empty = name.empty();
  if (empty) {
    return "file.bin";
  }
  return name;
}

std::string sanitizeName(std::string name) {
  for (char& c : name) {
    bool bad = c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' ||
               c == '>' || c == '|';
    if (bad) {
      c = '_';
    }
  }
  bool empty = name.empty();
  if (empty) {
    return "file.bin";
  }
  return name;
}

bool serveClientOnce(SOCKET client,
                     const std::shared_ptr<std::vector<std::uint8_t>>& header,
                     const std::shared_ptr<std::vector<std::uint8_t>>& fileData) {
  bool headerSent = sendAll(client, header->data(), header->size());
  bool dataSent = sendAllWithProgress(client, fileData->data(), fileData->size(), "SEED_SEND");
  closesocket(client);
  return headerSent && dataSent;
}

bool runSeed(const char* filePath, std::uint16_t port, std::uint32_t maxClients) {
#ifdef _WIN32
  std::vector<std::uint8_t> sourceFileData = kursach::FileBytes::readAll(filePath);
  std::string fileName = sanitizeName(fileNameFromPath(filePath));
  bool nameSizeOk = fileName.size() <= static_cast<std::size_t>(kMaxNameSize);
  if (!nameSizeOk) {
    return false;
  }
  bool fileSizeOk = sourceFileData.size() <= kMaxTransferSize;
  if (!fileSizeOk) {
    return false;
  }
  kursach::ensureWinsock();

  SOCKET server = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (server == INVALID_SOCKET) {
    return false;
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_ANY);
  address.sin_port = htons(port);

  int bindResult = ::bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address));
  if (bindResult != 0) {
    closesocket(server);
    return false;
  }

  int listenResult = ::listen(server, 8);
  if (listenResult != 0) {
    closesocket(server);
    return false;
  }

  std::printf("SEED_READY port=%u size=%llu name=%s clients=%u\n",
              static_cast<unsigned>(port),
              static_cast<unsigned long long>(sourceFileData.size()),
              fileName.c_str(),
              static_cast<unsigned>(maxClients));
  std::uint32_t maxParallel = envMaxParallelOrDefault();
  std::printf("SEED_MAX_PARALLEL %u\n", static_cast<unsigned>(maxParallel));

  std::uint64_t fileSize = static_cast<std::uint64_t>(sourceFileData.size());
  std::uint32_t crc = kursach::Crc32::of(sourceFileData);
  std::vector<std::uint8_t> header;
  header.reserve(kCoreHeaderSize + fileName.size());
  appendU32(header, kMagic);
  appendU64(header, fileSize);
  appendU32(header, crc);
  appendU16(header, static_cast<std::uint16_t>(fileName.size()));
  header.insert(header.end(), fileName.begin(), fileName.end());
  auto sharedHeader = std::make_shared<std::vector<std::uint8_t>>(std::move(header));
  auto sharedFileData = std::make_shared<std::vector<std::uint8_t>>(std::move(sourceFileData));

  bool allOk = true;
  std::atomic<bool> allOkAtomic(true);
  std::atomic<std::uint32_t> activeWorkers(0u);
  std::uint32_t served = 0;
  bool infinite = maxClients == 0u;
  std::vector<std::thread> workers;
  while (infinite || served < maxClients) {
    while (activeWorkers.load() >= maxParallel) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    SOCKET client = ::accept(server, nullptr, nullptr);
    bool accepted = client != INVALID_SOCKET;
    if (!accepted) {
      allOk = false;
      served = maxClients > 0u ? maxClients : 1u;
    }
    if (accepted) {
      served += 1;
      std::uint32_t clientIndex = served;
      if (infinite) {
        activeWorkers.fetch_add(1u);
        std::thread worker([client, sharedHeader, sharedFileData, clientIndex, &activeWorkers]() {
          bool clientOk = serveClientOnce(client, sharedHeader, sharedFileData);
          std::printf("SEED_CLIENT %u/0 %s\n", static_cast<unsigned>(clientIndex), clientOk ? "ok" : "failed");
          activeWorkers.fetch_sub(1u);
        });
        worker.detach();
      }
      if (!infinite) {
        activeWorkers.fetch_add(1u);
        workers.emplace_back(
            [client, sharedHeader, sharedFileData, clientIndex, maxClients, &allOkAtomic, &activeWorkers]() {
          bool clientOk = serveClientOnce(client, sharedHeader, sharedFileData);
          if (!clientOk) {
            allOkAtomic.store(false);
          }
          std::printf("SEED_CLIENT %u/%u %s\n",
                      static_cast<unsigned>(clientIndex),
                      static_cast<unsigned>(maxClients),
                      clientOk ? "ok" : "failed");
          activeWorkers.fetch_sub(1u);
        });
      }
    }
  }
  closesocket(server);
  for (std::thread& worker : workers) {
    worker.join();
  }
  allOk = allOk && allOkAtomic.load();
  return allOk;
#else
  (void)filePath;
  (void)port;
  return false;
#endif
}

bool runDownload(const char* host, std::uint16_t port, const char* outputPath) {
#ifdef _WIN32
  kursach::ensureWinsock();

  SOCKET sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock == INVALID_SOCKET) {
    return false;
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  int parseResult = inet_pton(AF_INET, host, &address.sin_addr);
  if (parseResult != 1) {
    closesocket(sock);
    return false;
  }

  int connectResult = ::connect(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address));
  if (connectResult != 0) {
    closesocket(sock);
    return false;
  }

  std::vector<std::uint8_t> coreHeader(kCoreHeaderSize);
  bool coreReceived = recvAll(sock, coreHeader.data(), coreHeader.size());
  if (!coreReceived) {
    closesocket(sock);
    return false;
  }

  std::uint32_t magic = readU32(coreHeader.data(), 0);
  bool magicOk = magic == kMagic;
  if (!magicOk) {
    closesocket(sock);
    return false;
  }
  std::uint64_t fileSize = readU64(coreHeader.data(), 4);
  bool sizeOk = fileSize <= kMaxTransferSize;
  if (!sizeOk) {
    closesocket(sock);
    return false;
  }
  std::uint32_t expectedCrc = readU32(coreHeader.data(), 12);
  std::uint16_t nameSize = readU16(coreHeader.data(), 16);
  bool nameOk = nameSize > 0u && nameSize <= kMaxNameSize;
  if (!nameOk) {
    closesocket(sock);
    return false;
  }
  std::vector<std::uint8_t> nameBytes(nameSize);
  bool nameReceived = recvAll(sock, nameBytes.data(), nameBytes.size());
  if (!nameReceived) {
    closesocket(sock);
    return false;
  }
  std::string receivedName(nameBytes.begin(), nameBytes.end());
  std::string safeName = sanitizeName(receivedName);

  std::vector<std::uint8_t> data(static_cast<std::size_t>(fileSize));
  bool dataReceived = recvAllWithProgress(sock, data.data(), data.size(), "DOWNLOAD_RECV");
  closesocket(sock);
  if (!dataReceived) {
    return false;
  }
  std::uint32_t actualCrc = kursach::Crc32::of(data);
  bool crcOk = actualCrc == expectedCrc;
  if (!crcOk) {
    return false;
  }

  std::string finalOutput = outputPath;
  bool useRemoteName = finalOutput == "-";
  if (useRemoteName) {
    finalOutput = safeName;
  }
  return kursach::FileBytes::writeAll(finalOutput, data);
#else
  (void)host;
  (void)port;
  (void)outputPath;
  return false;
#endif
}

int runCli(int argc, char** argv) {
  if (argc < 2) {
    kursach::TorrentSession session = kursach::TorrentSession::buildDemoSession();
    bool ok = session.runSelfTest();
    return ok ? 0 : 1;
  }

  std::string mode = argv[1];
  bool portOk = false;

  if (mode == "seed" && (argc == 4 || argc == 5)) {
    std::uint16_t port = parsePort(argv[3], portOk);
    if (!portOk) {
      std::printf("invalid port\n");
      return 2;
    }
    bool countOk = true;
    std::uint32_t maxClients = 1;
    if (argc == 5) {
      maxClients = parseCountAllowZero(argv[4], countOk);
    }
    if (!countOk) {
      std::printf("invalid max_clients\n");
      return 2;
    }
    bool ok = runSeed(argv[2], port, maxClients);
    std::printf(ok ? "seed done\n" : "seed failed\n");
    return ok ? 0 : 1;
  }

  if (mode == "download" && argc == 5) {
    std::uint16_t port = parsePort(argv[3], portOk);
    if (!portOk) {
      std::printf("invalid port\n");
      return 2;
    }
    bool ok = runDownload(argv[2], port, argv[4]);
    std::printf(ok ? "download done\n" : "download failed\n");
    return ok ? 0 : 1;
  }

  std::printf("usage:\n");
  std::printf("  kursach.exe\n");
  std::printf("  kursach.exe seed <file_path> <port> [max_clients|0]\n");
  std::printf("  kursach.exe download <host_ipv4> <port> <output_path|->\n");
  return 2;
}

}

int main(int argc, char** argv) {
  try {
    return runCli(argc, argv);
  } catch (const std::exception&) {
    std::printf("runtime error\n");
    return 1;
  }
}

