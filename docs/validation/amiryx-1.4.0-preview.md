# Amiryx 1.4.0 development preview

Baseline: `6ee4e5e12fc5510002114c12948a2ec9caf97929`, product version 1.3.1.
This branch is not production-ready and must not be tagged or published as the
stable 1.4.0 release. Use the exact branch CI run for platform evidence.

## What changes

The editor, help, future package filenames and OS resources use Amiryx.
The design, logo and icon art are unchanged. Existing `.lunoryx` project
paths, recovery backups, application preferences, macOS bundle identifier,
package-authentication domain and bundle paths, Luaryx and the MCP resource
URI remain unchanged for compatibility. The MCP server display identity is
Amiryx Studio. Existing GitHub URLs still refer to the current repository slug.

The preview adds local recent-project filtering and a minimal opt-in
build-info preview/copy action. Neither feature searches the network or
introduces a dependency. The Help action does not collect usernames,
paths, secrets, device identifiers, or environment variables.

## Defensive review and validation boundaries

Five separate review scopes were covered: asset I/O and project/package
tests; scripting trust and worker behavior; editor/recovery/privacy; runtime
and resource handling; CI/signing/provenance. This was bounded static
verification, not exhaustive vulnerability testing or a security certification.

- Linux `make test` now includes the existing anchored asset I/O tests.
- Managed responses validate the queue limit and log array before any
  scene/queue changes, and stage pending messages before applying commands.
- Preserve explicit editor trust prompts for C#. A packaged game is an
  executable and can run managed code with ordinary OS permissions.
- Open follow-up checks include native Windows worker shutdown/cancellation,
  macOS resource limits, packaging timeouts, and signed native artifacts.
- The manual regeneration, artifact naming and release-safety unit tests
  do not prove a signed native Windows or macOS build.

## Release gate

`python3 tools/check_major_release.py` rejects 1.4.0 on this branch:
**42 mandatory items are unfinished** (27 P1 and 15 P2; 14 open and 28 partial).
Do not edit statuses without implementation, passing tests and documented
evidence. The release workflow also requires successful exact-commit
multi-platform verification and artifacts. See
[the product register](../en/MAJOR-UPDATE.md) and
[the platform signing policy](../en/RELEASE-SIGNING.md).
