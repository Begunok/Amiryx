"""Build the two pinned SDL releases privately on a native Intel Mac runner."""
import ctypes
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time

# Match Homebrew/core 6a9d8017425c08c32e43db26dbd7a8e65e8fbe1c Formula/s/{sdl3,sdl2-compat}.rb.
# Use upstream release assets, NOT automatically generated GitHub source snapshots.
RELEASES = (
    ("https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz",
     "60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427"),
    ("https://github.com/libsdl-org/sdl2-compat/releases/download/release-2.32.74/sdl2-compat-2.32.74.tar.gz",
     "ec68abde77e2e459c8abc4f9587b8976b5d2a657b2bfda2fb3a079b0f8924588"),
)


def unpack(archive, expected, root):
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    if digest != expected:
        raise ValueError(f"SHA256 mismatch for {archive.name}: {digest}")
    print(f"Verified {digest}  {archive.name}", flush=True)
    with tarfile.open(archive, "r:gz") as source:
        source.extractall(root, filter="data")
    return root / archive.name.removesuffix(".tar.gz")


def source_key(metadata):
    # Only the two source archives are cached. No headers, build trees, compiled
    # libraries, Homebrew paths or credentials are restored between jobs.
    data = dict(environment=metadata, releases=RELEASES,
                recipe=hashlib.sha256(Path(__file__).read_bytes()).hexdigest())
    encoded = json.dumps(data, sort_keys=True, separators=(",", ":")).encode()
    return "amiryx-mac-intel-sdl-src-v1-" + hashlib.sha256(encoded).hexdigest()


def environment():
    def output(*cmd):
        return subprocess.check_output(cmd, text=True).strip()
    return dict(image=os.environ.get("ImageVersion", ""), arch=platform.machine(),
                os=output("sw_vers", "-buildVersion"), xcode=output("xcodebuild", "-version"),
                sdk=output("xcrun", "--sdk", "macosx", "--show-sdk-version"),
                clang=output("xcrun", "clang", "--version"), cmake=output("cmake", "--version"),
                pkgconf=output("pkg-config", "--version"), target="15.0")


def fetch(root, cache):
    if cache.is_symlink():
        raise ValueError("Refusing a symlinked source directory")
    cache.mkdir(mode=0o700, exist_ok=True)
    sources = []
    for url, expected in RELEASES:
        archive = cache / url.rsplit("/", 1)[1]
        if archive.is_symlink() or (archive.exists() and not archive.is_file()):
            raise ValueError("Invalid source cache entry")
        cached = archive.is_file()
        print(f"SDL source {'hit' if cached else 'miss'}: {archive.name}", flush=True)
        if not cached:
            subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                            "--proto", "=https", "--proto-redir", "=https", "--retry", "3",
                            "--connect-timeout", "20", "--max-time", "180", url,
                            "--output", archive], check=True)
        sources.append(unpack(archive, expected, root))
    return sources


def build(cmake, sources, prefix, platform_args):
    shared = ["-G", "Unix Makefiles", "-DCMAKE_BUILD_TYPE=Release",
              f"-DCMAKE_INSTALL_PREFIX={prefix}", "-DCMAKE_INSTALL_LIBDIR=lib"]
    for source, targets, extra in (
        (sources[0], ["SDL3-shared", "SDL3_test"], ["-DSDL_SHARED=ON", "-DSDL_STATIC=OFF"]),
        (sources[1], ["SDL2", "SDL2main", "SDL2_test"], [f"-DSDL3_DIR={prefix}/lib/cmake/SDL3"]),
    ):
        out = source.parent / (source.name + "-build")
        subprocess.run([cmake, "-S", source, "-B", out, *shared, *platform_args, *extra], check=True)
        subprocess.run([cmake, "--build", out, "--parallel", "3", "--target", *targets], check=True)
        subprocess.run([cmake, "--install", out], check=True)


def check_cmake(cmake):
    line = subprocess.check_output([cmake, "--version"], text=True).splitlines()[0]
    print(f"{cmake}: {line}", flush=True)
    version = re.fullmatch(r"cmake version (\d+)\.(\d+)\.(\d+)", line)
    if not version or not (3, 18) <= tuple(map(int, version.groups()[:2])) < (5, 0):
        raise SystemExit("Require the runner's stable CMake >= 3.18 and < 5")


def main():
    if platform.system() != "Darwin" or platform.machine() != "x86_64":
        raise SystemExit("This lane requires a native Intel Mac")
    # Apple's native Intel case can return ENOENT for this Apple Silicon flag.
    translated = ctypes.c_int()
    size = ctypes.c_size_t(ctypes.sizeof(translated))
    sysctl = ctypes.CDLL(None, use_errno=True).sysctlbyname
    sysctl.argtypes = [ctypes.c_char_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_size_t),
                       ctypes.c_void_p, ctypes.c_size_t]
    if sysctl(b"sysctl.proc_translated", ctypes.byref(translated), ctypes.byref(size), None, 0):
        if ctypes.get_errno() != errno.ENOENT:
            raise SystemExit("Cannot verify native Intel execution")
    if translated.value:
        raise SystemExit("Rosetta is not a native Intel runner")
    cmake = shutil.which("cmake")
    if not cmake:
        raise SystemExit("No preinstalled CMake")
    check_cmake(cmake)
    if sys.argv[1:] == ["--key"]:
        key = source_key(environment())
        print(f"Intel SDL source key: {key}", flush=True)
        with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as outputs:
            print(f"key={key}", file=outputs)
        return
    started = time.monotonic()
    root = Path(os.environ["RUNNER_TEMP"]).resolve(strict=True)
    prefix = root / "amiryx-sdl"
    if re.search(r"\s", str(prefix)):
        raise SystemExit("Makefile.mac requires a path without whitespace")
    prefix.mkdir(mode=0o700)
    with tempfile.TemporaryDirectory(dir=root) as work:
        sources = fetch(Path(work), root / "amiryx-sdl-sources")
        print(f"Verified SDL sources in {time.monotonic()-started:.2f}s", flush=True)
        build(cmake, sources, prefix, ["-DCMAKE_OSX_ARCHITECTURES=x86_64",
                                     "-DCMAKE_OSX_DEPLOYMENT_TARGET=15.0",
                                     f"-DCMAKE_INSTALL_NAME_DIR={prefix}/lib",
                                     "-DCMAKE_SHARED_LINKER_FLAGS=-Wl,-headerpad_max_install_names"])
    from macos_bundle_checks import check_sdl_prefix
    check_sdl_prefix(prefix)
    print(f"Intel SDL ready in {time.monotonic()-started:.2f}s", flush=True)
    with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as env:
        env.write(f"AMIRYX_MAC_SDL_PREFIX={prefix}\nCMAKE={cmake}\n")


if __name__ == "__main__":
    main()
