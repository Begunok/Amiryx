# Amiryx modeling: next feature set

Scope: improve the creator workflow in ten bounded, testable steps. This
is a roadmap, not a claim of Blender parity or a production release. The
existing Amiryx editor style and project compatibility are retained.

| # | Feature | Acceptance evidence | State |
|---|---|---|---|
| 1 | Invert edit selection | Complement vertex/edge/face indices without modifying the mesh | Implemented; matrix pending |
| 2 | Select boundary edges | Select open edges only, omit shared interior edges | Implemented; matrix pending |
| 3 | Fill selected vertex colors | Preserve other vertices, undo/redo, save/reopen, GLB color output | Implemented; matrix pending |
| 4 | Bevel selected edges | Bounded width, manifold/boundary fixtures, preserve UV and materials | Planned |
| 5 | Inset as a region | Adjacent faces share inset rims; concavity and invalid input checked | Planned |
| 6 | Loop cut with preview | Cancel leaves the mesh unchanged; UV/material interpolation tested | Planned |
| 7 | Knife with vertex snapping | Exact vertex/edge hits; invalid cuts rejected atomically | Planned |
| 8 | Vertex and edge snap | World/local targets honor visibility; stable undo | [Same-mesh vertex and edge midpoint](mesh-snap.md); depth and matrix validation pending |
| 9 | Proportional editing | Adjustable radius and falloff, with bounded selection and undo | Implemented for Move Elements; matrix pending |
| 10 | Paint vertex colors | Bounded brush stroke, selection mask, linear RGB and export parity | Planned |

For the first three tools, select a mesh, then open **Mesh Edit /
Modifiers → Edit mesh**. Invert is relative to the current geometry
selection mode. Boundary selects edges used by exactly one polygon.
Vertex fill applies linear RGB to selected vertices, edge endpoints, or
face corners. It is a multiplier for the current material, not a new
material or a full paint mode. White does not tint unpainted vertices.

The major release register remains authoritative. These slices do not
close the remaining paint, topology, or production criteria.

## Local evidence

Linux `make -j2 test-integration tests/modeling_tests` and
`./tests/modeling_tests` passed. Native integration included the real C#
worker and exercised the exact editor commands that the controls call.
The modeling integration passed selection, vertex fill, undo/redo,
native save/reopen and presence of GLB `COLOR_0`. These checks did not
test interactive mouse clicks, viewport color appearance or native
Windows/macOS; those are not claimed here.
