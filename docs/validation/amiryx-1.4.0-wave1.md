# Amiryx 1.4.0 · integration wave 1

This is development evidence, not a released build or a change to the
production gate. Existing package authentication, scripting trust,
legacy project identifiers and path boundaries remain in force.

| Register item | Implemented and exercised | Still required |
|---|---|---|
| P1-ANIM-04 | Original and new easing samples, legacy IDs, Linux C17 and integration; ASan/UBSan on the C17 component | Exact-revision native and packed-player matrix; local LeakSanitizer cannot run under the sandbox tracer |
| P1-INPUT-02 | Bounded SDL2 controller lifecycle, four slots, focus and deadzones, analog movement; virtual-device fixtures on Linux; [Start to claim single-player input](controller-input.md) | Physical controllers, supported desktop platforms, packaged runtime and full player assignment |
| P1-SAVE-01 | Local anchored versioned slots, bounded data, atomic writes and recovery; Linux backend fixtures | [Opt-in Linux player and Lua bindings](player-slots.md) added after wave 1; full platform and release matrix still pending. |
| P2-SCRIPT-02 | Amiryx Scripting alias, new `.amiryx` project scripts, compatible old modules, Lua script-local simulated-time timers and tweens | Remaining shared input/physics/save services, Lua runtime and native platform validation |
| P2-UX-04 | New bilingual, offline Sky Steps tutorial; tested folder creation, Lua execution, reopening and authenticated package construction on Linux | Running the packaged Sky Steps game and native Windows/macOS evidence |

The editor's MCP resource is now `amiryx://scene`. The old `lunoryx://scene`
resource remains listed and returns the same data. The Rust extension
package uses the Amiryx name, but the linked archive and exported ABI are
unchanged. No network service or new dependency was introduced.

Keep all mandatory P1/P2 items open or partial until their exact acceptance
criteria are met with reproducible tests. Do not weaken the release gate
to publish interim work.
