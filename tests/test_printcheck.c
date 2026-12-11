#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "printcheck/error_codes.h"
#include "printcheck/mesh.h"
#include "printcheck/mesh_analysis.h"
#include "printcheck/obj_io.h"
#include "printcheck/report.h"
#include "printcheck/stl_io.h"

static int failures;

static void check(const char *name, int passed)
{
    printf("%s: %s\n", name, passed ? "Pass" : "Fail");
    if (!passed) {
        failures++;
    }
}

static int write_ascii_tetrahedron(const char *filename)
{
    static const char contents[] =
        "solid tetrahedron\n"
        "facet normal 0 0 -1\n"
        "outer loop\n"
        "vertex 0 0 0\n"
        "vertex 0 1 0\n"
        "vertex 1 0 0\n"
        "endloop\n"
        "endfacet\n"
        "facet normal -1 0 0\n"
        "outer loop\n"
        "vertex 0 0 0\n"
        "vertex 0 0 1\n"
        "vertex 0 1 0\n"
        "endloop\n"
        "endfacet\n"
        "facet normal 0 -1 0\n"
        "outer loop\n"
        "vertex 0 0 0\n"
        "vertex 1 0 0\n"
        "vertex 0 0 1\n"
        "endloop\n"
        "endfacet\n"
        "facet normal 1 1 1\n"
        "outer loop\n"
        "vertex 1 0 0\n"
        "vertex 0 1 0\n"
        "vertex 0 0 1\n"
        "endloop\n"
        "endfacet\n"
        "endsolid tetrahedron\n";
    FILE *output = fopen(filename, "wb");
    int result;
    if (!output) {
        return 0;
    }
    result = fwrite(contents, 1, sizeof(contents) - 1, output) ==
             sizeof(contents) - 1;
    if (fclose(output) != 0) {
        result = 0;
    }
    return result;
}

static int write_binary_triangle(const char *filename, int truncated)
{
    unsigned char header[84] = {0};
    FILE *output;
    int i;
    static const float points[3][3] = {
        {0.0f, 0.0f, 0.0f},
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f}
    };
    memcpy(header, "solid binary despite header", 27);
    header[80] = 1;
    output = fopen(filename, "wb");
    if (!output) {
        return 0;
    }
    if (fwrite(header, 1, sizeof(header), output) != sizeof(header)) {
        fclose(output);
        return 0;
    }
    if (!truncated) {
        unsigned char record[50] = {0};
        for (i = 0; i < 9; i++) {
            uint32_t bits;
            memcpy(&bits, &points[i / 3][i % 3], sizeof(bits));
            record[12 + i * 4] = (unsigned char)(bits & 0xff);
            record[13 + i * 4] = (unsigned char)((bits >> 8) & 0xff);
            record[14 + i * 4] = (unsigned char)((bits >> 16) & 0xff);
            record[15 + i * 4] = (unsigned char)((bits >> 24) & 0xff);
        }
        if (fwrite(record, 1, sizeof(record), output) != sizeof(record)) {
            fclose(output);
            return 0;
        }
    }
    return fclose(output) == 0;
}

static int write_obj_quad(const char *filename)
{
    static const char contents[] =
        "o square\n"
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 1 1 0\n"
        "v 0 1 0\n"
        "vt 0 0\n"
        "vn 0 0 1\n"
        "f -4/1/1 -3/1/1 -2/1/1 -1/1/1\n";
    FILE *output = fopen(filename, "wb");
    int result;
    if (!output) {
        return 0;
    }
    result = fwrite(contents, 1, sizeof(contents) - 1, output) ==
             sizeof(contents) - 1;
    if (fclose(output) != 0) {
        result = 0;
    }
    return result;
}

static int test_ascii_tetrahedron(void)
{
    const char *filename = "printcheck_ascii_test.stl";
    const char *report_filename = "printcheck_report_test.json";
    Mesh *mesh;
    MeshAnalysis analysis;
    ReportOptions options = {1, 1240.0, 1, 25.0};
    FILE *report;
    char report_text[2048];
    char *field;
    double mass = 0.0;
    double cost = 0.0;
    int report_ok = 0;
    int passed = write_ascii_tetrahedron(filename);
    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) {
        remove(filename);
        return 0;
    }
    passed = passed && stl_read_file(filename, mesh) == SUCCESS &&
             mesh_analyze(mesh, &analysis) == SUCCESS &&
             analysis.vertex_count == 4 && analysis.face_count == 4 &&
             analysis.duplicate_vertices_merged == 8 &&
             analysis.boundary_edges == 0 &&
             analysis.nonmanifold_edges == 0 &&
             analysis.inconsistent_edges == 0 &&
             analysis.connected_components == 1 &&
             analysis.volume_reliable &&
             fabs(analysis.enclosed_volume - 1.0 / 6.0) < 1e-12;
    report = fopen(report_filename, "w+b");
    if (passed && report &&
        report_write(report, filename, mesh, &analysis, &options, 1)) {
        rewind(report);
        if (fgets(report_text, sizeof(report_text), report)) {
            field = strstr(report_text, "\"material_mass_kg\":");
            if (field) {
                mass = strtod(field + strlen("\"material_mass_kg\":"), NULL);
            }
            field = strstr(report_text, "\"material_cost\":");
            if (field) {
                cost = strtod(field + strlen("\"material_cost\":"), NULL);
            }
            report_ok = fabs(mass - (1.0 / 6.0) * 1e-9 * 1240.0) < 1e-18 &&
                        fabs(cost - mass * 25.0) < 1e-18;
        }
    }
    if (report) {
        fclose(report);
    }
    passed = passed && report_ok;
    mesh_free(mesh);
    remove(filename);
    remove(report_filename);
    return passed;
}

static int test_binary_stl_with_solid_header(void)
{
    const char *filename = "printcheck_binary_test.stl";
    Mesh *mesh;
    MeshAnalysis analysis;
    int passed = write_binary_triangle(filename, 0);
    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) {
        remove(filename);
        return 0;
    }
    passed = passed && stl_read_file(filename, mesh) == SUCCESS &&
             mesh_analyze(mesh, &analysis) == SUCCESS &&
             analysis.vertex_count == 3 && analysis.face_count == 1 &&
             fabs(analysis.surface_area - 0.5) < 1e-12 &&
             analysis.boundary_edges == 3 &&
             !analysis.volume_reliable;
    mesh_free(mesh);
    remove(filename);
    return passed;
}

static int test_obj_quad_and_negative_indices(void)
{
    const char *filename = "printcheck_obj_test.obj";
    Mesh *mesh;
    MeshAnalysis analysis;
    int passed = write_obj_quad(filename);
    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) {
        remove(filename);
        return 0;
    }
    passed = passed && obj_read_file(filename, mesh) == SUCCESS &&
             mesh_analyze(mesh, &analysis) == SUCCESS &&
             analysis.vertex_count == 4 && analysis.face_count == 2 &&
             fabs(analysis.surface_area - 1.0) < 1e-12 &&
             analysis.boundary_edges == 4 &&
             analysis.connected_components == 1;
    mesh_free(mesh);
    remove(filename);
    return passed;
}

static int test_obj_invalid_vertex_index(void)
{
    const char *filename = "printcheck_invalid_test.obj";
    static const char contents[] =
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n"
        "f 1 2 4\n";
    FILE *output = fopen(filename, "wb");
    Mesh *mesh;
    int passed;
    if (!output) {
        return 0;
    }
    passed = fwrite(contents, 1, sizeof(contents) - 1, output) ==
             sizeof(contents) - 1;
    if (fclose(output) != 0) {
        passed = 0;
    }
    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) {
        remove(filename);
        return 0;
    }
    passed = passed && obj_read_file(filename, mesh) == CONVERSION_ERROR;
    mesh_free(mesh);
    remove(filename);
    return passed;
}

static int test_truncated_binary_stl(void)
{
    const char *filename = "printcheck_truncated_test.stl";
    Mesh *mesh;
    int passed = write_binary_triangle(filename, 1);
    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) {
        remove(filename);
        return 0;
    }
    passed = passed && stl_read_file(filename, mesh) == CONVERSION_ERROR;
    mesh_free(mesh);
    remove(filename);
    return passed;
}

static int test_grid_vertex_merging(void)
{
    Mesh *mesh = mesh_new("mm", 0.001, 0.01);
    MeshAnalysis analysis;
    double first[3][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    double second[3][3] = {{0.004, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    int passed;
    if (!mesh) {
        return 0;
    }
    passed = mesh_add_triangle(mesh, first) == SUCCESS &&
             mesh_add_triangle(mesh, second) == SUCCESS &&
             mesh_analyze(mesh, &analysis) == SUCCESS &&
             analysis.vertex_count == 3 &&
             analysis.duplicate_vertices_merged == 3 &&
             analysis.duplicate_faces == 1;
    mesh_free(mesh);
    return passed;
}

static int test_topology_validation(void)
{
    double triangle_a[3][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    double triangle_b[3][3] = {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}};
    double triangle_c[3][3] = {{1, 0, 0}, {0, 0, 0}, {0, -1, 0}};
    double disconnected[3][3] = {{4, 0, 0}, {5, 0, 0}, {4, 1, 0}};
    double degenerate[3][3] = {{8, 0, 0}, {9, 0, 0}, {10, 0, 0}};
    MeshAnalysis analysis;
    Mesh *mesh;
    int passed = 1;

    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) return 0;
    passed = passed && mesh_add_triangle(mesh, triangle_a) == SUCCESS &&
             mesh_add_triangle(mesh, triangle_b) == SUCCESS &&
             mesh_analyze(mesh, &analysis) == SUCCESS &&
             analysis.inconsistent_edges == 1;
    mesh_free(mesh);

    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) return 0;
    passed = passed && mesh_add_triangle(mesh, triangle_a) == SUCCESS &&
             mesh_add_triangle(mesh, triangle_c) == SUCCESS &&
             mesh_add_triangle(mesh, triangle_b) == SUCCESS &&
             mesh_analyze(mesh, &analysis) == SUCCESS &&
             analysis.nonmanifold_edges == 1;
    mesh_free(mesh);

    mesh = mesh_new("mm", 0.001, 0.0);
    if (!mesh) return 0;
    passed = passed && mesh_add_triangle(mesh, triangle_a) == SUCCESS &&
             mesh_add_triangle(mesh, disconnected) == SUCCESS &&
             mesh_add_triangle(mesh, degenerate) == SUCCESS &&
             mesh_analyze(mesh, &analysis) == SUCCESS &&
             analysis.connected_components == 3 &&
             analysis.degenerate_faces == 1;
    mesh_free(mesh);
    return passed;
}

int main(void)
{
    check("ascii_tetrahedron_metrics", test_ascii_tetrahedron());
    check("binary_stl_detection_and_open_mesh", test_binary_stl_with_solid_header());
    check("obj_quad_and_negative_indices", test_obj_quad_and_negative_indices());
    check("obj_invalid_vertex_index", test_obj_invalid_vertex_index());
    check("truncated_binary_stl", test_truncated_binary_stl());
    check("grid_based_vertex_merging", test_grid_vertex_merging());
    check("mesh_topology_validation", test_topology_validation());
    return failures == 0 ? 0 : 1;
}
