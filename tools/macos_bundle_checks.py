"""Validate Mach-O dependency paths before signing a relocatable app."""
import re
import subprocess
from pathlib import Path


def read_version(text):
    match = re.search(r'^\s*#\s*define\s+LUNORYX_VERSION\s+"(\d+\.\d+\.\d+)"\s*$', text, re.M)
    if not match:
        raise ValueError('Missing or invalid LUNORYX_VERSION macro')
    return match[1]


def load_paths(commands):
    rpaths, identity, command = [], None, None
    for line in commands.splitlines():
        words = line.split()
        if len(words) == 2 and words[0] == 'cmd':
            command = words[1]
        match = re.match(r'\s*(path|name) (.*?) \(offset \d+\)$', line)
        if match and command == 'LC_RPATH' and match[1] == 'path':
            rpaths.append(match[2])
        if match and command == 'LC_ID_DYLIB' and match[1] == 'name':
            identity = match[2]
    return rpaths, identity


def is_system(path):
    path = str(Path(path))
    return path.startswith(('/usr/lib/', '/System/Library/'))


def validate_dependencies(native, app, libraries, commands, executable_commands='', executable_path=None):
    native, app = Path(native).resolve(), Path(app).resolve()
    executable = Path(executable_path).resolve() if executable_path else app / 'Contents/MacOS/Amiryx'
    rpaths, identity = load_paths(commands)
    main_rpaths, _ = load_paths(executable_commands)

    def expand(value, loader):
        for token, base in [('@loader_path', loader), ('@executable_path', executable.parent)]:
            if value == token or value.startswith(token + '/'):
                return (base / value[len(token):].lstrip('/')).resolve()
        if value.startswith('/'):
            return Path(value).resolve()
        raise ValueError(f'Unresolved Mach-O path: {value} in {native}')

    def allowed(path):
        return is_system(path) or path.is_relative_to(app)

    search = []
    for value, loader in [(p, native.parent) for p in rpaths] + [(p, executable.parent) for p in main_rpaths]:
        path = expand(value, loader)
        if not allowed(path) or (value.startswith('/') and not is_system(path)):
            raise ValueError(f'External Mach-O rpath: {value} in {native}')
        search.append(path)
    dependencies = [line.strip().split(' (', 1)[0] for line in libraries.splitlines()[1:] if line.strip()]
    # otool includes a dylib's own LC_ID_DYLIB first; it is not a loaded dependency.
    if dependencies and dependencies[0] == identity:
        dependencies.pop(0)
    for value in dependencies:
        if value.startswith('@rpath/'):
            candidates = [(base / value[len('@rpath/'):]).resolve() for base in search]
            # dyld tries candidates in order. A later in-bundle file must not
            # authorize an earlier candidate that escapes through '..'/symlinks.
            if any(not allowed(p) for p in candidates):
                raise ValueError(f'External expanded dependency: {value} in {native}')
            if not any(allowed(p) and (is_system(p) or p.is_file()) for p in candidates):
                raise ValueError(f'Unresolved bundled dependency: {value} in {native}')
        else:
            path = expand(value, native.parent)
            if (not allowed(path) or (value.startswith('/') and not is_system(path)) or
                    (not is_system(path) and not path.is_file())):
                raise ValueError(f'External or missing Mach-O dependency: {value} in {native}')


def is_macho(path):
    with Path(path).open('rb') as file:
        return file.read(4) in {bytes.fromhex(m) for m in
                               ('feedface', 'cefaedfe', 'feedfacf', 'cffaedfe',
                                'cafebabe', 'bebafeca', 'cafebabf', 'bfbafeca')}


# Canonical linked names, compatibility and current versions from SDL's
# release CMake files. The app copies the SDL3 symlink target under the
# unversioned filename dlopen() tries beside the SDL2 compatibility library.
SDL2_DYLIB = 'libSDL2-2.0.0.dylib'
SDL3_DYLIB = 'libSDL3.0.dylib'
SDL2_VERSIONS = ('3201.0.0', '3201.74.0')
SDL3_VERSIONS = ('401.0.0', '401.22.0')


def dylib_info(commands):
    for load in re.split(r'^Load command \d+\s*$', commands, flags=re.M):
        _, identity = load_paths(load)
        if identity:
            versions = dict(re.findall(r'^\s*(compatibility|current) version ([\d.]+)\s*$', load, re.M))
            if 'current' in versions and 'compatibility' in versions:
                return identity, versions['compatibility'], versions['current']
    raise ValueError('Missing dylib ID or versions')


def inspect_dylib(path, arch):
    archs = subprocess.check_output(['lipo', '-archs', path], text=True).split()
    if archs != [arch]:
        raise ValueError(f'Expected a thin {arch} library, got {archs}: {path}')
    return dylib_info(subprocess.check_output(['otool', '-l', path], text=True))


def check_sdl_prefix(prefix):
    lib = prefix / 'lib'
    for alias, name, versions in [('libSDL2.dylib', SDL2_DYLIB, SDL2_VERSIONS),
                                  ('libSDL3.dylib', SDL3_DYLIB, SDL3_VERSIONS)]:
        path = lib / name
        if (lib / alias).resolve(strict=True) != path:
            raise ValueError(f'Unexpected symlink for {alias}')
        actual = inspect_dylib(path, 'x86_64')
        if actual != (str(path), *versions):
            raise ValueError(f'Unexpected private SDL identity or versions: {actual}')
        print(f'Verified x86_64 {actual}')


# Both tested slices must match the set and Mach-O identities from the
# validated release, including the SDL3 opened indirectly by sdl2-compat.
EXPECTED_FRAMEWORKS = {
    SDL2_DYLIB: ("@executable_path/../Frameworks/" + SDL2_DYLIB, *SDL2_VERSIONS),
    "libSDL3.dylib": ("@loader_path/libSDL3.dylib", *SDL3_VERSIONS),
    "liblua.dylib": ("@executable_path/../Frameworks/liblua.dylib", "5.4.0", "5.4.9"),
}


def compare_frameworks(arm, intel):
    for arch, manifest in (("arm64", arm), ("x86_64", intel)):
        if manifest.keys() != EXPECTED_FRAMEWORKS.keys():
            raise ValueError(f"Unexpected {arch} dylib set: {sorted(manifest)}")
        for name, expected in EXPECTED_FRAMEWORKS.items():
            if manifest[name] != expected:
                raise ValueError(f"Unexpected {arch} {name}: {manifest[name]}, expected {expected}")


def check_framework_pair(arm, intel):
    def manifest(app, arch):
        files = list((app / "Contents/Frameworks").iterdir())
        if any(p.is_symlink() or not p.is_file() or p.suffix != ".dylib" for p in files):
            raise ValueError(f"Unexpected {arch} framework layout")
        return {p.name: inspect_dylib(p, arch) for p in files}
    compare_frameworks(manifest(arm, "arm64"), manifest(intel, "x86_64"))
    print("PASS: both thin macOS slices match SDL2, SDL3 and Lua names, IDs and versions")
