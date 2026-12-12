# Vertex Paint: single-click stamp

On a visible mesh with an empty modifier stack, open **Mesh Edit / Modifiers
→ Edit mesh → Vertices**. Bake geometry nodes before editing. Press **Esc**
in the viewport to return to the point tool, then select vertices to form
the paint mask. **Select all** lets the brush reach the whole mesh.

Choose **Vertex color (linear RGB)**, **Brush radius (local)** and
**Brush strength**. Hold **P** and left-click a selected vertex marked
by a pink ring. The ring marks only the center target, not the radius.
Click again to build color without reselecting. Holding or dragging the
mouse does not produce more stamps. Each changed stamp is one undo step.
**V** takes precedence for snapping if both keys are held.

The center must be within 12 viewport pixels of the pointer and pass
the normal viewport depth test. Without a depth buffer no center is
offered unless X-Ray is enabled. Depth filters only the center. All
selected vertices inside the local 3D sphere can be affected, including
occluded vertices or separate islands. Object scaling does not change
the local radius, which is bounded to 0.0001–10000 mesh units.

The brush interpolates the existing linear RGB multiplier toward the
chosen color by strength × (1 − distance / radius), starting from white
when no vertex colors exist. The strength slider ranges from 0.001 to 1.
At or beyond the radius the color stays unchanged. This is vertex
painting, not a texture layer, surface-distance brush or continuous stroke.

## Validation

The modeling fixture checks falloff, repeat blending, geometry and
attribute preservation, bounds and invalid inputs. The editor fixture
injects P and mouse events into the ImGui viewport with a scaled mesh.
It checks missing-depth rejection, X-Ray, mask retention, two separate
clicks, no auto-repeat, per-click undo/redo, native save/reopen and the
actual float values in exported GLB COLOR_0. It does not evaluate native
window input, real GPU occlusion, or rendered color appearance.
