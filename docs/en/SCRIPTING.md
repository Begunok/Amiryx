# Project scripting in 1.4

Choose a folder at project startup. The scene is `project.lunoryx`, code is in `scripts/`, imported resources are copied to `assets/`, and recovery files sit beside the manifest. Save the project with Ctrl+S. Opening `project.lunoryx` reads its script files; opening a recovery snapshot restores the embedded source from that snapshot. Scripts are UTF-8 (optional BOM); CRLF is normalized to LF. A project has up to 32 script documents, each at most 65,535 bytes. Filenames must be unique, including case aliases on Windows/macOS.

In Explorer, use Scripts → Create… for a normal or module Amiryx Scripting (Lua) script. Names may include subfolders, which are created when saving. Lua modules return a value and are loaded with `require("subfolder.Module")`. Module lookup is limited to allocated module documents in this project; native modules and arbitrary filesystem require are unavailable.

The editor has syntax highlighting, line numbers, clipboard operations, bounded code undo/redo. F5 runs the active normal Lua script in a fresh Lua state. Module documents are loaded by ordinary scripts. F6 enters/stops Play; Stop restores the editor scene. Saving never writes the disposable Play world over the project. Recovery captures that edit world together with current script source, by default every five seconds and after completed scene edits.

## Shared scene API

Amiryx Scripting is a Lua 5.4 API, not a separately invented or incompatible Lua parser. Older `add_object`, `set_position`, `get_property` and other functions remain available. Older index functions retain their original behavior; use the stable entity interface in new code.

New Lua documents use `.amiryx`. Existing `.luaryx` and `.lua` documents keep their names. Both globals, `amiryx` and `luaryx`, refer to the same API table.

```lua
local cube = amiryx.create("Shared", "cube")
cube:position(0, 1, 0)
cube:property("score", 42)
local saved_id = cube.id
-- Other objects can be removed without invalidating this ID.
local same = amiryx.get(saved_id)


```

`amiryx.get(id)` returns an entity or nil; `amiryx.find(name)` rejects ambiguous names. Entity methods: `position`, `rotation`, `scale`, `velocity`, `property` (getter without extra arguments; setter otherwise), and `destroy`. Deleted entities fail explicitly. Properties hold a number, boolean or string.

## Trust and execution limits

Lua has memory/instruction limits, restricted libraries, project-only modules and confined file access. Uncooperative mesh/export operations use bounded child processes. MCP starts read-only; mutations require `--allow-write`, and Lua additionally requires `--allow-lua`.

Engine distribution, including the engine portion of generated games, remains subject to GPL-3.0-only; preserve notices and provide corresponding source under the GPL.

## Migrating older projects

C# scripts are no longer supported. Keep an untouched copy of the original project and its scripts. To migrate, port the behavior into `.amiryx` scripts, replace the legacy documents in a separate project copy and reselect the startup script before testing Play or exporting. Renaming a `.cs` file does not convert it to Lua. Use the older release on an isolated copy only if you need to open a project with unported scripts.

The former bridge hooks `amiryx.emit`, `luaryx.emit`, `luaryx_emit` and `on_message` no longer connect to a worker. Replace calls to that bridge with ordinary Lua functions or module interfaces.

## Simulation timers and linear tweens

Create one independent function per timer or tween. Pass simulation seconds from `on_update(dt)` once per step. The function returns progress (0 to 1) or the interpolated number, plus a completion flag. Both results stay at their final values after completion. Zero duration finishes immediately. Duration and dt must be finite and nonnegative; endpoints must be finite. No background callbacks or wall clock are involved.

```lua
local clock = amiryx.timer(2)
local slide = amiryx.tween(0, 5, 2)
local cube = amiryx.create("Slider", "cube")
function on_update(dt)
    local progress, done = clock(dt)
    local x = slide(dt)
    cube:position(x, 1, 0)
    cube:property("progress", progress)
    cube:property("finished", done)
end
```

### Saved project folders

The Projects screen remembers a folder after creating or opening its project.
You can also add an existing folder without opening it. Double-click a saved
entry or select it and click **Open selected**. **Remove from list** never
deletes files. If you moved a folder yourself, select **Reconnect** to update
the list without moving anything.

To move a project from Amiryx, save it, restart the editor, then select **Move
files…** in the Projects screen without opening that project. Enter an unused
folder path under an existing, ordinary directory on the same disk. Amiryx
renames the whole folder, including scripts and assets. It never overwrites or
merges with an existing folder, and won't copy and delete files across disks.

For a different drive, close Amiryx and copy the entire project folder in your
file manager. Keep the original. Start Amiryx, select the old entry, and choose
**Reconnect** with the copied folder. Open the copy and check its scene,
scripts and assets before deciding what to do with the original. Reconnect
changes only the saved path; Amiryx does not delete either folder.
