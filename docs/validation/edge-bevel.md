# Bevel one selected edge

Start with a cube. Open **Mesh Edit / Modifiers → Edit mesh → Edges** on a
visible object with no modifiers. Bake geometry nodes first. Select one
edge, set **Edge width (local)**, then use **Preview edge bevel** or press
**J** in the viewport. The yellow outline marks the single new flat face;
it is an overlay, not a depth-tested shaded preview. **Enter / Apply cut**
commits one undo step. **Escape / Cancel cut** discards the preview.
Changing the width requires a new preview. Selection or scene changes
are checked before applying. **B** still selects the box selection tool.

Width is the perpendicular offset on each of the two faces, measured in
local mesh units, not the width of the resulting strip. The accepted
range is 0.0001–10000. No sample may advance more than 45% of the way
along its adjacent edge. Reduce width if the cut will not fit.

## Supported geometry

One consistently wound closed convex solid, three edges per vertex,
strictly convex planar faces. At most 512 vertices, 512 faces and 64
corners per polygon, both before and after the operation. Open edges,
concavities, coplanar subdivisions, flat corners, near-degenerate geometry
and invalid seams are rejected. This is not a multi-edge, rounded or
boundary bevel. The whole-object Bevel modifier is separate.

The two side faces move inward along their existing planes. Each end
face gains a corner, keeping all edges paired. The original faces retain
their materials. The new face uses the material of the side traversing
the selected edge from lower to higher vertex ID. New points interpolate
UVs and linear vertex colors along the four shortened edges. Seams on
those edges follow the shortened edges; a seam on the selected edge maps
to both parallel rails. Normals and triangulation are regenerated.

## Checks

Modeling fixtures cover the default cube, both windings and all twelve
edges of a colored unit box, a tetrahedron, signed edge pairing, volume,
attribute propagation and invalid input. The headless editor fixture
injects viewport keys and checks cancel, stale scene rejection, one
undo/redo and native save/reopen. Native window input, appearance and
cross-platform validation are separate checks.
