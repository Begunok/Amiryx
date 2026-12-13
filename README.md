<p align="center">
  <img src="assets/amiryx-logo.png" width="180" alt="Amiryx Studio logo" />
</p>

<h1 align="center">Amiryx Studio</h1>

<p align="center">
  <a href="docs/release-notes-v1.4.0.md"><img src="https://img.shields.io/badge/version-1.4.0%20dev-blue" alt="Development version 1.4.0" /></a>
  <a href="#platforms"><img src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-555" alt="Windows, Linux, macOS" /></a>
  <a href="https://github.com/Begunok/Amiryx/releases"><img src="https://img.shields.io/github/v/release/Begunok/Amiryx?label=release" alt="Latest published release" /></a>
  <a href="https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain"><img src="https://github.com/Begunok/Amiryx/actions/workflows/tests.yml/badge.svg?branch=main" alt="Main branch build and tests" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--only-blue" alt="GPL-3.0-only" /></a>
</p>

<p align="center"><a href="README.md">English</a> · <a href="README.ru.md">Русский</a></p>

Amiryx Studio is an open-source 3D editor and game engine. Build a scene, model props, animate objects, write Lua, and export a standalone game from the same workspace.

**1.4.0 is in development.** The **Releases** page links to the latest *published* build, which may be an older Lunoryx release. For the Amiryx source in `main`, see [build status](https://github.com/Begunok/Amiryx/actions/workflows/tests.yml?query=branch%3Amain), [development notes](docs/release-notes-v1.4.0.md), and the [release checklist](docs/en/MAJOR-UPDATE.md).

<a id="platforms"></a>
## Platforms

<table align="center">
<tr>
<td align="center"><img src="assets/platforms/windows.svg" height="65" alt="Windows" /><br/><strong>Windows x64</strong><br/><a href="https://github.com/Begunok/Amiryx/releases/latest">Downloads</a> · <a href="docs/windows-install.md">Windows preview</a></td>
<td align="center"><img src="assets/platforms/linux.png" height="65" alt="Linux" /><br/><strong>Linux</strong><br/><a href="docs/linux-install.md">Ubuntu install</a> · <a href="#build-linux">Source</a></td>
<td align="center"><img src="assets/platforms/macos.png" height="65" alt="macOS" /><br/><strong>macOS 15+</strong><br/><a href="https://github.com/Begunok/Amiryx/releases/latest">Downloads</a> · <a href="docs/en/INSTALL-MACOS.txt">macOS install</a></td>
</tr>
</table>

## Get started

1. Open **Projects** and create a project in a new local folder, or choose **Sky Steps** to start with a playable example.
2. Open **Tools → Build** to add a mesh. Press **Tab** to edit it; **1 / 2 / 3** selects vertices, edges, or faces.
3. Edit `Main.amiryx` and press **F5** to run it. **F6** enters or stops Play. **Ctrl+S** saves the edit scene.
4. Open **Tools → Game / Build** to export a standalone game. Try it from another folder without the source project.

## What you can build

- **Meshes and props:** inverse and boundary selection, region inset, snapping, proportional move, loop cut, knife, bevel, and vertex colors. The [modeling guide](docs/validation/amiryx-modeling-roadmap.md) lists the supported geometry and limits for each tool.
- **Playable scenes:** object animation, character controls, triggers, audio, HUD widgets, and [the Sky Steps tutorial](docs/sky-steps.md).
- **Scripts and exports:** [Amiryx Scripting](docs/en/SCRIPTING.md) uses Lua 5.4. New scripts use `.amiryx`; existing `.lua` and `.luaryx` names still work. Legacy C# projects require migration without overwriting their sources. GLB exports static assets; the game builder includes scenes, scripts and resources. [Game packaging and keys](docs/en/PACKAGE-AUTH.md).

<a id="build-linux"></a>
## Build on Linux

Install a C++17 compiler, Make, CMake, SDL2 and Lua 5.4 development packages, OpenGL headers, and the Rust toolchain pinned in `rust-toolchain.toml`.

```sh
bash tools/prepare_modeling.sh
make -j2
./engine
```

Run `make test test-integration test-physics test-rust` for core checks. Rendering uses OpenGL 2.1 compatibility; see the [English handbook](docs/en/README.md) or [Russian handbook](docs/ru/README.md) for graphics requirements and controls.

[Report an issue](https://github.com/Begunok/Amiryx/issues) · [Contributing](CONTRIBUTING.md) · [License](LICENSE) · [Artwork credits](assets/platforms/README.md)
