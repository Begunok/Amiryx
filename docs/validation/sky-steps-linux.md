# Sky Steps: Linux packaged startup (P2-UX-04, partial)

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
binary, or Windows/macOS. The local run did not include the separate C#
worker tests. Sky Steps does not use a managed worker.
