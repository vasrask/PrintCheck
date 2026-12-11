# Input and Analysis

PrintCheck accepts ASCII and binary STL files with an `.stl` extension, and
simple OBJ files with an `.obj` extension. Binary STL is recognized using its
triangle count and expected file length, not solely by checking whether the
header begins with `solid`.

## Units

STL and OBJ do not encode coordinate units. The default is millimetres; specify
another unit with `--units mm|cm|m|in`. Coordinates, bounding-box dimensions,
surface area, and volume are reported in the selected input units. Density is
always supplied in kg/m3.

The optional `--merge-tolerance` is expressed in the selected input unit.
Coordinates are rounded to cells of that width before hashing. This is
grid-based welding, not a Euclidean-distance comparison: points in different
cells are not merged even if they are close across a cell boundary. The
default tolerance is zero, which merges exactly equal coordinates.

## Mesh construction

STL stores three coordinates per triangle and may repeat the same geometric
vertex many times. PrintCheck assigns internal integer IDs and shares vertices
whose exact or grid-rounded coordinate keys match. Faces retain pointers to
the shared vertex entities.

For OBJ, PrintCheck reads `v x y z` records and triangular or quadrilateral
`f` records. Positive and negative vertex indices are supported; indices must
refer to vertices already declared. Slash suffixes in face references are
ignored, so texture coordinates and normals do not affect geometry. A
quadrilateral is split into two triangles along vertices 1 and 3. OBJ `vt`,
`vn`, `vp`, object/group/smoothing, and material-library/use records are
ignored. Other unsupported records are rejected. Homogeneous vertex weights,
lines, points, and advanced geometry are not supported.

The merged face-corner count is based on the triangles supplied to analysis;
an OBJ quadrilateral contributes two triangles.

## Reported metrics

- Vertex and face counts, including repeated face-corner coordinates merged
  during import.
- Surface area, axis-aligned bounding box, and model dimensions.
- Enclosed volume only when edge counts and winding indicate a closed,
  consistently oriented surface.
- Duplicate faces, degenerate faces, boundary edges, non-manifold edges,
  inconsistent edge orientation, and connected-component count.

The validator does not test self-intersections or distinguish nested shells
from cavities. For disconnected closed components, the reported volume is the
sum of their absolute signed volumes.

## Material-only estimate

With `--density <kg/m3>`, PrintCheck estimates mass as enclosed volume times
density. `--cost-per-kg <value>` multiplies that mass by the supplied material
price. This assumes a fully solid model and estimates material cost only; it
does not model infill, supports, waste, printer time, labor, or slicer output.
