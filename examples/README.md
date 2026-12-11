# Example models

Run these commands from the repository root after building PrintCheck:

```powershell
.\build\printcheck.exe examples\cube.obj
.\build\printcheck.exe examples\pyramid.obj
.\build\printcheck.exe --units mm --density 1240 --cost-per-kg 25 examples\cube_100mm.obj
.\build\printcheck.exe --json examples\tetrahedron.stl examples\cube.obj
```

`tetrahedron.stl`, `tetrahedron.obj`, `cube.obj`, `cube_100mm.obj`, and
`pyramid.obj` are well-formed, closed meshes. They should report no validation
issues and exit with status `0`.

The 100 mm cube has a volume of `1,000,000 mm^3`. With the sample density and
price above, the fully-solid material estimate is `1.24 kg` and `31` price
units. This is a more readable scale for the estimate than the 1 mm
tetrahedron; it is still not a slicer quote.

## Meshes with validation issues

These are readable mesh files designed to exercise the validator. PrintCheck
still reports their metrics, but exits with status `1` because the geometry
has issues:

| File | Expected issue |
| --- | --- |
| `open_surface.obj` | Open square; four boundary edges, no enclosed volume |
| `degenerate_triangle.obj` | Collinear triangle with zero area |
| `duplicate_face.obj` | The same triangle is listed twice |
| `inconsistent_winding.obj` | One tetrahedron face is reversed |
| `nonmanifold_edge.obj` | Three triangles share one edge |

For example:

```powershell
.\build\printcheck.exe examples\open_surface.obj
.\build\printcheck.exe --json examples\inconsistent_winding.obj
```

## Invalid input files

These are intentionally malformed or unsupported, rather than valid meshes
with geometric defects. PrintCheck prints an input error and exits with status
`1`:

| File | Expected error |
| --- | --- |
| `invalid_face.obj` | Face has fewer than three vertices |
| `invalid_index.obj` | Face references a vertex that does not exist |
| `unsupported_geometry.obj` | Contains an unsupported OBJ line record |

Run invalid files individually to see their diagnostics:

```powershell
.\build\printcheck.exe examples\invalid_index.obj
```
