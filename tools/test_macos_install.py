"""Install a just-built ZIP into an isolated folder on a native macOS runner."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import plistlib
import shutil
import subprocess
import tempfile
import time

from macos_bundle_checks import read_version
from signing_policy import artifact_status


def validate_layout(root, universal, source_sha):
    app = root / 'Amiryx.app'
    contents = app / 'Contents'
    binary = contents / 'MacOS/Amiryx'
    info = plistlib.loads((contents / 'Info.plist').read_bytes())
    version = read_version(Path('engine_version.h').read_text())
    if (info.get('CFBundleExecutable') != binary.name or
            info.get('CFBundleShortVersionString') != version or
            info.get('LSMinimumSystemVersion') != '15.0' or not binary.is_file() or
            not os.access(binary, os.X_OK)):
        raise ValueError('Missing executable or wrong application metadata')
    if not universal:
        return app, False
    report = root / 'BUILD-SIGNING.json'
    for name in ('INSTALL-EN.txt', 'INSTALL-RU.txt', 'SBOM.cdx.json', report.name):
        if not (root / name).is_file():
            raise ValueError('Missing distribution file: ' + name)
    inventory = {p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                 for p in root.rglob('*') if p.is_file() and p != root / 'SHA256SUMS.txt'}
    lines = (root / 'SHA256SUMS.txt').read_text().splitlines()
    expected = [digest + '  ' + name for name, digest in inventory.items()]
    if sorted(lines) != sorted(expected):
        raise ValueError('Archive differs from SHA256SUMS.txt')
    return app, artifact_status('macos', report, source_sha)['publisher_verified']


def clean_runtime_environment():
    # An installed editor must not need developer search paths or private SDL.
    env = {key: os.environ[key] for key in ("HOME", "TMPDIR", "LANG", "LC_ALL", "USER")
           if key in os.environ}
    env["PATH"] = "/usr/bin:/bin:/usr/sbin:/sbin"
    return env


def run(*args, **kwargs):
    subprocess.run(args, check=True, timeout=90, **kwargs)


def launch_example(installed, sample, timeout=30):
    if sample.exists():
        raise ValueError('Launch proof path already exists')
    # A short CLI invocation can exit before open -W attaches its process
    # watcher. Wait for the app's output instead, not for that watcher.
    run('/usr/bin/open', '-n', '-a', installed, '--args', '--create-example', sample)
    deadline = time.monotonic() + timeout
    while True:
        try:
            doc = json.loads(sample.read_text(encoding='utf-8'))
        except FileNotFoundError as error:
            if time.monotonic() >= deadline:
                raise TimeoutError('Installed app did not write the example') from error
            time.sleep(0.1)
            continue
        if (not isinstance(doc, dict) or doc.get('schema') != 4 or
                doc.get('format_version') != 4 or
                not isinstance(doc.get('game'), dict) or doc['game'].get('title') != 'Gem Trail' or
                not isinstance(doc.get('objects'), list) or not any(
                    isinstance(o, dict) and o.get('name') == 'Player' for o in doc['objects']) or
                not isinstance(doc.get('scripts'), list) or not any(
                    isinstance(s, dict) and s.get('name') == 'Collect.lua' and s.get('code') for s in doc['scripts'])):
            raise ValueError('Installed app did not create the expected example')
        return


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('architecture', choices=('arm64', 'x86_64', 'universal'))
    args = parser.parse_args()
    if platform.system() != 'Darwin':
        parser.error('This test requires a native macOS runner')
    universal = args.architecture == 'universal'
    if not universal and platform.machine() != args.architecture:
        parser.error('Runner does not match the requested architecture')
    arches = ['arm64', 'x86_64'] if universal else [args.architecture]
    with tempfile.TemporaryDirectory(prefix='Amiryx install ') as tmp:
        base = Path(tmp).resolve()
        staging = base / 'Downloads'
        run('/usr/bin/ditto', '-x', '-k', args.archive.resolve(), staging)
        root = staging / 'universal' if universal else staging
        app, verified = validate_layout(root, universal, os.environ['GITHUB_SHA'])
        installed = base / 'Applications' / app.name
        installed.parent.mkdir()
        run('/usr/bin/ditto', app, installed)
        shutil.rmtree(staging)
        binary = installed / 'Contents/MacOS/Amiryx'
        libs = list((installed / 'Contents/Frameworks').glob('*.dylib'))
        if not libs:
            raise ValueError('No bundled libraries')
        for path in [binary, *libs]:
            run('/usr/bin/lipo', path, '-verify_arch', *arches)
        run('/usr/bin/codesign', '--verify', '--deep', '--strict', installed)
        if verified:
            run('/usr/bin/xcrun', 'stapler', 'validate', installed)
            run('/usr/sbin/spctl', '--assess', '--type', 'execute', installed)
        # Launch Services resolves the installed bundle by path. A fresh
        # example proves the app actually ran, not just that open returned.
        sample = base / 'Launch proof.lunoryx'
        launch_example(installed, sample)
        run(binary, '--mcp', stdin=subprocess.DEVNULL, env=clean_runtime_environment())
        print('PASS: installed editor starts without Homebrew PATH or DYLD overrides')
        print(f'PASS: extracted, relocated, signature checked and launched via open on {platform.machine()}; '
              f'slices={",".join(arches)}, publisher_verified={verified}')


if __name__ == '__main__':
    main()
