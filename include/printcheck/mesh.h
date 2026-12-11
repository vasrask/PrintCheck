#ifndef PRINTCHECK_MESH_H
#define PRINTCHECK_MESH_H

#include <stddef.h>

#include "printcheck/arrays.h"
#include "printcheck/model.h"
#include "printcheck/points.h"
#include "printcheck/surfaces.h"

typedef struct Mesh {
    Model *model;
    PtrArray *vertices;
    PtrArray *faces;
    void *vertex_index;
    size_t vertex_index_capacity;
    size_t vertex_index_count;
    size_t raw_vertex_count;
    double merge_tolerance;
    double meters_per_unit;
    const char *unit_name;
} Mesh;

Mesh *mesh_new(const char *unit_name, double meters_per_unit,
               double merge_tolerance);
void mesh_free(Mesh *mesh);
int mesh_add_triangle(Mesh *mesh, const double coordinates[3][3]);

size_t mesh_vertex_count(const Mesh *mesh);
size_t mesh_face_count(const Mesh *mesh);
Point *mesh_vertex_at(const Mesh *mesh, size_t index);
Surface *mesh_face_at(const Mesh *mesh, size_t index);

#endif
