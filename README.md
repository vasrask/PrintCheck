# PrintCheck

PrintCheck is a C command-line tool for preliminary inspection of STL and
simple OBJ models. It merges repeated vertex coordinates, checks basic mesh
topology, and reports surface area, bounds, dimensions, and enclosed volume
when the mesh is closed and consistently oriented.

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

On Windows with MinGW:

```powershell
cmake -G "MinGW Makefiles" -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\printcheck.exe examples\tetrahedron.stl
```

## Analyze a model

```bash
printcheck examples/tetrahedron.stl
printcheck --units mm --density 1240 --cost-per-kg 25 examples/cube_100mm.obj
printcheck --json model-a.stl model-b.stl
printcheck --json --list models.txt
```

For additional valid, problematic, and malformed test models, see
[examples/README.md](examples/README.md).

STL and OBJ have no standard unit metadata. PrintCheck assumes millimetres unless
`--units mm|cm|m|in` is specified. Coordinates, areas, and volumes in the
report use that unit. Density is in kg/m3; `--cost-per-kg` uses the caller's
currency or price unit.

Multiple file arguments or a newline-separated `--list` file are processed
one model at a time. List files may contain blank lines and `#` comments.
`--json` returns a JSON array. `--help` lists all options.

`--merge-tolerance value` is optional and uses the selected input unit. It
snaps coordinates to a grid of that width before deduplication. With the
default value of zero, only exactly equal coordinates are merged. Grid
snapping can merge points in the same cell but not close points on opposite
sides of a cell boundary.

## Estimates and limitations

Material mass and cost are optional and require a closed, consistently
oriented mesh. Supply `--density` to estimate mass; add `--cost-per-kg` for a
material-only cost. The estimate treats the model as fully solid. It does not
account for infill, shells, supports, waste, printer time, labor, or slicer
settings yet.

The initial validator reports duplicate faces, degenerate faces, boundary
edges, non-manifold edges, inconsistent edge winding, and disconnected
components. It does not detect self-intersections, repair meshes, or verify
manufacturability. STL vertex records have no indices, so PrintCheck welds
their coordinates into an internal indexed mesh.

The initial OBJ reader supports `v` coordinates and
triangular or quadrilateral `f` records, including negative vertex indices.
Texture/normal values and common object/group/material metadata are ignored;
other unsupported geometry records are rejected.

## Development

- [FORMAT.md](FORMAT.md): input formats, analysis, and estimate assumptions
- [ARCHITECTURE.md](ARCHITECTURE.md): retained core and PrintCheck modules
- [BUILDING.md](BUILDING.md): platform-specific build instructions
