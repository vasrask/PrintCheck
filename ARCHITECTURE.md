# Architecture

PrintCheck keeps the existing generic C data structures and geometric
primitives while adding mesh-analysis and file-format layers.

- `src/mesh.c` builds an indexed triangle mesh from shared point and surface
  entities. It uses the generic model, balanced tree, and pointer-array
  interfaces; a coordinate hash index avoids linear searches during vertex
  welding for both supported formats.
- `src/stl_io.c` streams ASCII or binary STL records and creates triangles.
- `src/obj_io.c` reads OBJ vertices and triangulates supported faces.
- `src/mesh_analysis.c` computes geometric metrics and edge-based validation.
- `src/report.c` writes text or JSON analysis reports.
- `src/main.c` handles units, material-only estimate options, and batches of
  input files.
- `src/vectors.c`, `src/surfaces.c`, and `src/volumes.c` retain reusable area,
  vector, and tetrahedral/pentahedral/hexahedral calculations.
- `src/trees.c`, `src/arrays.c`, `src/model.c`, and `src/loadfun.c` retain the
  generic entity storage, traversal, and callback abstractions.

The mesh importer uses an exact coordinate hash by default. Optional
grid-based welding rounds coordinates before hashing; its boundary behavior
is documented in [FORMAT.md](FORMAT.md). Mesh analysis uses sorted edge
records for topology checks and a signed tetrahedral sum for volume. Volume
is withheld when the surface is open, degenerate, duplicated, non-manifold,
or inconsistently oriented.

The implementation does not slice models, repair geometry, detect
self-intersections, or estimate printer time.
