"""Linux only: use a LUNORYX_TESTING binary for bounded offscreen player runs."""
import fcntl
import hashlib
import json
import os
from pathlib import Path
import secrets
import subprocess
import sys
import tempfile

engine = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="Amiryx saves ") as temp:
    root = Path(temp)
    private = root / "Private"
    private.mkdir(mode=0o700)
    key = root / "fixture.key"
    env = dict(os.environ, LUNORYX_PACKAGE_KEY_FILE=str(key),
               SDL_VIDEODRIVER="offscreen", LIBGL_ALWAYS_SOFTWARE="1",
               TEST_TIMEOUT="1", LUNORYX_AUDIO_NULL="1")
    env.pop("AMIRYX_SAVE_ROOT", None)

    def run(*args, player=False, ok=True):
        settings = env.copy()
        if player:
            settings["AMIRYX_SAVE_ROOT"] = str(private)
        proc = subprocess.run(args, cwd=root, env=settings, timeout=30,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        assert proc.returncode == (0 if ok else 1), (proc.returncode, proc.stderr[-500:])

    subprocess.run([engine, "--generate-package-key", key], check=True, timeout=30)
    project = root / "example.lunoryx"
    run(engine, "--create-example", project)
    doc = json.loads(project.read_text())
    doc["scripts"][0]["code"] = r"""
local previous=amiryx.load_slot(3)
local next_value=previous and previous.."!" or "one\0"
amiryx.save_slot(3,next_value)
"""
    # Project metadata alone must never opt in.
    game_id = secrets.token_hex(32)
    doc["game"]["save_id"] = game_id
    project.write_text(json.dumps(doc))
    original = project.read_bytes()
    game = root / "game"
    game.write_bytes(b"keep")
    run(engine, "--build-game", project, game, "--save-id", "../game", ok=False)
    assert game.read_bytes() == b"keep"
    run(engine, "--build-game", project, game)
    run(game, player=True)
    assert not list(private.iterdir())
    run(engine, "--build-game", project, game, "--save-id", game_id)
    run(game)
    assert not list(private.iterdir())
    # Another process owns the directory lock. No game files may be created.
    fd = os.open(private, os.O_DIRECTORY | os.O_RDONLY)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        run(game, player=True)
        assert not list(private.iterdir())
    finally:
        os.close(fd)
    print("PASS: missing packaged ID, missing root and competing process leave storage empty")

    def check(owner, data, suffix=""):
        folder = private / "Amiryx" / "saves" / hashlib.sha256(owner.encode()).hexdigest()
        raw = (folder / ("slot-3.sav" + suffix)).read_bytes()
        assert raw == (b"ASAV\x02" + len(data).to_bytes(4, "little") + data
                       + hashlib.sha256(data).hexdigest().encode())

    run(game, player=True)
    check(game_id, b"one\0")
    moved = root / "Moved game" / "Renamed"
    moved.parent.mkdir()
    game.rename(moved)
    run(moved, player=True)
    check(game_id, b"one\0!")
    check(game_id, b"one\0", ".bak")
    run(engine, "--build-game", project, game, "--save-id", game_id)
    run(game, player=True)
    check(game_id, b"one\0!!")
    other_id = secrets.token_hex(32)
    run(engine, "--build-game", project, game, "--save-id", other_id)
    run(game, player=True)
    check(other_id, b"one\0")
    check(game_id, b"one\0!!")
    assert project.read_bytes() == original
    print("PASS: packaged Lua binary saves, rename, relocation, backup, rebuild, isolated second ID")
