#pragma once
#include <string>
#if defined(__linux__) || defined(__APPLE__)
#include "src/runtime/game_saves.h"
#include <chrono>
#include <sys/file.h>
#ifdef __APPLE__
#include <sys/mount.h>
#endif
#endif

namespace PlayerSlots {
inline bool ValidId(const std::string &id) {
  return id.size()==64 && id.find_first_not_of("0123456789abcdef")==std::string::npos &&
         id.find_first_not_of('0')!=std::string::npos;
}

// Only opt in where the native player can pin a private directory and
// hold an exclusive descriptor lock. Other players keep the unavailable
// Lua contract without compiling the backend (including MinGW).
#if defined(__linux__) || defined(__APPLE__)
using Status=GameSaves::Status;
// Lifetime is the authenticated player process, not a Lua state or scene.
// A dedicated descriptor holds the lock independently of the asset cache.
struct Host {
  std::unique_ptr<AssetDirectoryAnchor> lock;
  std::unique_ptr<GameSaves> slots;
  std::chrono::steady_clock::time_point start{};
  unsigned operations=0;
  GameSaves::Result last{Status::Unavailable,{},0};
  bool take() {
    auto now=std::chrono::steady_clock::now();
    if (now-start>=std::chrono::seconds(1)) {start=now;operations=0;}
    if (operations>=8) return false;
    ++operations;
    return true;
  }
};
static std::unique_ptr<Host> active;

inline bool PrivateDirectory(int fd, struct stat& info) {
#ifdef __APPLE__
  // POSIX mode alone does not exclude extended grants, and some macOS
  // volumes present synthetic owners. Limit this slice to local APFS.
  struct statfs volume{};
  if (fstatfs(fd,&volume) || !(volume.f_flags&MNT_LOCAL) ||
      (volume.f_flags&(MNT_RDONLY|MNT_IGNORE_OWNERSHIP)) ||
      std::strcmp(volume.f_fstypename,"apfs")!=0) return false;
  filesec_t security=filesec_init();
  if (!security) return false;
  int hasAcl=1;
  const bool checked=fstatx_np(fd,&info,security)==0 &&
                     filesec_query_property(security,FILESEC_ACL,&hasAcl)==0;
  filesec_free(security);
  if (!checked || hasAcl) return false;
#else
  if (fstat(fd,&info)) return false;
#endif
  return S_ISDIR(info.st_mode) && info.st_uid==geteuid() && (info.st_mode&0777)==0700;
}

inline bool Open(const std::string &root,const std::string &id) {
  if (!g_PlayerMode || active || !ValidId(id) || root.size()<2 || root.front()!='/' ||
      HasEmbeddedNullOrControl(root) || NormalizePath(root)!=root ||
      root=="/__lunoryx_bundle__" || root.find("/__lunoryx_bundle__/")==0) return false;
  try {
    auto host=std::make_unique<Host>();
    host->lock=std::make_unique<AssetDirectoryAnchor>(root);
    const auto fd=host->lock->Descriptor;
    struct stat info{},pinnedInfo{};
    if (!PrivateDirectory(fd,info) || flock(fd,LOCK_EX|LOCK_NB)) return false;
    // GameSaves reuses the anchored root. Do not silently use a stale
    // cached directory if its name was replaced before startup.
    auto pinned=PinAssetRoot(root);
    if (fstat(pinned->Descriptor,&pinnedInfo) || pinnedInfo.st_dev!=info.st_dev ||
        pinnedInfo.st_ino!=info.st_ino) return false;
    host->slots=std::make_unique<GameSaves>(root,id);
    active=std::move(host);
    return true;
  } catch (const std::exception &) { return false; }
}
inline void Start() {
  if (!g_PlayerMode) return;
  const auto id=VirtualAssets().find("/__lunoryx_bundle__/amiryx-save-id");
  const auto *dir=std::getenv("AMIRYX_SAVE_ROOT");
  if (id==VirtualAssets().end() || !dir) return;
  if (id->second.size()!=64 || !Open(dir,std::string(id->second.begin(),id->second.end())))
    AppendConsole("Save slots unavailable: check private root, game ID and exclusive access.\n");
}
inline const char *Code(Status status) {
  switch(status) {
    case Status::Ok:return "ok";
    case Status::Recovered:return "recovered";
    case Status::InvalidSlot:return "invalid_slot";
    case Status::TooLarge:return "too_large";
    case Status::Unavailable:return "unavailable";
    case Status::Corrupt:return "corrupt";
    case Status::UnsupportedVersion:return "unsupported_version";
  }
  return "unavailable";
}
#else
inline void Start() {}
#endif
inline int Failure(lua_State *L,const char *reason) {
  lua_pushnil(L);
  lua_pushstring(L,reason);
  return 2;
}
template<bool Write> int Access(lua_State *L) {
#if !defined(__linux__) && !defined(__APPLE__)
  return Failure(L,"unavailable");
#else
  if (!g_PlayerMode || !active) return Failure(L,"unavailable");
  if (lua_gettop(L)!=(Write?2:1) || !lua_isinteger(L,1)) return Failure(L,"invalid_arguments");
  const auto slot=lua_tointeger(L,1);
  if (slot<0 || slot>=GameSaves::SlotCount) return Failure(L,"invalid_slot");
  if (Write) {
    if (lua_type(L,2)!=LUA_TSTRING) return Failure(L,"invalid_arguments");
    size_t size=0;
    const auto *bytes=lua_tolstring(L,2,&size);
    if (size>GameSaves::MaxBytes) return Failure(L,"too_large");
    if (!active->take()) return Failure(L,"rate_limited");
    const auto status=active->slots->save(int(slot),std::string(bytes,size));
    if (status!=Status::Ok) return Failure(L,Code(status));
    lua_pushboolean(L,1);
    lua_pushliteral(L,"ok");
    return 2;
  }
  if (!active->take()) return Failure(L,"rate_limited");
  // Lua allocations may longjmp: no owning C++ automatic crosses the push.
  active->last=active->slots->load(int(slot));
  const auto &result=active->last;
  if (result.status!=Status::Ok && result.status!=Status::Recovered)
    return Failure(L,Code(result.status));
  lua_pushlstring(L,result.data.data(),result.data.size());
  lua_pushstring(L,Code(result.status));
  lua_pushinteger(L,result.version);
  return 3;
#endif
}
inline void Install(lua_State *L) {
  lua_getglobal(L,"amiryx");
  lua_pushcfunction(L,LuaBinding<Access<true>>);
  lua_setfield(L,-2,"save_slot");
  lua_pushcfunction(L,LuaBinding<Access<false>>);
  lua_setfield(L,-2,"load_slot");
  lua_pop(L,1);
}
} // namespace PlayerSlots
