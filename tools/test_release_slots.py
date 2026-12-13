"""Run an opt-in game built by the production Linux editor or installed macOS app."""
import fcntl
import hashlib
import json
import os
from pathlib import Path
import secrets
import signal
import subprocess
import sys
import tempfile
import time


def record(payload):
    return (b"ASAV\x02" + len(payload).to_bytes(4, "little") + payload
            + hashlib.sha256(payload).hexdigest().encode())


def play(game, env, private, slot, expected):
    binary = game / "Contents/MacOS/Game" if sys.platform == "darwin" else game
    subprocess.run([binary, "--verify-package"], check=True, env=env, timeout=30)
    # No TEST_TIMEOUT or test runtime. Observe the actual slot and stop only
    # this child, after both the completed write and live lock are observed.
    child = subprocess.Popen([binary], cwd=private.parent, env=env)
    try:
        until = time.monotonic() + 30
        while not slot.is_file() or slot.read_bytes() != record(expected):
            if child.poll() is not None or time.monotonic() >= until:
                raise RuntimeError(f"No expected slot from {game.name} (exit={child.poll()})")
            time.sleep(.05)
        if child.poll() is not None:
            raise RuntimeError("Player exited before the lock check")
        fd = os.open(private, os.O_RDONLY | os.O_DIRECTORY)
        try:
            try:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                pass
            else:
                raise RuntimeError("Player did not keep the private directory locked")
        finally:
            os.close(fd)
    finally:
        if child.poll() is None:
            child.terminate()
            try:
                child.wait(timeout=30)
            except subprocess.TimeoutExpired as error:
                child.kill()
                child.wait(timeout=10)
                raise RuntimeError(f"{game.name} did not stop after SIGTERM") from error
    if child.returncode not in (0, -signal.SIGTERM):
        raise RuntimeError(f"Unexpected player exit: {child.returncode}")


def run(editor):
    with tempfile.TemporaryDirectory(prefix="Amiryx saves ") as temp:
        # macOS temp paths may start under /var, a symlink to /private/var.
        root = Path(temp).resolve()
        private = root / "Private"
        private.mkdir(mode=0o700)
        key = root / "fixture.key"
        env = os.environ.copy()
        for name in ("TEST_TIMEOUT", "AMIRYX_SAVE_ROOT", "LUNORYX_PACKAGE_KEY_FILE"):
            env.pop(name, None)
        if sys.platform.startswith("linux"):
            env.update(SDL_VIDEODRIVER="offscreen", LIBGL_ALWAYS_SOFTWARE="1")
        subprocess.run([editor, "--generate-package-key", key], check=True, env=env, timeout=30)
        env["LUNORYX_PACKAGE_KEY_FILE"] = str(key)
        project = root / "example.lunoryx"
        subprocess.run([editor, "--create-example", project], check=True, env=env, timeout=30)
        doc = json.loads(project.read_text(encoding="utf-8"))
        # This test checks persistence, not full-screen rendering. Keep the
        # production player window small so slow macOS CI can process SIGTERM.
        doc["game"].update(window_mode=0, width=320, height=240)
        doc["scripts"][0]["code"] = r"""
local bytes, why = amiryx.load_slot(3)
assert(bytes or why == 'unavailable')
assert(amiryx.save_slot(3, bytes and bytes .. '!' or 'one\0'))
"""
        project.write_text(json.dumps(doc), encoding="utf-8")
        game_id = secrets.token_hex(32)
        suffix = ".app" if sys.platform == "darwin" else ""
        game = root / ("Original" + suffix)
        rebuilt = root / ("Updated" + suffix)
        for out in (game, rebuilt):
            subprocess.run([editor, "--build-game", project, out, "--save-id", game_id],
                           check=True, env=env, timeout=90)
        project.unlink()
        env["AMIRYX_SAVE_ROOT"] = str(private)
        folder = private / "Amiryx" / "saves" / hashlib.sha256(game_id.encode()).hexdigest()
        slot, backup = folder / "slot-3.sav", folder / "slot-3.sav.bak"
        play(game, env, private, slot, b"one\0")
        moved = root / "Moved game" / ("Renamed" + suffix)
        moved.parent.mkdir()
        game.rename(moved)
        play(moved, env, private, slot, b"one\0!")
        assert backup.read_bytes() == record(b"one\0")
        play(rebuilt, env, private, slot, b"one\0!!")
        assert backup.read_bytes() == record(b"one\0!")
        print("PASS: production player lock, binary save, relocation, rebuild and exact backup")


if __name__ == "__main__":
    run(Path(sys.argv[1]).resolve())
