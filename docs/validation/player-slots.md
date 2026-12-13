# Player save slots: opt-in Linux slice (P1-SAVE-01)

This is local persistence for an authenticated standalone Linux player.
It is **not** editor recovery. Editor Play, F5, MCP and builds without an
explicit ID do not activate slot storage. There is no default directory,
fallback to the project path, game title, or hash of the game binary.

## Publisher and launcher

1. Generate a public random game identifier once:
   `python3 -c 'import secrets; print(secrets.token_hex(32))'`.
   Store it with your release configuration. Use the same ID across
   updates of that game only. IDs are 64 lowercase hex characters, not
   all zero. They are **not** credentials; do not use the package key.
2. With the usual external package key configured, use the CLI:
   `./engine --build-game project.lunoryx MyGame --save-id "$GAME_ID"`.
   If supplying a separate runtime, put its path before `--save-id`.
   The ID is an authenticated bundle resource, not a project field or
   launch argument. The editor build button does not add one.
3. Choose an existing local directory exclusively for player data, outside
   the project, game and package-key locations. The launcher must supply
   its absolute normalized path in `AMIRYX_SAVE_ROOT`. No symlinks or
   trailing slash; effective user must own it, with mode 0700. Example
   for a new folder under an absolute, non-symlink home directory:

       mkdir -m 700 "$HOME/.amiryx-player"
       AMIRYX_SAVE_ROOT="$HOME/.amiryx-player" ./MyGame

The launcher is trusted to choose this directory and the publisher is
trusted not to reuse IDs. Package authentication does not prevent a
publisher from intentionally choosing another game's ID. The player
pins the root and takes a nonblocking, exclusive advisory lock for its
lifetime. **Only one cooperating player per root** can save, even across
different games. Use separate roots to run multiple games concurrently.
This does not lock out other programs that ignore advisory locks.

## Amiryx Scripting

    local bytes, status, version = amiryx.load_slot(0)
    if bytes ~= nil then
        -- status is "ok" or "recovered"; version is 1 or 2.
        -- Decode bytes according to your game's own schema.
    end
    -- At an explicit save point, after deciding what to keep:
    local saved, reason = amiryx.save_slot(0, "progress\0chapter-2")

The first result on failure is nil. Reasons: `invalid_arguments`,
`invalid_slot`, `too_large`, `unavailable`, `rate_limited`, `corrupt`,
`unsupported_version`. Missing slots and unavailable storage both report
`unavailable`; do not automatically replace progress on failure. A successful
write returns true and `ok`. Slots are integer indices 0–15. Data must be
a binary string of at most 1 MiB; empty strings and embedded zeros work.
No script-specified filenames, roots or owners. Reads and writes share
eight operations per one-second window per player, across restarts of Lua.
I/O is synchronous, so do not save every frame.

Storage lives under `Amiryx/saves/<SHA256 of ID>/`. Existing ASAV v1
records load without rewrite; an explicit write produces v2, including
a SHA256 checksum (not encryption or authentication). A valid previous
revision is kept as a backup. Unknown-format versions are not downgraded.
This is not a guarantee of persistence through power loss.

## Validation

Run `make tests/game_saves_tests && ./tests/game_saves_tests`,
`make test-integration` and, on Linux with software GL,
`python3 tools/test_player_slots.py ./engine-testing`. The latter requires
the testing runtime for bounded offscreen player runs. It checks opt-in,
a competing process holding the directory lock, binary payloads, a renamed
and relocated game, a rebuild, backups and a separate game ID.

Still pending: native Windows/macOS owner checks and locks, release-binary
matrix, launcher/UI provisioning, broader filesystem and crash testing.
This does not close P1-SAVE-01.
