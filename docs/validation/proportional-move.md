# Proportional Move Elements

In **Mesh Edit / Modifiers → Edit mesh**, select vertices, edges or faces.
Enter a local **Element offset**, choose **Proportional move** and press
**Move elements**. Off (the default) moves only the selected vertices,
edge endpoints or face corners. Linear and Smooth also affect nearby
vertices within **Radius (local)**, from 0.0001 to 10000 mesh units.

Influence uses straight-line distance to the nearest selected vertex in
the original mesh, including disconnected parts. It is not distance to
an edge or face interior. Selected vertices receive the full offset.
At distance d inside radius r, Linear uses t = 1 − d/r, Smooth uses
t²(3 − 2t). At and beyond r there is no effect. Influences do not add.

The command is one undo step. More than 8 million selected × unselected
vertex comparisons, invalid numeric input or out-of-range results reject
the edit without partially moving the mesh. This command does not change
viewport dragging, snapping, sculpt brushes or topology.

For regression coverage run the modeling tests and editor integration
suite. The former checks weights, limits and failure atomicity; the
latter invokes the queued command in all three selection modes and
checks single-step undo and redo. Neither drives the UI with a mouse.
