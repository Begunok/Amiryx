# Amiryx Studio extensions

- ImGuizmo: CedricGuillemet/ImGuizmo, commit 105e4fde45e4e74aae8973d98750820ef7aca7e2.
  Only ImGuizmo.cpp/h are vendored. They draw/manipulate transforms through the
  existing ImGui viewport and do not replace the renderer, scene model or UI.
- miniaudio and its stb_vorbis decoder: mackron/miniaudio, commit
  877ea4a7c2601c7b0f2a44e83dfac42e6470fea6. The small C wrapper exposes sound
  playback to the original C++ host; there is no new C scene/runtime layer.

Licenses are under docs/licenses and in Studio's API Docs.

ImGuizmo carries a small Amiryx patch: translation handles and hit testing extend to both signs of each axis. The original MIT license and pinned provenance are retained.

## Native integration compatibility

- The modeling adapter uses Manifold for mesh booleans. The Rust package
  `amiryx-kernels` accelerates vertex welding. Its static library still links as
  `lunoryx_kernels`; the C ABI (`lunoryx_*`) and `LunoryxWeldCell` layout are
  unchanged. Use `AMIRYX_KERNEL_BENCHMARK` with Cargo's `bench` feature for
  benchmark declarations. The previous macro remains supported.
- For device-free audio tests, compile the C wrapper with `AMIRYX_TESTING`
  and set `AMIRYX_AUDIO_NULL=1` when running the test. The older
  `LUNORYX_TESTING` and `LUNORYX_AUDIO_NULL` switches still work. Release builds
  ignore both environment variables.
