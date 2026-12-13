"""Run ten curve IDs in a relocated, authenticated SDL test player.

Usage: python3 tools/test_packed_easing.py <editor> <engine-testing>
On macOS use the editor executable from the packaged application.
"""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def add_probes(doc):
    base = doc["objects"][0]
    next_id = max(o["id"] for o in doc["objects"]) + 1
    for curve in range(10):
        probe = dict(base, id=next_id + curve, name=f"Easing probe {curve}",
                     visible=False, solid=False, dynamic=False,
                     position=[0, 0, 0], materials=[])
        probe["animation"] = dict(duration=1.0, speed=1.0, loop=False, autoplay=True,
                                  keys=[dict(time=t, position=[8*t, 0, 0],
                                             rotation=base["rotation"], scale=base["scale"],
                                             color=base["color"], easing=curve) for t in (0, 1)])
        doc["objects"].append(probe)
    # GameSmokeTest uses dt=1/60. Lua observes the preceding animation step.
    # Check literal reference values, not the C implementation under test.
    doc["scripts"][0]["code"] += """
local original = assert(on_update)
local frames = 0
local checked = 0
local expected = {
    [0] = {0,0,0,0,0,0,0,0,0,0},
    [15] = {.25,.15625,0,.0625,.4375,.125,.015625,.578125,.0625,.14644660940672624},
    [30] = {.5,.5,0,.25,.75,.5,.125,.875,.5,.5},
    [45] = {.75,.84375,0,.5625,.9375,.875,.421875,.984375,.9375,.85355339059327376},
    [61] = {1,1,1,1,1,1,1,1,1,1}
}
function on_update(dt)
    local row = expected[frames]
    if row then
        for curve = 0,9 do
            local index = find_object('Easing probe '..curve)
            assert(index >= 0, 'Packed easing probe missing')
            local x = get_position(index)
            assert(math.abs(x - 8*row[curve+1]) < .0001,
                   'Packed easing mismatch: curve '..curve..', frame '..frames)
        end
        checked = checked + 1
    end
    frames = frames + 1
    original(dt)
    assert(game_score() ~= 3 or checked == 5, 'Packed easing samples incomplete')
end
"""


def mac_runtime(root, editor, testing):
    # Use the normal .app writer and the test-enabled binary, without
    # modifying the signed editor or the shipping game built by CI.
    contents = root / "Template" / "Contents"
    binary = contents / "MacOS" / "TestPlayer"
    binary.parent.mkdir(parents=True)
    shutil.copy2(testing, binary)
    frameworks = contents / "Frameworks"
    subprocess.run(["dylibbundler", "-od", "-b", "-x", binary, "-d", frameworks,
                    "-p", "@executable_path/../Frameworks/"], check=True, timeout=90)
    # SDL2-compat dynamically opens SDL3: reuse the already packaged,
    # relocated libraries that are not found by inspecting the test binary.
    for library in (editor.parent.parent / "Frameworks").glob("*.dylib"):
        if not (frameworks / library.name).exists():
            shutil.copy2(library, frameworks / library.name)
    return binary


def run(editor, testing, negative=False):
    with tempfile.TemporaryDirectory(prefix="amiryx-easing-") as tmp:
        root = Path(tmp).resolve()
        source = root / "Source"
        source.mkdir()
        project = source / "probe.lunoryx"
        key = root / "test.key"
        env = dict(os.environ, LUNORYX_AUDIO_NULL="1", LUNORYX_GAME_SMOKE="1",
                   TEST_TIMEOUT="150")
        for variable in ("LUNORYX_PACKAGE_KEY_FILE", "LUNORYX_CAPTURE_PATH", "AMIRYX_SAVE_ROOT"):
            env.pop(variable, None)

        def launch(*args, timeout=90):
            subprocess.run(args, cwd=root, env=env, check=True, timeout=timeout)

        launch(editor, "--generate-package-key", key)
        env["LUNORYX_PACKAGE_KEY_FILE"] = str(key)
        launch(editor, "--create-example", project)
        doc = json.loads(project.read_text(encoding="utf-8"))
        add_probes(doc)
        # The renderer has independent native parity coverage. Use a small
        # window for the fixed-step simulation; hosted Retina runners can
        # otherwise render too few frames before the gameplay timeout.
        doc["game"].update(window_mode=0, width=320, height=240)
        if negative:
            doc["objects"][-1]["animation"]["keys"][0]["easing"] = 0
        project.write_text(json.dumps(doc), encoding="utf-8")
        suffix = ".app" if sys.platform == "darwin" else ".exe" if os.name == "nt" else ""
        runtime = mac_runtime(root, editor, testing) if suffix == ".app" else testing
        game = source / ("Game" + suffix)
        launch(editor, "--build-game", project, game, runtime)
        moved = root / "Moved Game" / ("Curves" + suffix)
        moved.parent.mkdir()
        game.rename(moved)
        shutil.rmtree(source)
        if suffix == ".app":
            shutil.rmtree(root / "Template")
            moved = moved / "Contents" / "MacOS" / "Game"
        elif os.name == "nt":
            for dll in Path(env["LUNORYX_MESA_DIR"]).glob("*.dll"):
                shutil.copy2(dll, moved.parent / dll.name)
        launch(moved, "--verify-package")
        if negative:
            result = subprocess.run([moved], cwd=root, env=dict(env, TEST_TIMEOUT="45"),
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    timeout=60)
            if result.returncode != 1 or b"Packed easing mismatch: curve 9, frame 15" not in result.stdout:
                sys.stderr.buffer.write(result.stdout)
                raise RuntimeError("The negative control did not detect the expected curve mismatch")
            print("PASS: linear substitution for sine rejected at frame 15")
            return
        launch(moved, timeout=175)
        print("PASS: relocated player sampled ten curves at start, 25%, 50%, 75% and after end")


if __name__ == "__main__":
    editor, testing = map(lambda value: Path(value).resolve(), sys.argv[1:])
    run(editor, testing)
    run(editor, testing, negative=True)
