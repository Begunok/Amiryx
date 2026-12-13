# Vertex Paint: click or drag

On a visible mesh with an empty modifier stack, open **Mesh Edit / Modifiers
→ Edit mesh → Vertices**. Bake geometry nodes first. Press **Esc** in the
viewport to return to the point tool, then select vertices to form the
paint mask. **Select all** lets the brush reach the whole mesh.

Choose **Vertex color (linear RGB)**, **Brush radius (local)** and
**Brush strength**. Hold **P** and press the left mouse button on a selected
vertex marked by a pink ring. The ring marks the target, not the radius.
Click for a single stamp or drag across other selected vertices for a
continuous path. The pink line previews the path, not the final colors.
Release the mouse inside the viewport while still holding **P** to paint.
Each changed gesture is one undo step. Repeat to build up the color.

Press **Esc** during the drag to discard it. Leaving the viewport,
releasing **P** early, changing the mask or switching tools cancels the
draft. A changed scene invalidates the pending paint on release. No colors
are written or history captured before release. **V** takes precedence
over starting a paint gesture.

## Influence and limits

A sampled center must be within 12 viewport pixels of the pointer and
pass the viewport depth test. Without a depth buffer no center is offered
unless X-Ray is enabled. Depth filters only the sampled centers. These
are connected with straight local-space segments, even across gaps.
The brush can reach occluded or disconnected **selected** vertices inside
the radius. It does not follow a surface, paint a texture or project an
arbitrary mouse position onto a face.

Each masked vertex blends once toward the chosen linear RGB multiplier by
strength × (1 − closest distance to path / radius), starting from white
if no colors exist. Pausing or going back over the path in the same gesture
does not layer extra paint. Radius: 0.0001–10000 local units; strength
slider: 0.001–1. At or beyond the radius the color stays unchanged.

During drag the tool samples at most 120 times per second plus an optional
final point on release. It skips consecutive duplicates. Above 256 samples
or 2,000,000 samples × masked vertices, the whole gesture is cancelled.

## Validation

Core fixtures check point and segment falloff, repeated samples, mask,
bounds and invalid input. The headless editor fixture injects P and mouse
events into a scaled mesh, checking click, drag, cancellation, stale scene
rejection, per-gesture undo/redo, native save/reopen and exact GLB COLOR_0.
It does not drive a native window, verify GPU occlusion or measure total
viewport latency.

For a kernel-only timing sample, from the project root on Linux run:

    g++ -I. -O2 -std=c++11 benchmarks/vertex_stroke.cpp -o /tmp/amiryx-stroke
    /tmp/amiryx-stroke

This measures 11 runs over 8,000 masked vertices and 250 samples, not
selection, depth readback, history snapshots, background dispatch or rendering.
