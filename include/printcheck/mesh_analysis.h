#ifndef PRINTCHECK_MESH_ANALYSIS_H
#define PRINTCHECK_MESH_ANALYSIS_H

#include <stddef.h>

#include "printcheck/mesh.h"

typedef struct MeshAnalysis {
    size_t vertex_count;
    size_t face_count;
    size_t raw_vertex_count;
    size_t duplicate_vertices_merged;
    size_t duplicate_faces;
    size_t degenerate_faces;
    size_t boundary_edges;
    size_t nonmanifold_edges;
    size_t inconsistent_edges;
    size_t connected_components;
    double surface_area;
    double minimum[3];
    double maximum[3];
    double dimensions[3];
    double enclosed_volume;
    int volume_reliable;
} MeshAnalysis;

int mesh_analyze(const Mesh *mesh, MeshAnalysis *analysis);

#endif
