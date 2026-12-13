#include "src/runtime/game_saves.h"
#include <cassert>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using Status = GameSaves::Status;

int main() {
  const auto dir = fs::temp_directory_path() /
      ("amiryx-saves-" + std::to_string(std::random_device{}()));
  if (!fs::create_directory(dir)) return 1;
  {
    GameSaves game(fs::canonical(dir).u8string(), "example.game");
    assert(game.load(0).status == Status::Unavailable);
    assert(game.save(-1, "bad") == Status::InvalidSlot);
    assert(game.load(16).status == Status::InvalidSlot);
    assert(game.save(0, "") == Status::Ok);
    assert(game.load(0).status == Status::Ok && game.load(0).data.empty());
    const auto folder = fs::directory_iterator(dir / "Amiryx/saves")->path();
    const std::string bytes("a\0b", 3);
    assert(game.save(0, bytes) == Status::Ok);
    assert(game.load(0).data == bytes);
    // Simulate cancellation at promotion, after staging the next revision.
    AssetWriteGuard().store([](const std::string& path) {
      static int attempts = 0;
      if (fs::path(path).filename() == "slot-0.sav" && ++attempts == 2)
        throw std::runtime_error("Cancelled");
    });
    const auto cancelled = game.save(0, "cancelled");
    AssetWriteGuard().store(nullptr);
    assert(cancelled == Status::Unavailable);
    assert(game.load(0).data == bytes);
    assert(TemporaryAssetOperations().empty());
    GameSaves other(fs::canonical(dir).u8string(), "another.game");
    assert(other.load(0).status == Status::Unavailable);
    const std::string large(GameSaves::MaxBytes, 'x');
    assert(game.save(15, large) == Status::Ok);
    assert(game.save(15, large + "!") == Status::TooLarge);
    assert(game.load(15).data == large);

    auto fixture = [&](int slot, const std::string& data) {
      std::ofstream out(folder / ("slot-" + std::to_string(slot) + ".sav"), std::ios::binary);
      out.write(data.data(), data.size());
      out.close();
      assert(out);
    };
    fixture(1, std::string("ASAV\x01\x03\0\0\0old", 12));
    assert(game.load(1).version == 1 && game.load(1).data == "old");
    assert(game.save(1, "new") == Status::Ok);
    assert(game.load(1).version == 2 && game.load(1).data == "new");
    fixture(1, "ASAV\x03");
    assert(game.load(1).status == Status::UnsupportedVersion);
    assert(game.save(1, "ignored") == Status::UnsupportedVersion);
    assert(game.load(1).version == 3);
    fixture(1, "short");
    assert(game.load(1).status == Status::Recovered && game.load(1).data == "old");
    assert(game.save(1, "restored") == Status::Ok);
    assert(game.load(1).data == "restored");
    assert(game.save(3, "primary") == Status::Ok);
    const auto future = folder / "slot-3.sav.bak";
    std::ofstream(future, std::ios::binary) << "ASAV\x03";
    assert(game.save(3, "ignored") == Status::UnsupportedVersion);
    assert(game.load(3).data == "primary" && fs::file_size(future) == 5);
    fixture(2, "short");
    assert(game.load(2).status == Status::Corrupt);
    assert(game.save(2, "ignored") == Status::Corrupt);
    assert(fs::file_size(folder / "slot-2.sav") == 5);
  }
  fs::remove_all(dir);
}
