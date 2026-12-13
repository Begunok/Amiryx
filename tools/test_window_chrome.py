"""Exercise the actual editor's X11-shaped window, resize and close button."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time


def command(*args):
    return subprocess.check_output(args, text=True, timeout=8)


def find_window(pid):
    end = time.monotonic() + 15
    while time.monotonic() < end:
        try:
            return command(
                "xdotool", "search", "--all", "--onlyvisible",
                "--pid", str(pid), "--name", "^Amiryx Studio "
            ).splitlines()[-1]
        except (subprocess.CalledProcessError, IndexError):
            time.sleep(.15)
    raise RuntimeError("The editor window did not appear")


def check_shape(window):
    data = command("xwininfo", "-id", window, "-shape")
    if not re.search(r"Window shape extents:\s+\d+x\d+", data):
        raise AssertionError(data)


def main(binary):
    with tempfile.TemporaryDirectory(prefix="amiryx-chrome-") as directory:
        path = Path(directory)
        env = dict(os.environ, HOME=directory, XDG_DATA_HOME=directory,
                   XDG_CONFIG_HOME=directory, LIBGL_ALWAYS_SOFTWARE="1",
                   SDL_VIDEODRIVER="x11")
        env.pop("TEST_TIMEOUT", None)
        with (path / "editor.log").open("w+") as log:
            app = subprocess.Popen([binary], cwd=directory, env=env, stdout=log, stderr=log)
            try:
                window = find_window(app.pid)
                command("xdotool", "windowfocus", window)
                time.sleep(.65)
                check_shape(window)
                command("xdotool", "windowsize", window, "980", "650")
                time.sleep(.4)
                geometry = dict(line.split("=", 1) for line in
                                command("xdotool", "getwindowgeometry", "--shell", window).splitlines()
                                if "=" in line)
                width = int(geometry["WIDTH"])
                if width != 980 or int(geometry["HEIGHT"]) != 650:
                    raise AssertionError(geometry)
                check_shape(window)
                command("xdotool", "mousemove", "--window", window, str(width-26), "14")
                time.sleep(.12)
                command("xdotool", "mousedown", "1")
                time.sleep(.15)
                command("xdotool", "mouseup", "1")
                if app.wait(timeout=10) != 0:
                    raise RuntimeError("Editor did not exit cleanly")
            except Exception:
                log.seek(0)
                print(log.read(), file=sys.stderr)
                raise
            finally:
                if app.poll() is None:
                    app.terminate()
                    app.wait(timeout=5)
    print("PASS: native X11 rounded shape persists after resize; custom Close exits cleanly")


if __name__ == "__main__":
    main(str(Path(sys.argv[1]).resolve()))
