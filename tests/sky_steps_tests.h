#pragma once
static void TestSkySteps() {
  namespace fs = std::filesystem;
  const auto dir = fs::temp_directory_path() / ("sky-steps-" + std::to_string(std::random_device{}()));
  assert(fs::create_directory(dir));
  const auto folder = dir.u8string();
  const auto project = dir / "tutorial";
  assert(CreateProjectFolder("Tutorial", project.u8string(), true));
  assert(!CreateProjectFolder("Duplicate", project.u8string(), true));
  assert(!CreateProjectFolder("Occupied", folder, true));
  assert(OpenProjectFolder(project.u8string()));
  assert(g_Game.Title == "Sky Steps" && g_Game.CameraTarget != 0);
  assert(std::string(g_Studio.Scripts[0].Name) == "Main.amiryx");
  assert(g_Objects.at(4).Name == "Finish");
  assert(luaL_loadstring(g_LuaState, g_Studio.Scripts[0].Code) == LUA_OK);
  assert(lua_pcall(g_LuaState, 0, 0, 0) == LUA_OK);
  assert(luaL_dostring(g_LuaState, "on_update(0.016)") == LUA_OK);
  g_Objects[1].Position[0] = .25f;
  assert(SaveCurrentProject());
  g_Objects[1].Position[0] = 0;
  assert(OpenProjectFolder(project.u8string()));
  assert(g_Objects[1].Position[0] == .25f);
#ifndef __APPLE__
  const auto output = (dir / "Steps.exe").u8string();
  assert(BuildStudioGame(output));
  std::map<std::string,std::vector<unsigned char>> assets;
  assert(GamePackage::Read(output, assets));
  assert(assets.size() == 1);
#endif
  ShutdownLuaState();
  // Release directory handles before removing the Windows fixture, as in V13.
  {
    std::lock_guard<std::recursive_mutex> lock(AssetPolicyMutex());
    ConfinedAssetPolicies().clear();
    AssetRootAnchors().clear();
  }
  fs::remove_all(dir);
}
