#include "printcheck/mesh_analysis.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "printcheck/error_codes.h"
#include "printcheck/vectors.h"

typedef struct FaceKey {
    int a;
    int b;
    int c;
} FaceKey;

typedef struct MeshEdge {
    int low;
    int high;
    int direction;
} MeshEdge;

static int compare_ints(int left, int right)
{
    return left < right ? -1 : left > right ? 1 : 0;
}

static int compare_face_keys(const void *left, const void *right)
{
    const FaceKey *a = (const FaceKey *)left;
    const FaceKey *b = (const FaceKey *)right;
    int result = compare_ints(a->a, b->a);
    if (result == 0) result = compare_ints(a->b, b->b);
    if (result == 0) result = compare_ints(a->c, b->c);
    return result;
}

static int compare_edges(const void *left, const void *right)
{
    const MeshEdge *a = (const MeshEdge *)left;
    const MeshEdge *b = (const MeshEdge *)right;
    int result = compare_ints(a->low, b->low);
    if (result == 0) result = compare_ints(a->high, b->high);
    return result;
}

static int find_root(int *parents, int vertex)
{
    int root = vertex;
    while (parents[root] != root) {
        root = parents[root];
    }
    while (parents[vertex] != vertex) {
        int next = parents[vertex];
        parents[vertex] = root;
        vertex = next;
    }
    return root;
}

static void join_components(int *parents, unsigned char *ranks,
                            int first, int second)
{
    int first_root = find_root(parents, first);
    int second_root = find_root(parents, second);
    if (first_root == second_root) {
        return;
    }
    if (ranks[first_root] < ranks[second_root]) {
        parents[first_root] = second_root;
    } else if (ranks[first_root] > ranks[second_root]) {
        parents[second_root] = first_root;
    } else {
        parents[second_root] = first_root;
        ranks[first_root]++;
    }
}

static int valid_vertex_id(const Mesh *mesh, Point *point)
{
    return point && point->entity.id > 0 &&
           (size_t)point->entity.id <= mesh_vertex_count(mesh) &&
           mesh_vertex_at(mesh, (size_t)point->entity.id - 1) == point;
}

static void sort_face_vertex_ids(FaceKey *key, int a, int b, int c)
{
    int temporary;
    if (a > b) { temporary = a; a = b; b = temporary; }
    if (b > c) { temporary = b; b = c; c = temporary; }
    if (a > b) { temporary = a; a = b; b = temporary; }
    key->a = a;
    key->b = b;
    key->c = c;
}

int mesh_analyze(const Mesh *mesh, MeshAnalysis *analysis)
{
    size_t vertex_count, face_count, edge_count, i;
    FaceKey *face_keys = NULL;
    MeshEdge *edges = NULL;
    int *parents = NULL;
    unsigned char *ranks = NULL;
    long double *component_volumes = NULL;
    int result = MEMORY_ALLOCATION_ERROR;
    int metric_error = 0;
    long double total_volume = 0.0L;

    if (!mesh || !analysis) {
        return CONVERSION_ERROR;
    }
    vertex_count = mesh_vertex_count(mesh);
    face_count = mesh_face_count(mesh);
    if (!vertex_count || !face_count ||
        face_count > SIZE_MAX / 3 ||
        face_count > SIZE_MAX / sizeof(*face_keys) ||
        face_count * 3 > SIZE_MAX / sizeof(*edges) ||
        vertex_count > SIZE_MAX / sizeof(*parents) ||
        vertex_count > SIZE_MAX / sizeof(*component_volumes)) {
        return CONVERSION_ERROR;
    }

    memset(analysis, 0, sizeof(*analysis));
    analysis->vertex_count = vertex_count;
    analysis->face_count = face_count;
    analysis->raw_vertex_count = mesh->raw_vertex_count;
    analysis->duplicate_vertices_merged =
        mesh->raw_vertex_count >= vertex_count ?
        mesh->raw_vertex_count - vertex_count : 0;

    face_keys = (FaceKey *)malloc(face_count * sizeof(*face_keys));
    edges = (MeshEdge *)malloc(face_count * 3 * sizeof(*edges));
    parents = (int *)malloc(vertex_count * sizeof(*parents));
    ranks = (unsigned char *)calloc(vertex_count, sizeof(*ranks));
    component_volumes = (long double *)calloc(vertex_count,
                                               sizeof(*component_volumes));
    if (!face_keys || !edges || !parents || !ranks || !component_volumes) {
        goto cleanup;
    }
    for (i = 0; i < vertex_count; i++) {
        Point *point = mesh_vertex_at(mesh, i);
        if (!point || !isfinite(point->x) || !isfinite(point->y) ||
            !isfinite(point->z)) {
            result = CONVERSION_ERROR;
            goto cleanup;
        }
        parents[i] = (int)i;
        if (i == 0) {
            analysis->minimum[0] = analysis->maximum[0] = point->x;
            analysis->minimum[1] = analysis->maximum[1] = point->y;
            analysis->minimum[2] = analysis->maximum[2] = point->z;
        } else {
            double coordinate[3] = {point->x, point->y, point->z};
            int axis;
            for (axis = 0; axis < 3; axis++) {
                if (coordinate[axis] < analysis->minimum[axis]) {
                    analysis->minimum[axis] = coordinate[axis];
                }
                if (coordinate[axis] > analysis->maximum[axis]) {
                    analysis->maximum[axis] = coordinate[axis];
                }
            }
        }
    }
    for (i = 0; i < 3; i++) {
        analysis->dimensions[i] = analysis->maximum[i] - analysis->minimum[i];
        if (!isfinite(analysis->dimensions[i])) {
            metric_error = 1;
        }
    }

    edge_count = 0;
    for (i = 0; i < face_count; i++) {
        Surface *face = mesh_face_at(mesh, i);
        Point *points[3];
        int ids[3];
        double p0[3], p1[3], p2[3];
        double area;
        int edge;
        if (!face) {
            result = CONVERSION_ERROR;
            goto cleanup;
        }
        for (edge = 0; edge < 3; edge++) {
            points[edge] = face->points.point[edge];
            if (!valid_vertex_id(mesh, points[edge])) {
                result = CONVERSION_ERROR;
                goto cleanup;
            }
            ids[edge] = points[edge]->entity.id;
        }
        sort_face_vertex_ids(&face_keys[i], ids[0], ids[1], ids[2]);
        if (ids[0] == ids[1] || ids[1] == ids[2] || ids[2] == ids[0]) {
            analysis->degenerate_faces++;
        }
        p0[0] = points[0]->x; p0[1] = points[0]->y; p0[2] = points[0]->z;
        p1[0] = points[1]->x; p1[1] = points[1]->y; p1[2] = points[1]->z;
        p2[0] = points[2]->x; p2[1] = points[2]->y; p2[2] = points[2]->z;
        area = triangle_area(p0, p1, p2);
        if (!isfinite(area)) {
            metric_error = 1;
        } else if (area <= 0.0) {
            analysis->degenerate_faces++;
        } else if (analysis->surface_area <= DBL_MAX - area) {
            analysis->surface_area += area;
        } else {
            metric_error = 1;
        }
        for (edge = 0; edge < 3; edge++) {
            int from = ids[edge];
            int to = ids[(edge + 1) % 3];
            MeshEdge *mesh_edge = &edges[edge_count++];
            mesh_edge->low = from < to ? from : to;
            mesh_edge->high = from < to ? to : from;
            mesh_edge->direction = from < to ? 1 : -1;
        }
        join_components(parents, ranks, ids[0] - 1, ids[1] - 1);
        join_components(parents, ranks, ids[1] - 1, ids[2] - 1);
    }

    qsort(face_keys, face_count, sizeof(*face_keys), compare_face_keys);
    for (i = 1; i < face_count; i++) {
        if (compare_face_keys(&face_keys[i - 1], &face_keys[i]) == 0) {
            analysis->duplicate_faces++;
        }
    }

    qsort(edges, edge_count, sizeof(*edges), compare_edges);
    for (i = 0; i < edge_count;) {
        size_t end = i + 1;
        while (end < edge_count &&
               edges[end].low == edges[i].low &&
               edges[end].high == edges[i].high) {
            end++;
        }
        if (end - i == 1) {
            analysis->boundary_edges++;
        } else if (end - i > 2) {
            analysis->nonmanifold_edges++;
        } else if (edges[i].direction == edges[i + 1].direction) {
            analysis->inconsistent_edges++;
        }
        i = end;
    }

    for (i = 0; i < vertex_count; i++) {
        if (find_root(parents, (int)i) == (int)i) {
            analysis->connected_components++;
        }
    }
    for (i = 0; i < face_count; i++) {
        Surface *face = mesh_face_at(mesh, i);
        int root = find_root(parents, face->points.point[0]->entity.id - 1);
        Point *origin = mesh_vertex_at(mesh, (size_t)root);
        Point *a = face->points.point[0];
        Point *b = face->points.point[1];
        Point *c = face->points.point[2];
        long double ax = (long double)a->x - origin->x;
        long double ay = (long double)a->y - origin->y;
        long double az = (long double)a->z - origin->z;
        long double bx = (long double)b->x - origin->x;
        long double by = (long double)b->y - origin->y;
        long double bz = (long double)b->z - origin->z;
        long double cx = (long double)c->x - origin->x;
        long double cy = (long double)c->y - origin->y;
        long double cz = (long double)c->z - origin->z;
        component_volumes[root] +=
            (ax * (by * cz - bz * cy) +
             ay * (bz * cx - bx * cz) +
             az * (bx * cy - by * cx)) / 6.0L;
    }
    for (i = 0; i < vertex_count; i++) {
        if (parents[i] == (int)i) {
            long double volume = component_volumes[i];
            total_volume += volume < 0.0L ? -volume : volume;
        }
    }
    if (total_volume <= DBL_MAX && total_volume >= 0.0L) {
        analysis->enclosed_volume = (double)total_volume;
    } else {
        metric_error = 1;
    }
    analysis->volume_reliable =
        !metric_error &&
        analysis->degenerate_faces == 0 &&
        analysis->duplicate_faces == 0 &&
        analysis->boundary_edges == 0 &&
        analysis->nonmanifold_edges == 0 &&
        analysis->inconsistent_edges == 0 &&
        analysis->enclosed_volume > 0.0;
    result = metric_error ? CONVERSION_ERROR : SUCCESS;

cleanup:
    free(face_keys);
    free(edges);
    free(parents);
    free(ranks);
    free(component_volumes);
    return result;
}
