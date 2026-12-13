#pragma once
#include "src/io/asset_io.h"
#include "src/io/sha256.h"
#include <memory>

// Native host owns the existing private local directory and stable game ID.
// Neither is a script argument. Only slot numbers and opaque bytes cross that API.
// The host must serialize writers per game across processes.
class GameSaves {
public:
  enum class Status { Ok, Recovered, InvalidSlot, TooLarge, Unavailable,
                      Corrupt, UnsupportedVersion };
  struct Result {
    Status status;
    std::string data;
    unsigned version;
  };
  enum : unsigned { SlotCount = 16, MaxBytes = 1024 * 1024 };

  GameSaves(const std::string& localDirectory, const std::string& gameId) {
    CheckLocalAssetPath(localDirectory);
    if (!AbsolutePath(localDirectory) || gameId.empty() || gameId.size() > 128 ||
        HasEmbeddedNullOrControl(gameId))
      throw std::invalid_argument("Invalid save host configuration");
    root = PinAssetRoot(AbsoluteAssetPath(localDirectory));
    const auto relative = "Amiryx/saves/" + digest(gameId);
    prefix = root->Path + (root->Path.back() == '/' ? "" : "/") + relative + "/";
    CheckAssetWriteTarget(prefix);
    CreateAssetDirectories(root->Path, relative);
  }

  Result load(int slot) const {
    if (!valid(slot)) return {Status::InvalidSlot, {}, 0};
    std::lock_guard<std::recursive_mutex> lock(AssetPolicyMutex());
    try {
      const auto name = path(slot);
      auto current = read(name);
      if (current.status == Status::Corrupt || current.status == Status::Unavailable) {
        auto previous = read(name + ".bak");
        if (previous.status == Status::Ok) {
          previous.status = Status::Recovered;
          return previous;
        }
      }
      return current;
    } catch (const std::runtime_error&) {
      return {Status::Unavailable, {}, 0};
    }
  }

  Status save(int slot, const std::string& data) const {
    if (!valid(slot)) return Status::InvalidSlot;
    if (data.size() > MaxBytes) return Status::TooLarge;
    std::lock_guard<std::recursive_mutex> lock(AssetPolicyMutex());
    try {
      const auto name = path(slot);
      auto current = read(name);
      const auto next = encode(data);
      // An unsuccessful open is not proof of absence. Never replace in this case.
      if (current.status == Status::Unavailable) {
        WriteNewAssetFileAtomic(name, next.data(), next.size());
        return Status::Ok;
      }
      if (current.status == Status::UnsupportedVersion) return current.status;
      if (current.status == Status::Ok) {
        // An older player must not replace a newer-format backup. As for
        // the primary slot, an unreadable file is not proof of absence.
        const auto oldBackup = read(name + ".bak").status;
        if (oldBackup == Status::UnsupportedVersion) return oldBackup;
        const auto backup = encode(current.data);
        if (oldBackup == Status::Unavailable)
          WriteNewAssetFileAtomic(name + ".bak", backup.data(), backup.size());
        else
          WriteAssetFileAtomic(name + ".bak", backup.data(), backup.size());
      } else if (read(name + ".bak").status != Status::Ok) {
        return Status::Corrupt; // preserve the sole damaged copy
      }
      WriteAssetFileAtomic(name, next.data(), next.size());
      return Status::Ok;
    } catch (const std::runtime_error&) {
      return Status::Unavailable;
    }
  }

private:
  std::shared_ptr<AssetDirectoryAnchor> root;
  std::string prefix;

  static bool valid(int slot) { return slot >= 0 && unsigned(slot) < SlotCount; }
  std::string path(int slot) const {
    const auto name = prefix + "slot-" + std::to_string(slot) + ".sav";
    RegisterConfinedAssetPath(name, root->Path);
    RegisterConfinedAssetPath(name + ".bak", root->Path);
    return name;
  }
  static std::string digest(const std::string& data) {
    Sha256 hash;
    hash.Add(data.data(), data.size());
    return hash.Finish();
  }
  // Format: ASAV, one version byte, little-endian uint32 length, payload.
  // v2 appends 64 lowercase SHA256 hex bytes (integrity, not authentication).
  // v1 is read without a trailer and upgraded only on the next explicit save.
  static std::string encode(const std::string& data) {
    std::string out = "ASAV\x02";
    for (unsigned shift = 0; shift < 32; shift += 8)
      out += static_cast<char>((data.size() >> shift) & 255);
    out += data;
    out += digest(data);
    return out;
  }

  static Result read(const std::string& name) {
    bool handled = false;
    std::unique_ptr<FILE, int (*)(FILE*)> file(
        SecureOpenIfConfined(name, "rb", handled), &std::fclose);
    if (!handled || !file) return {Status::Unavailable, {}, 0};
    const auto failure = [&]() -> Result {
      return {std::ferror(file.get()) ? Status::Unavailable : Status::Corrupt, {}, 0};
    };
    unsigned char header[9];
    if (std::fread(header, 1, 5, file.get()) != 5 || std::memcmp(header, "ASAV", 4))
      return failure();
    const unsigned version = header[4];
    if (version != 1 && version != 2)
      return {Status::UnsupportedVersion, {}, version};
    if (std::fread(header + 5, 1, 4, file.get()) != 4) return failure();
    uint32_t length = 0;
    for (unsigned i = 0; i < 4; ++i)
      length |= uint32_t(header[5 + i]) << (8 * i);
    if (length > MaxBytes) return failure();
    std::string data(length, '\0');
    if (length && std::fread(&data[0], 1, length, file.get()) != length)
      return failure();
    if (version == 2) {
      std::string checksum(64, '\0');
      if (std::fread(&checksum[0], 1, 64, file.get()) != 64 || checksum != digest(data))
        return failure();
    }
    if (std::fgetc(file.get()) != EOF || std::ferror(file.get())) return failure();
    return {Status::Ok, std::move(data), version};
  }
};
