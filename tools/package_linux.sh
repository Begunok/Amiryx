#!/usr/bin/env bash
# Build the Ubuntu desktop package from the release (not testing) executable.
set -euo pipefail
export LC_ALL=C
repo=$(cd -- "$(dirname -- "$0")/.." && pwd)
binary=$(realpath -- "${1:?usage: package_linux.sh <engine> <output-directory>}")
mkdir -p -- "${2:?usage: package_linux.sh <engine> <output-directory>}"
out=$(realpath -- "$2")
. /etc/os-release
[[ $ID == ubuntu && $VERSION_ID == 24.04 && $(dpkg --print-architecture) == amd64 ]] ||
  { echo 'Build on Ubuntu 24.04 amd64 to keep dependency versions consistent.' >&2; exit 1; }
file -b "$binary" | grep -Eq '^ELF 64-bit .*x86-64' || { echo 'Expected an amd64 ELF editor.' >&2; exit 1; }
version=$(sed -nE 's/^#define LUNORYX_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"$/\1/p' "$repo/engine_version.h")
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
revision=${AMIRYX_SOURCE_REVISION:-$(git -C "$repo" rev-parse --verify HEAD)}
[[ $revision =~ ^[0-9a-f]{40}$ ]]
version="$version~preview+git.${revision:0:12}"
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
cd "$scratch"
mkdir -p debian
cat >debian/control <<'EOF'
Source: amiryx-studio
Section: graphics
Priority: optional
Maintainer: Amiryx Studio contributors <kittkanev@users.noreply.github.com>

Package: amiryx-studio
Architecture: amd64
Description: Amiryx Studio
EOF
deps=$(dpkg-shlibdeps -O -e"$binary")
[[ $deps == shlibs:Depends=?* && $deps != *$'\n'* ]]
deps=${deps#shlibs:Depends=}
root=$scratch/pkg
install -Dm755 "$binary" "$root/usr/bin/amiryx-studio"
install -Dm644 "$repo/assets/amiryx-logo.png" "$root/usr/share/icons/hicolor/512x512/apps/amiryx-studio.png"
install -Dm644 "$repo/LICENSE" "$root/usr/share/doc/amiryx-studio/copyright"
install -Dm644 "$repo/NOTICE" "$root/usr/share/doc/amiryx-studio/NOTICE"
cp -R "$repo/docs/licenses" "$root/usr/share/doc/amiryx-studio/"
install -Dm644 "$repo/extensions/text-editor/LICENSE" "$root/usr/share/doc/amiryx-studio/licenses/ImGuiColorTextEdit.txt"
printf 'Corresponding source: https://github.com/Begunok/Amiryx/tree/%s\n' \
  "$revision" >"$root/usr/share/doc/amiryx-studio/source.txt"
install -d "$root/DEBIAN" "$root/usr/share/applications"
cat >"$root/usr/share/applications/amiryx-studio.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Amiryx Studio
Comment=Create 3D scenes, models and games
Exec=amiryx-studio
Icon=amiryx-studio
Terminal=false
Categories=Graphics;3DGraphics;
EOF
cat >"$root/DEBIAN/control" <<EOF
Package: amiryx-studio
Version: $version
Section: graphics
Priority: optional
Architecture: amd64
Maintainer: Amiryx Studio contributors <kittkanev@users.noreply.github.com>
Depends: $deps
Recommends: libgl1-mesa-dri
Homepage: https://github.com/Begunok/Amiryx
Description: 3D editor and game development studio
 Amiryx Studio combines modeling, animation, Lua scripting and game export.
EOF
desktop-file-validate "$root/usr/share/applications/amiryx-studio.desktop"
archive="Amiryx-Ubuntu-24.04-amd64.deb"
dpkg-deb -Zxz --root-owner-group --build "$root" "$scratch/$archive"
install -m644 "$scratch/$archive" "$out/$archive"
(cd "$out" && sha256sum "$archive" >"$archive.sha256")
