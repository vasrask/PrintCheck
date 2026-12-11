#include "printcheck/report.h"

#include <float.h>
#include <math.h>
#include <stdint.h>

static int has_validation_issues(const MeshAnalysis *analysis)
{
    return analysis->duplicate_faces != 0 ||
           analysis->degenerate_faces != 0 ||
           analysis->boundary_edges != 0 ||
           analysis->nonmanifold_edges != 0 ||
           analysis->inconsistent_edges != 0 ||
           analysis->connected_components != 1;
}

static void write_json_string(FILE *output, const char *text)
{
    const unsigned char *cursor = (const unsigned char *)text;
    fputc('"', output);
    while (*cursor) {
        switch (*cursor) {
        case '"': fputs("\\\"", output); break;
        case '\\': fputs("\\\\", output); break;
        case '\b': fputs("\\b", output); break;
        case '\f': fputs("\\f", output); break;
        case '\n': fputs("\\n", output); break;
        case '\r': fputs("\\r", output); break;
        case '\t': fputs("\\t", output); break;
        default:
            if (*cursor < 0x20) {
                fprintf(output, "\\u%04x", (unsigned int)*cursor);
            } else {
                fputc(*cursor, output);
            }
        }
        cursor++;
    }
    fputc('"', output);
}

static int calculate_material_estimates(const Mesh *mesh,
                                        const MeshAnalysis *analysis,
                                        const ReportOptions *options,
                                        double *mass, double *cost)
{
    long double meters_per_unit = mesh->meters_per_unit;
    long double volume_m3;
    long double estimated_mass;
    long double estimated_cost;
    if (!analysis->volume_reliable || !options->has_density) {
        return 0;
    }
    volume_m3 = (long double)analysis->enclosed_volume *
                meters_per_unit * meters_per_unit * meters_per_unit;
    estimated_mass = volume_m3 * options->density_kg_per_m3;
    if (!isfinite((double)estimated_mass) || estimated_mass < 0.0L ||
        estimated_mass > DBL_MAX) {
        return 0;
    }
    *mass = (double)estimated_mass;
    if (!options->has_cost_per_kg) {
        return 1;
    }
    estimated_cost = estimated_mass * options->cost_per_kg;
    if (!isfinite((double)estimated_cost) || estimated_cost < 0.0L ||
        estimated_cost > DBL_MAX) {
        return 1;
    }
    *cost = (double)estimated_cost;
    return 2;
}

static int write_json(FILE *output, const char *filename, const Mesh *mesh,
                      const MeshAnalysis *analysis,
                      const ReportOptions *options)
{
    double mass = 0.0, cost = 0.0;
    int estimate_level = calculate_material_estimates(mesh, analysis, options,
                                                       &mass, &cost);
    fputs("{\"file\":", output);
    write_json_string(output, filename);
    fputs(",\"units\":", output);
    write_json_string(output, mesh->unit_name);
    fprintf(output,
            ",\"vertices\":%lu,\"faces\":%lu,"
            "\"merged_vertex_occurrences\":%lu,"
            "\"surface_area\":%.17g,"
            "\"bounding_box\":{\"min\":[%.17g,%.17g,%.17g],"
            "\"max\":[%.17g,%.17g,%.17g]},"
            "\"dimensions\":[%.17g,%.17g,%.17g],"
            "\"enclosed_volume\":",
            (unsigned long)analysis->vertex_count,
            (unsigned long)analysis->face_count,
            (unsigned long)analysis->duplicate_vertices_merged,
            analysis->surface_area,
            analysis->minimum[0], analysis->minimum[1], analysis->minimum[2],
            analysis->maximum[0], analysis->maximum[1], analysis->maximum[2],
            analysis->dimensions[0], analysis->dimensions[1],
            analysis->dimensions[2]);
    if (analysis->volume_reliable) {
        fprintf(output, "%.17g", analysis->enclosed_volume);
    } else {
        fputs("null", output);
    }
    fprintf(output,
            ",\"volume_reliable\":%s,"
            "\"validation\":{\"duplicate_faces\":%lu,"
            "\"degenerate_faces\":%lu,\"boundary_edges\":%lu,"
            "\"nonmanifold_edges\":%lu,\"inconsistent_edges\":%lu,"
            "\"connected_components\":%lu,\"has_issues\":%s},"
            "\"material_mass_kg\":",
            analysis->volume_reliable ? "true" : "false",
            (unsigned long)analysis->duplicate_faces,
            (unsigned long)analysis->degenerate_faces,
            (unsigned long)analysis->boundary_edges,
            (unsigned long)analysis->nonmanifold_edges,
            (unsigned long)analysis->inconsistent_edges,
            (unsigned long)analysis->connected_components,
            has_validation_issues(analysis) ? "true" : "false");
    if (estimate_level >= 1) {
        fprintf(output, "%.17g", mass);
    } else {
        fputs("null", output);
    }
    fputs(",\"material_cost\":", output);
    if (estimate_level == 2) {
        fprintf(output, "%.17g", cost);
    } else {
        fputs("null", output);
    }
    fputs(",\"material_cost_basis\":\"solid volume x density x price per kg\"}\n",
          output);
    return ferror(output) ? 0 : 1;
}

static int write_text(FILE *output, const char *filename, const Mesh *mesh,
                      const MeshAnalysis *analysis,
                      const ReportOptions *options)
{
    double mass = 0.0, cost = 0.0;
    int estimate_level = calculate_material_estimates(mesh, analysis, options,
                                                       &mass, &cost);
    fprintf(output, "PrintCheck report: %s\n", filename);
    fprintf(output, "Units: %s\n", mesh->unit_name);
    fprintf(output, "Vertices: %lu (merged face-corner occurrences: %lu)\n",
            (unsigned long)analysis->vertex_count,
            (unsigned long)analysis->duplicate_vertices_merged);
    fprintf(output, "Faces: %lu\n", (unsigned long)analysis->face_count);
    fprintf(output, "Surface area: %.9g %s^2\n",
            analysis->surface_area, mesh->unit_name);
    fprintf(output, "Bounding box: [%.9g, %.9g, %.9g] to "
                    "[%.9g, %.9g, %.9g] %s\n",
            analysis->minimum[0], analysis->minimum[1], analysis->minimum[2],
            analysis->maximum[0], analysis->maximum[1], analysis->maximum[2],
            mesh->unit_name);
    fprintf(output, "Dimensions: %.9g x %.9g x %.9g %s\n",
            analysis->dimensions[0], analysis->dimensions[1],
            analysis->dimensions[2], mesh->unit_name);
    if (analysis->volume_reliable) {
        fprintf(output, "Enclosed volume: %.9g %s^3\n",
                analysis->enclosed_volume, mesh->unit_name);
    } else {
        fprintf(output, "Enclosed volume: unavailable (mesh is not a valid "
                        "closed, consistently oriented surface)\n");
    }
    fprintf(output, "Validation: %s\n",
            has_validation_issues(analysis) ? "issues found" : "no issues found");
    fprintf(output, "  Duplicate faces: %lu\n",
            (unsigned long)analysis->duplicate_faces);
    fprintf(output, "  Degenerate faces: %lu\n",
            (unsigned long)analysis->degenerate_faces);
    fprintf(output, "  Boundary edges: %lu\n",
            (unsigned long)analysis->boundary_edges);
    fprintf(output, "  Non-manifold edges: %lu\n",
            (unsigned long)analysis->nonmanifold_edges);
    fprintf(output, "  Inconsistent edge orientations: %lu\n",
            (unsigned long)analysis->inconsistent_edges);
    fprintf(output, "  Connected components: %lu\n",
            (unsigned long)analysis->connected_components);
    if (estimate_level >= 1) {
        fprintf(output, "Theoretical solid material mass: %.9g kg\n", mass);
        if (estimate_level == 2) {
            fprintf(output, "Material-only cost estimate: %.9g "
                            "(price units; excludes print process costs)\n",
                    cost);
        }
        fputs("Material estimate assumes a fully solid model; it does not "
              "account for infill, supports, waste, or slicer settings.\n",
              output);
    } else if (options->has_density) {
        fputs("Material mass/cost unavailable because enclosed volume is "
              "not reliable or the estimate overflowed.\n", output);
    }
    return ferror(output) ? 0 : 1;
}

int report_write(FILE *output, const char *filename, const Mesh *mesh,
                 const MeshAnalysis *analysis, const ReportOptions *options,
                 int json)
{
    if (!output || !filename || !mesh || !analysis || !options) {
        return 0;
    }
    return json ? write_json(output, filename, mesh, analysis, options) :
                  write_text(output, filename, mesh, analysis, options);
}
