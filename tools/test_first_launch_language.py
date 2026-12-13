"""Choose English and Russian in separate profiles and verify persistence."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from test_window_chrome import command, find_window


def click(window, x, y):
    command("xdotool", "mousemove", "--window", window, str(x), str(y))
    time.sleep(.12)
    command("xdotool", "mousedown", "1")
    time.sleep(.12)
    command("xdotool", "mouseup", "1")


def launch(binary, directory, language, reopen):
    data = directory / "data"
    settings = data / "Lunoryx" / "Studio-v02" / "settings.json"
    env = dict(os.environ, HOME=str(directory), XDG_DATA_HOME=str(data),
               XDG_CONFIG_HOME=str(directory / "config"), LIBGL_ALWAYS_SOFTWARE="1",
               SDL_VIDEODRIVER="x11")
    env.pop("TEST_TIMEOUT", None)
    with (directory / "editor.log").open("w+") as log:
        app = subprocess.Popen([binary], cwd=directory, env=env, stdout=log, stderr=log)
        try:
            window = find_window(app.pid)
            command("xdotool", "windowfocus", window)
            time.sleep(.65)
            geom = dict(line.split("=", 1) for line in
                        command("xdotool", "getwindowgeometry", "--shell", window).splitlines()
                        if "=" in line)
            w, h = int(geom["WIDTH"]), int(geom["HEIGHT"])
            assert (w, h) == (1360, 800), geom
            # On reopen, click where the other language would be if the
            # first-run chooser had incorrectly returned.
            target = 1 - language if reopen else language
            click(window, (w-760)//2 + (70 if target == 0 else 198), h//2-111)
            end = time.monotonic() + 4
            while not settings.is_file() and time.monotonic() < end:
                time.sleep(.12)
            time.sleep(.4)
            current = json.loads(settings.read_text(encoding="utf-8"))
            assert current["ui_language"] == current["docs_language"] == language, current
            click(window, w-26, 14)
            assert app.wait(timeout=10) == 0
        except Exception:
            log.seek(0)
            print(log.read(),file=sys.stderr)
            raise
        finally:
            if app.poll() is None:
                app.terminate()
                app.wait(timeout=5)


if __name__ == "__main__":
    binary = str(Path(sys.argv[1]).resolve())
    for language in (0, 1):
        with tempfile.TemporaryDirectory(prefix="amiryx-language-") as directory:
            launch(binary, Path(directory), language, reopen=False)
            launch(binary, Path(directory), language, reopen=True)
    print("PASS: chose English and Russian in first-run UI and preserved both choices after restart")
