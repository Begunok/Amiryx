"""Exercise the offline tutorial via the real folder factory and package writer."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from test_packed_easing import mac_runtime


def run(editor, testing, fixture, negative):
    with tempfile.TemporaryDirectory(prefix="amiryx-sky-") as tmp:
        root = Path(tmp).resolve()
        env = dict(os.environ, LUNORYX_AUDIO_NULL="1")
        for name in ("LUNORYX_PACKAGE_KEY_FILE", "LUNORYX_CAPTURE_PATH", "AMIRYX_SAVE_ROOT",
                     "LUNORYX_GAME_SMOKE", "AMIRYX_TEST_SKY_FOLDER", "AMIRYX_SKY_COURSE", "TEST_TIMEOUT"):
            env.pop(name, None)

        def launch(*cmd):
            subprocess.run(cmd, check=True, cwd=root, timeout=90, env=env)

        subprocess.run([fixture], check=True, cwd=root, timeout=60,
                       env=dict(env, AMIRYX_TEST_SKY_FOLDER="1"))
        source = root / "Sky Steps"
        project = source / "project.lunoryx"
        main = source / "scripts/Main.amiryx"
        doc = json.loads(project.read_bytes())
        script = main.read_bytes()
        if (doc["game"]["title"] != "Sky Steps" or len(doc["objects"]) != 7
                or doc["scripts"][0]["file"] != "scripts/Main.amiryx"
                or doc["scripts"][0]["code"].encode() != script):
            raise RuntimeError("Wrong template or missing saved script")
        key = root / "external-test.key"
        launch(editor, "--generate-package-key", key)
        env["LUNORYX_PACKAGE_KEY_FILE"] = str(key)
        suffix = ".app" if sys.platform == "darwin" else ".exe" if os.name == "nt" else ""
        runtime = mac_runtime(root, editor, testing) if suffix == ".app" else testing
        moved = root / "Moved Game"
        moved.mkdir()

        def build(name, *args):
            game = root / (name + suffix)
            launch(editor, "--build-game", project, game, *args)
            game = game.rename(moved / ("New " + name + suffix))
            return game / "Contents/MacOS/Game" if suffix == ".app" else game

        # Authenticate an unmodified shipping package as well as the test player.
        stock = build("Stock")
        # Only reduce the test player's window for hosted software/Retina GL.
        doc["game"].update(window_mode=0, width=320, height=240)
        if negative:
            win = b"hud_text('Sky Steps complete! Press R to restart.')"
            if script.count(win) != 1:
                raise RuntimeError("Missing negative-control target")
            script = script.replace(win, b"-- omitted for negative control")
            main.write_bytes(script)
            doc["scripts"][0]["code"] = script.decode()
        project.write_text(json.dumps(doc), encoding="utf-8")
        player = build("Course", runtime)
        shutil.rmtree(source)
        if suffix == ".app":
            shutil.rmtree(root / "Template")
        elif os.name == "nt":
            for dll in Path(env["LUNORYX_MESA_DIR"]).glob("*.dll"):
                shutil.copy2(dll, moved / dll.name)
        launch(stock, "--verify-package")
        launch(player, "--verify-package")
        # Only engine-testing sees this switch; require a specific result, not
        # a successful startup or a timer-based exit.
        result = subprocess.run([player], cwd=moved, timeout=180, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT,
                                env=dict(env, AMIRYX_SKY_COURSE="1", TEST_TIMEOUT="150"))
        marker = (b"FAIL: Sky Steps missing victory HUD" if negative else
                  b"PASS: Sky Steps fall, four landings, victory HUD and SDL restart")
        if result.returncode != int(negative) or marker not in result.stdout:
            sys.stderr.buffer.write(result.stdout)
            raise RuntimeError(f"Unexpected Sky Steps result: {result.returncode}")
        print("PASS: missing Sky Steps victory rejected" if negative else
              "PASS: relocated Sky Steps, fall, four landings, victory HUD and SDL restart")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("editor", "testing", "fixture"):
        cli.add_argument(name, type=lambda x: Path(x).resolve())
    cli.add_argument("--negative", action="store_true")
    run(**vars(cli.parse_args()))
