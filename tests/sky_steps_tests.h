#pragma once
#include "sky_steps_launch.h"
#include "template_switch_tests.h"
static void TestSkySteps([[maybe_unused]] const TestPackageKey& fixture) {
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
  const auto saved = nlohmann::json::parse(ReadAssetFile(g_OpenedProject));
  assert(saved.contains("project"));
  assert(saved.at("scripts").at(0).at("file") == "scripts/Main.amiryx");
#ifndef __APPLE__
  const auto output = (dir / "Steps.exe").u8string();
  // The instrumented test runner can exceed the runtime size budget.
  // Manifest-only checks do not execute the opaque prefix.
  bool launch = false;
  std::string runtime = (dir / "runtime.bin").u8string();
#if defined(__linux__) || defined(_WIN32)
  launch = TestEnvironment("LUNORYX_SKY_STEPS_RENDER") != nullptr;
  if (launch) {
#ifdef _WIN32
    runtime = fs::absolute("engine-testing.exe").u8string();
#else
    runtime = fs::absolute("engine-testing").string();
#endif
  }
#endif
  if (!launch) WriteAssetFile(runtime, "template", 8);
  const auto logStart = g_ConsoleOutput.size();
  if (!BuildStudioGame(output, runtime)) {
    const auto offset = g_ConsoleOutput.size() > logStart ? logStart : 0;
    throw std::runtime_error("Sky Steps packaging failed with " + runtime + ": " +
                             g_ConsoleOutput.substr(offset));
  }
  std::map<std::string,std::vector<unsigned char>> assets;
  assert(GamePackage::Read(output, assets));
  assert(assets.size() == 1);
  const auto bundled = nlohmann::json::parse(assets.at("/__lunoryx_bundle__/project.lunoryx"));
  assert(!bundled.contains("project"));
  const auto& entry = bundled.at("scripts").at(0);
  assert(!entry.contains("file") && entry.at("code") == g_Studio.Scripts[0].Code);
#endif
  CheckGemTrailFromTutorial(dir);
  ShutdownLuaState();
  // Release directory handles before removing the Windows fixture, as in V13.
  {
    std::lock_guard<std::recursive_mutex> lock(AssetPolicyMutex());
    ConfinedAssetPolicies().clear();
    AssetRootAnchors().clear();
  }
#if defined(__linux__) || defined(_WIN32)
  if (launch) {
    fs::remove_all(project);
    LaunchSkySteps(dir, output, fixture);
  }
#endif
  fs::remove_all(dir);
}
