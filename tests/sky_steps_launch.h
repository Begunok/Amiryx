#pragma once
#ifdef __linux__
// Use only the integration fixture's temporary key. No source project, editor
// preferences, other smoke flags or managed worker are needed by the player.
static void LaunchSkySteps(const std::filesystem::path& dir, const std::string& output,
                           const TestPackageKey& fixture) {
  namespace fs = std::filesystem;
  const auto relocated = dir / "Relocated game";
  assert(fs::create_directory(relocated));
  fs::rename(output, relocated / "SkySteps");
  assert(!fs::exists(dir / "tutorial"));
  const auto key = fs::absolute(fixture.Path).string();
  const auto capture = fs::absolute(relocated / "frame.png").string();
  std::vector<std::string> settings{
      "TEST_TIMEOUT=6", "LUNORYX_AUDIO_NULL=1", "SDL_VIDEODRIVER=offscreen",
      "LIBGL_ALWAYS_SOFTWARE=1", "MESA_SHADER_CACHE_DISABLE=true",
      "HOME=" + fs::absolute(relocated).string(), "LUNORYX_CAPTURE_PATH=" + capture};
  if (const char* libs = std::getenv("LD_LIBRARY_PATH"))
    settings.emplace_back(std::string("LD_LIBRARY_PATH=") + libs);
  std::vector<char*> env;
  for (auto& value : settings) env.push_back(value.data());
  env.push_back(nullptr);

  const pid_t child = fork();
  assert(child >= 0);
  if (child == 0) {
    if (chdir(relocated.c_str()) == 0)
      execle("./SkySteps", "./SkySteps", "--package-key-file", key.c_str(),
             static_cast<char*>(nullptr), env.data());
    _exit(127);
  }
  int status = 0;
  auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(60);
  for (;;) {
    auto result = waitpid(child, &status, WNOHANG);
    if (result == child) break;
    if (result < 0 && errno != EINTR) throw std::runtime_error("Sky Steps wait failed");
    if (std::chrono::steady_clock::now() >= deadline) {
      kill(child, SIGKILL);
      while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
      throw std::runtime_error("Sky Steps player exceeded 60 seconds");
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  const auto bytes = ReadAssetFile(capture, 64 * 1024 * 1024);
  assert(bytes.size() > 8 && !std::memcmp(bytes.data(), "\x89PNG\r\n\x1a\n", 8));
  int w=0, h=0, channels=0;
  auto* pixels = stbi_load_from_memory(bytes.data(), int(bytes.size()), &w, &h, &channels, 3);
  assert(pixels && w >= 320 && h >= 200 && w <= 4096 && h <= 4096);
  size_t changed = 0;
  for (int i=1; i<w*h; ++i)
    if (std::memcmp(pixels, pixels + 3*i, 3)) ++changed;
  stbi_image_free(pixels);
  assert(changed > size_t(w*h)/100);
  std::cout << "PASS: relocated Sky Steps player without source, frame 5 "
            << w << "x" << h << " nonuniform PNG, clean exit\n";
}
#endif
