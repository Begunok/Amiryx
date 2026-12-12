# Snap a selection to a vertex or edge midpoint

1. Open **Mesh Edit / Modifiers → Edit mesh** on a visible mesh with an empty modifier
   stack. Bake geometry nodes first. Press **Esc** in the viewport
   to return from box or circle selection to the point tool.
2. Select vertices (**1**) or edges (**2**). Hold **V** over another vertex
   in vertex mode, or over the **midpoint** of another edge in edge mode.
   Look for a green ring within 12 viewport pixels. A target that belongs
   to the selection, including an edge sharing a moving endpoint, is skipped.
3. Left-click the ring to translate the selection. Release **V** without
   clicking to cancel. A click without a ring in snap mode does nothing.
   Use **Ctrl+Z** to undo and **Ctrl+Y** to redo.

The anchor is the arithmetic mean of the unique selected vertices. The
target and anchor use the active mesh's local coordinates. The viewport
projects the target with the object's transform, including nonuniform
scale. The target is not a point interpolated along a screen-space line.
Normal picking uses the viewport depth buffer; if it is unavailable no
snap target is offered unless **X-Ray** (Alt+Z) is enabled. X-Ray allows
occluded targets, not targets behind the camera or outside the clip range.

This is translation, not welding. Coincident vertices stay separate. The
operation rejects out-of-range coordinates, collapsed triangles and
triangulations that remove polygon corners. It is not a general test for
self-intersection. Face mode, cross-object snapping, snapping along an
arbitrary edge parameter and continuous gizmo drag snapping are out of scope.

## Checks

Run the modeling tests and editor integration suite. Core fixtures cover
attribute preservation, numeric precision, invalid targets, collapsed
faces and failure atomicity. Editor fixtures check transformed geometry,
the hidden-object guard and one-step undo/redo for both target types.

On Linux the headless ImGui integration test injects **V** and a left
click into the actual viewport selection routine. It verifies that a
missing depth buffer blocks the operation and that X-Ray allows the
same click for both target types. It does not render a real OpenGL
depth buffer, inspect ring appearance or drive the native window.
Windows and macOS results must be checked separately.
