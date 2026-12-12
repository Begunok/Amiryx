# Amiryx Studio 1.4.0 · Draft

This is a development snapshot, not a published release. The download links in the README point to the latest published build, which may have a different name.

- The editor and offline handbooks use the Amiryx name. The existing icon, colors and panel layout are retained.
- Search recent projects in the launcher by name or path; clear the filter to restore the full list.
- **Help → Copy build info** previews an intentionally minimal summary before copying. It does not include usernames, machine names, file paths or environment data.
- The managed runtime validates message and log budgets before applying scene changes in a worker response. Exported games may execute C# with the permissions of a normal local application; run only games you trust.
- On Windows, launch `Amiryx.exe`. Keep the `Runtime/` directory beside it for C# projects. On macOS, keep `Amiryx.app` intact.
- Keep existing `project.lunoryx` manifests, script folders and assets together. Do not rename project files to match the editor. Back up the entire project folder before opening it in a development build.

Before publication, verify native builds, project loading and saving, standalone exports and signed packages on the intended platforms. Previous release results do not validate this build.

[English handbook](en/index.html) · [Руководство на русском](ru/index.html) · [Development register](en/MAJOR-UPDATE.md)

[Preview verification and release boundaries](validation/amiryx-1.4.0-preview.md)
