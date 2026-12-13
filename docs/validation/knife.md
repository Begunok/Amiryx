# Knife: split one face between existing vertices

In **Mesh Edit / Modifiers → Edit mesh → Vertices**, select a vertex,
then Shift-click a second vertex on the same face. Use a visible mesh
without modifiers and bake geometry nodes first. Choose two corners
that are not already joined by an edge. On a quad, choose opposite
corners. Click **Preview knife** or press **K** in the viewport.

The yellow guide follows the exact existing vertices. It is an overlay,
not a depth-tested line. **Escape** or **Cancel cut** discards the preview
without writing history. **Enter** or **Apply cut** splits the face in one
undo step. Changes to the scene or the selected endpoints invalidate
the pending cut.

The tool reuses the original vertex indices. Positions, UVs, linear RGB
values and existing seam edges stay unchanged. Both faces inherit the
original material and winding. The diagonal is not a new UV seam.
Triangulation and normals are regenerated. If the diagonal changes
the triangulation, interpolated values inside the face may look different.

Only a single strictly convex, planar, simple polygon of 4–256 corners
is supported. Endpoints must identify exactly one face. Each edge of
that face must be open or shared with one oppositely wound neighbor,
as for [loop cut](loop-cut.md). This is not a whole-mesh manifold test.
The mesh may have at most 65,536 polygon corners. This is not a freehand
knife or a multi-face cut. It does not insert points into edges: the current
triangulator can remove collinear points on neighboring faces, so an
edge-interior cut could leave a T-junction.

## Checks

Modeling fixtures cover a pentagon in both winding directions,
nonadjacent endpoints, retained attributes, duplicate candidate faces,
an existing edge, invalid or missing vertices, nonplanar, concave and
self-intersecting polygons. The headless ImGui fixture selects projected
vertices by click and Shift-click in X-ray mode. **K** then **Enter**
on a face bordering a three-face edge leaves the scene and history
unchanged. Valid cuts cover **Escape**, stale preview rejection,
one undo/redo, a neighboring quad and saved triangle indices after
reopening. These checks do not drive a native window, verify
line appearance or measure interactive latency.
