<p align="center"><img src="assets/amiryx-logo.png" width="112" alt="Amiryx Studio" /></p>
<h1 align="center">Amiryx Studio</h1>
<p align="center"><a href="README.md">English</a> · <a href="README.ru.md">Русский</a></p>

3D scene creation, modeling, animation, scripting and standalone games in one editor.

<table align="center">
<tr>
<td align="center"><a href="https://github.com/kittkanev/Lunoryx/releases/latest"><img src="assets/platforms/windows.svg" height="94" alt="Windows" /></a><br/><strong>Windows x64</strong><br/><a href="https://github.com/kittkanev/Lunoryx/releases/latest">Releases</a></td>
<td align="center"><a href="https://github.com/kittkanev/Lunoryx/releases/latest"><img src="assets/platforms/macos.png" height="94" alt="macOS Finder" /></a><br/><strong>macOS 15+</strong><br/><a href="https://github.com/kittkanev/Lunoryx/releases/latest">Build status and downloads</a></td>
<td align="center"><a href="#build-linux"><img src="assets/platforms/linux.png" height="94" alt="Linux Tux" /></a><br/><strong>Linux</strong><br/><a href="#build-linux">Build from source</a></td>
</tr>
</table>

1.3.1 fixes audio and GPU cleanup, invalid bounds, signed-zero dirty tracking, large-file offsets, Lua sound strings, and manual/macOS packaging validation. [Fix report](docs/validation/v1.3.1-fixes.md).

1.4.0 development: [draft release notes](docs/release-notes-v1.4.0.md), [offline update register](docs/en/MAJOR-UPDATE.md), [external-key package authentication](docs/en/PACKAGE-AUTH.md). Planned P1/P2 features are tracked individually; this is not a claim that the major update is complete.

## Projects and scripts

The project home opens at startup. Choose a name and folder, create a project or reopen a recent one. A folder stores `project.lunoryx`, `scripts/`, `assets/` and recovery snapshots. Save with **Ctrl+S**. Existing version 1/2 project files are supported; the first schema migration keeps a `.pre-1.3.bak` copy.

Use **Explorer → Scripts → Create…** to create a normal script or module in Amiryx Scripting (Lua). Lua modules are loaded with `require("Module1")` from this project's scripts; native/external module loading stays disabled.

Amiryx Scripting is a Lua 5.4 API with stable entity IDs. Existing Lua functions remain supported.

```lua
local cube = luaryx.create("Cube", "cube")
cube:property("score", 10)

```

[Full scripting guide](docs/en/SCRIPTING.md)

## Editor

- Object and mesh editing, transforms, sculpting, modifiers, Boolean operations and xatlas UVs.
- Material and rendered PBR views, HDR, FXAA, sunlight shadows and image textures.
- Object animation, character movement, AABB physics, triggers, audio and GUI designer.
- Undo/redo, recovery snapshots, Lua diagnostics and MCP automation.
- Standalone game packages carry their scene and resources.

Lua has instruction and memory limits. MCP starts with read-only capabilities; `--allow-write` enables mutations and `--allow-lua` additionally enables script execution. Lua execution through MCP requires both switches. See [security guidance](docs/AUDIT-REMEDIATION.md) and [previous audit remediation](docs/AUDIT-REMEDIATION.md).

<a id="build-linux"></a>
## Build on Linux

Install a C++17 compiler, Make, CMake, SDL2 and Lua 5.4 development packages, OpenGL headers, Rust (see `rust-toolchain.toml`).

```sh
bash tools/prepare_modeling.sh
make -j2
./engine
```

Run `make test test-integration test-physics test-rust` for core checks. Native graphics tests need a display or SDL's offscreen OpenGL driver. Further instructions: [English handbook](docs/en/README.md), [Russian handbook](docs/ru/README.md).

## Verification and license

Release evidence records the actual tests, platform builds and remaining limitations. A finite test suite cannot establish that every possible defect or vulnerability is absent. Unsigned builds do not provide OS publisher verification.

Engine code is **GPL-3.0-only**. See [LICENSE](LICENSE), [NOTICE](NOTICE) and [third-party notices](NOTICE). Platform artwork and bundled dependencies retain their own terms.
