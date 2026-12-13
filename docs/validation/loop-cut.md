# Midpoint loop cut

In **Mesh Edit / Modifiers → Edit mesh → Edges**, select one edge of a
visible mesh without modifiers. Bake geometry nodes before editing.
Choose **Preview loop cut** or press **L** in the viewport. The yellow
lines show the new edges, including parts behind the surface. This is
a guide, not a depth-tested rendering. Rotate the camera to inspect it.

Choose **Apply cut** or press **Enter** in the viewport to commit one
undoable operation. **Cancel cut** or **Esc** drops the preview without
changing geometry, attributes or undo history. If the scene or seed
edge changed, preview again before applying.

The tool follows opposite edges in both directions. Each crossed edge
gets one midpoint shared by its adjacent faces. Open strips end at mesh
boundaries; closed rings wrap around. Each touched quad becomes two
quads. The new points interpolate UV and linear RGB, and both children
keep the face material. A crossed UV seam becomes two seam segments.
The new cut itself is not a seam.

Only a single 50% cut on convex planar quads is supported. There is no
sliding, multi-cut or termination inside a triangle or n-gon. Affected
quads may face different directions, as on a cube. The tool rejects
inconsistent winding, nonmanifold crossings, duplicate cut segments,
self-crossing paths and precision collapse. It does not repair
pre-existing mesh intersections. The synchronous preview is bounded
to meshes with at most 65,536 polygon corners and strips of 1,024 quads.

## Regression checks

The modeling fixture checks an open strip from both its interior and
boundary, a closed cube ring, shared midpoint indices, face materials,
UVs, RGB, split seams and rejection of unsupported or oversized strips.
The headless editor fixture injects L, Escape and Enter through ImGui,
checks cancellation before history capture, rejects a stale preview
after an object move, then applies, undoes, redoes and reopens the project.
The tests do not inspect pixels, measure dense-mesh frame time, or drive
a native desktop window.
