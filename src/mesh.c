#include "printcheck/mesh.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "printcheck/error_codes.h"
#include "printcheck/loadfun.h"
#include "printcheck/points.h"
#include "printcheck/surfaces.h"
#include "printcheck/trees.h"

typedef struct VertexKey {
    uint64_t coordinate[3];
} VertexKey;

typedef struct VertexSlot {
    VertexKey key;
    Point *point;
    int occupied;
} VertexSlot;

static uint64_t hash_key(VertexKey key)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    int i;
    for (i = 0; i < 3; i++) {
        hash ^= key.coordinate[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int keys_equal(VertexKey left, VertexKey right)
{
    return left.coordinate[0] == right.coordinate[0] &&
           left.coordinate[1] == right.coordinate[1] &&
           left.coordinate[2] == right.coordinate[2];
}

static int make_vertex_key(const Mesh *mesh, const double coordinates[3],
                           VertexKey *key)
{
    int i;
    for (i = 0; i < 3; i++) {
        double value = coordinates[i];
        if (!isfinite(value)) {
            return 0;
        }
        if (mesh->merge_tolerance > 0.0) {
            double cell = round(value / mesh->merge_tolerance);
            if (!isfinite(cell) || cell < (double)INT64_MIN ||
                cell >= -(double)INT64_MIN) {
                return 0;
            }
            key->coordinate[i] = (uint64_t)(int64_t)cell;
        } else {
            if (value == 0.0) {
                value = 0.0;
            }
            if (sizeof(value) != sizeof(key->coordinate[i])) {
                return 0;
            }
            memcpy(&key->coordinate[i], &value, sizeof(value));
        }
    }
    return 1;
}

static int resize_vertex_index(Mesh *mesh, size_t capacity)
{
    VertexSlot *old_slots = (VertexSlot *)mesh->vertex_index;
    VertexSlot *new_slots;
    size_t i;

    if (capacity > SIZE_MAX / sizeof(*new_slots)) {
        return 0;
    }
    new_slots = (VertexSlot *)calloc(capacity, sizeof(*new_slots));
    if (!new_slots) {
        return 0;
    }
    for (i = 0; i < mesh->vertex_index_capacity; i++) {
        if (old_slots[i].occupied) {
            size_t index = (size_t)(hash_key(old_slots[i].key) & (capacity - 1));
            while (new_slots[index].occupied) {
                index = (index + 1) & (capacity - 1);
            }
            new_slots[index] = old_slots[i];
        }
    }
    free(old_slots);
    mesh->vertex_index = new_slots;
    mesh->vertex_index_capacity = capacity;
    return 1;
}

static int ensure_vertex_index(Mesh *mesh)
{
    if (mesh->vertex_index_capacity == 0) {
        return resize_vertex_index(mesh, 16);
    }
    if (mesh->vertex_index_count + 1 >
        mesh->vertex_index_capacity - mesh->vertex_index_capacity / 3) {
        if (mesh->vertex_index_capacity > SIZE_MAX / 2) {
            return 0;
        }
        return resize_vertex_index(mesh, mesh->vertex_index_capacity * 2);
    }
    return 1;
}

static Point *find_vertex(Mesh *mesh, VertexKey key)
{
    VertexSlot *slots = (VertexSlot *)mesh->vertex_index;
    size_t index;
    if (!mesh->vertex_index_capacity) {
        return NULL;
    }
    index = (size_t)(hash_key(key) & (mesh->vertex_index_capacity - 1));
    while (slots[index].occupied) {
        if (keys_equal(slots[index].key, key)) {
            return slots[index].point;
        }
        index = (index + 1) & (mesh->vertex_index_capacity - 1);
    }
    return NULL;
}

static void insert_vertex_key(Mesh *mesh, VertexKey key, Point *point)
{
    VertexSlot *slots = (VertexSlot *)mesh->vertex_index;
    size_t index = (size_t)(hash_key(key) & (mesh->vertex_index_capacity - 1));
    while (slots[index].occupied) {
        index = (index + 1) & (mesh->vertex_index_capacity - 1);
    }
    slots[index].key = key;
    slots[index].point = point;
    slots[index].occupied = 1;
    mesh->vertex_index_count++;
}

Mesh *mesh_new(const char *unit_name, double meters_per_unit,
               double merge_tolerance)
{
    Mesh *mesh;
    if (!unit_name || !isfinite(meters_per_unit) || meters_per_unit <= 0.0 ||
        !isfinite(merge_tolerance) || merge_tolerance < 0.0) {
        return NULL;
    }
    LoadElements();
    mesh = (Mesh *)calloc(1, sizeof(*mesh));
    if (!mesh) {
        return NULL;
    }
    mesh->model = init_model();
    mesh->vertices = ptr_array_sized_new(0, 0);
    mesh->faces = ptr_array_sized_new(0, 0);
    mesh->merge_tolerance = merge_tolerance;
    mesh->meters_per_unit = meters_per_unit;
    mesh->unit_name = unit_name;
    if (!mesh->model || !mesh->vertices || !mesh->faces) {
        mesh_free(mesh);
        return NULL;
    }
    return mesh;
}

void mesh_free(Mesh *mesh)
{
    if (!mesh) {
        return;
    }
    free(mesh->vertex_index);
    ptr_array_free_dum(mesh->vertices);
    ptr_array_free_dum(mesh->faces);
    free_model(mesh->model);
    free(mesh);
}

static int get_or_add_vertex(Mesh *mesh, const double coordinates[3],
                             Point **result_point)
{
    VertexKey key;
    Point *point;
    int result;

    if (!make_vertex_key(mesh, coordinates, &key)) {
        return CONVERSION_ERROR;
    }
    point = find_vertex(mesh, key);
    if (point) {
        *result_point = point;
        return SUCCESS;
    }
    if (mesh->vertices->len == INT_MAX) {
        return CONVERSION_ERROR;
    }
    if (!ensure_vertex_index(mesh)) {
        return MEMORY_ALLOCATION_ERROR;
    }
    point = (Point *)Cnstrct(POINT);
    if (!point) {
        return MEMORY_ALLOCATION_ERROR;
    }
    point->entity.id = mesh->vertices->len + 1;
    point->entity.type = POINT;
    point->x = coordinates[0];
    point->y = coordinates[1];
    point->z = coordinates[2];
    result = SetNodeData(mesh->model->entities[POINT], point->entity.id,
                         point, NULL);
    if (result != SUCCESS) {
        FreeEnt(POINT, point);
        return MEMORY_ALLOCATION_ERROR;
    }
    if (!ptr_array_append_val(mesh->vertices, point)) {
        DelNode(mesh->model->entities[POINT], point->entity.id,
                GetFreeEnt(POINT));
        return MEMORY_ALLOCATION_ERROR;
    }
    insert_vertex_key(mesh, key, point);
    *result_point = point;
    return SUCCESS;
}

int mesh_add_triangle(Mesh *mesh, const double coordinates[3][3])
{
    Surface *face;
    Point *vertices[3];
    int i;
    int result;
    if (!mesh || !coordinates || mesh->faces->len == INT_MAX ||
        mesh->raw_vertex_count > SIZE_MAX - 3) {
        return CONVERSION_ERROR;
    }
    for (i = 0; i < 3; i++) {
        result = get_or_add_vertex(mesh, coordinates[i], &vertices[i]);
        if (result != SUCCESS) {
            return result;
        }
    }
    face = (Surface *)Cnstrct(SURFACE_TRIANGLE);
    if (!face) {
        return MEMORY_ALLOCATION_ERROR;
    }
    face->entity.id = mesh->faces->len + 1;
    face->entity.type = SURFACE_TRIANGLE;
    for (i = 0; i < 3; i++) {
        face->points.point[i] = vertices[i];
    }
    face->points.point[3] = vertices[2];
    result = SetNodeData(mesh->model->entities[SURFACE_TRIANGLE],
                         face->entity.id, face, NULL);
    if (result != SUCCESS) {
        FreeEnt(SURFACE_TRIANGLE, face);
        return MEMORY_ALLOCATION_ERROR;
    }
    if (!ptr_array_append_val(mesh->faces, face)) {
        DelNode(mesh->model->entities[SURFACE_TRIANGLE], face->entity.id,
                GetFreeEnt(SURFACE_TRIANGLE));
        return MEMORY_ALLOCATION_ERROR;
    }
    mesh->raw_vertex_count += 3;
    return SUCCESS;
}

size_t mesh_vertex_count(const Mesh *mesh)
{
    return mesh && mesh->vertices ? (size_t)mesh->vertices->len : 0;
}

size_t mesh_face_count(const Mesh *mesh)
{
    return mesh && mesh->faces ? (size_t)mesh->faces->len : 0;
}

Point *mesh_vertex_at(const Mesh *mesh, size_t index)
{
    if (!mesh || !mesh->vertices || index >= (size_t)mesh->vertices->len) {
        return NULL;
    }
    return (Point *)mesh->vertices->data[index];
}

Surface *mesh_face_at(const Mesh *mesh, size_t index)
{
    if (!mesh || !mesh->faces || index >= (size_t)mesh->faces->len) {
        return NULL;
    }
    return (Surface *)mesh->faces->data[index];
}
