# Sky Steps: Packaged tutorial (P2-UX-04, partial)

A saved folder project refers to `scripts/Main.amiryx`. Its packed player
contains the source in the authenticated project document, not a second file.
Before the export fix, the package passed authentication but startup failed
with `Project load failed: Missing embedded asset`. Export now omits both
the editor directory marker and the external script filenames. Editor saves
retain both. The loader, key handling and script trust rules are unchanged.

To reproduce from the repository root on Linux with SDL offscreen and
software OpenGL available:

```sh
make engine-testing tests/engine_tests
LUNORYX_SKY_STEPS_RENDER=1 ./tests/engine_tests
```

The standard integration fixture checks the saved folder and the authenticated
manifest separately. The opt-in run uses the same temporary test key and
the real testing player. It deletes the source folder, moves the single game
executable into an empty directory, runs it there, and decodes the captured
fifth frame. The PNG must be at least 320×200 and more than 1% of its pixels
must differ from the first pixel. The player runs with a six-second test
timeout and must exit successfully within a 60-second outer deadline.

Observed on Linux (software rendering):

```text
PASS: relocated Sky Steps player without source, frame 5 1024x768 nonuniform PNG, clean exit
```

This checks startup, not visual correctness, level completion, a shipping
binary, or Windows/macOS.

## Windows CI path (startup only)

The Windows integration step opts into the same assertion after
`tools/prepare_windows_mesa.ps1` verifies and extracts the x64 Mesa archive.
With the Windows artifact extracted in the checkout root and
`LUNORYX_MESA_DIR` pointing to that verified x64 DLL directory, run:

```powershell
$env:LUNORYX_SKY_STEPS_RENDER = '1'
./engine_tests.exe
```

The test uses `engine-testing.exe`, copies only Mesa DLLs beside the relocated
player and runs it with llvmpipe. No editor files accompany
the player. Require the frame PASS line and a successful native job before
recording Windows startup evidence.

## Cross-platform course and restart

The old fifth-frame check is intentionally retained. It ran on
[Linux](https://github.com/Begunok/Amiryx/actions/runs/49129851795/job/151130138882)
and [Windows](https://github.com/Begunok/Amiryx/actions/runs/49129851795/job/151131344490).
The macOS Gem Trail run in that matrix is **not** a Sky Steps result.

On Linux, after building `engine`, `engine-testing` and `tests/engine_tests`:

```sh
export SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1
python3 -B tools/test_sky_course.py ./engine ./engine-testing ./tests/engine_tests
python3 -B tools/test_sky_course.py ./engine ./engine-testing ./tests/engine_tests --negative
```

The driver runs the Projects template factory in an empty temporary directory,
opens, saves and reopens the folder and checks the external entry script against
the saved bytes. The normal editor builds two packages: the unmodified game
and a test-enabled player with a small window. Both moves and authentication
checks must succeed without the project. Only the latter runs the course.

The test player must see just the embedded project. At 60 simulated steps per
second it passes a focus event and D/W/Space scan codes to the normal input
mapper. It walks off the side, checks the fall and reset trigger, follows four
rising and falling arcs, verifies the landing position and velocity on each
pad and checks the Lua victory HUD. An SDL R event must restore the player,
initial HUD and zero deaths. A timeout, early exit or wrong result fails.
The negative control removes only the final HUD call in a disposable copy
and requires a specific rejection at the finish.

The input is synthetic, not OS keyboard automation. The test checks HUD state,
not pixels, and does not independently test Lua's R branch. It does not click
the launcher or use a physical controller. Require the new course result on
Linux, Windows with the verified Mesa DLLs, and both native macOS jobs with
the packaged editor before crediting that matrix. No template content, release
gate or shipping input behavior changes.
