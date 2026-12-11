#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "printcheck/error_codes.h"
#include "printcheck/mesh.h"
#include "printcheck/mesh_analysis.h"
#include "printcheck/obj_io.h"
#include "printcheck/report.h"
#include "printcheck/stl_io.h"

static void print_usage(FILE *output)
{
    fputs("Usage: printcheck [options] <model.stl|model.obj> [...]\n"
          "Options:\n"
          "  --units mm|cm|m|in       Input units (default: mm)\n"
          "  --merge-tolerance value  Merge vertices on a coordinate grid\n"
          "  --density kg/m3          Material density for mass estimates\n"
          "  --cost-per-kg value      Material price per kg (requires --density)\n"
          "  --list file              Read input paths, one per line\n"
          "  --json                   Emit a JSON array to standard output\n"
          "  --help                   Show this help\n",
          output);
}

static int parse_number(const char *text, double *value)
{
    char *end;
    errno = 0;
    *value = strtod(text, &end);
    return errno == 0 && end != text && *end == '\0' && isfinite(*value);
}

static int set_units(const char *name, const char **unit_name,
                     double *meters_per_unit)
{
    if (strcmp(name, "mm") == 0) {
        *unit_name = "mm";
        *meters_per_unit = 0.001;
    } else if (strcmp(name, "cm") == 0) {
        *unit_name = "cm";
        *meters_per_unit = 0.01;
    } else if (strcmp(name, "m") == 0) {
        *unit_name = "m";
        *meters_per_unit = 1.0;
    } else if (strcmp(name, "in") == 0) {
        *unit_name = "in";
        *meters_per_unit = 0.0254;
    } else {
        return 0;
    }
    return 1;
}

static int input_format(const char *path)
{
    const char *extension = strrchr(path, '.');
    if (!extension || strlen(extension) != 4) {
        return 0;
    }
    if (tolower((unsigned char)extension[1]) == 's' &&
        tolower((unsigned char)extension[2]) == 't' &&
        tolower((unsigned char)extension[3]) == 'l') {
        return 1;
    }
    if (tolower((unsigned char)extension[1]) == 'o' &&
        tolower((unsigned char)extension[2]) == 'b' &&
        tolower((unsigned char)extension[3]) == 'j') {
        return 2;
    }
    return 0;
}

static int has_issues(const MeshAnalysis *analysis)
{
    return analysis->duplicate_faces != 0 ||
           analysis->degenerate_faces != 0 ||
           analysis->boundary_edges != 0 ||
           analysis->nonmanifold_edges != 0 ||
           analysis->inconsistent_edges != 0 ||
           analysis->connected_components != 1;
}

static const char *read_error_text(int result)
{
    if (result == FILE_ACCESS_ERROR) return "could not read input file";
    if (result == MEMORY_ALLOCATION_ERROR) return "memory allocation failed";
    if (result == CONVERSION_ERROR) return "invalid or unsupported mesh data";
    return "mesh input processing failed";
}

static void write_json_failure(const char *filename, const char *message)
{
    const unsigned char *cursor = (const unsigned char *)filename;
    fputs("{\"file\":\"", stdout);
    while (*cursor) {
        if (*cursor == '"' || *cursor == '\\') {
            fputc('\\', stdout);
            fputc(*cursor, stdout);
        } else if (*cursor >= 0x20) {
            fputc(*cursor, stdout);
        }
        cursor++;
    }
    fprintf(stdout, "\",\"error\":\"%s\"}\n", message);
}

static int process_file(const char *filename, const char *unit_name,
                        double meters_per_unit, double merge_tolerance,
                        const ReportOptions *options, int json)
{
    Mesh *mesh;
    MeshAnalysis analysis;
    int format = input_format(filename);
    int result;
    if (!format) {
        if (json) {
            write_json_failure(filename, "expected an .stl or .obj file");
        } else {
            fprintf(stderr, "%s: expected an .stl or .obj file\n", filename);
        }
        return 1;
    }
    mesh = mesh_new(unit_name, meters_per_unit, merge_tolerance);
    if (!mesh) {
        if (json) {
            write_json_failure(filename, "could not allocate mesh");
        } else {
            fprintf(stderr, "%s: could not allocate mesh\n", filename);
        }
        return 1;
    }
    result = format == 1 ? stl_read_file(filename, mesh) :
                           obj_read_file(filename, mesh);
    if (result != SUCCESS) {
        if (json) {
            write_json_failure(filename, read_error_text(result));
        } else {
            fprintf(stderr, "%s: %s\n", filename, read_error_text(result));
        }
        mesh_free(mesh);
        return 1;
    }
    result = mesh_analyze(mesh, &analysis);
    if (result != SUCCESS) {
        if (json) {
            write_json_failure(filename, "mesh analysis failed");
        } else {
            fprintf(stderr, "%s: mesh analysis failed\n", filename);
        }
        mesh_free(mesh);
        return 1;
    }
    if (!report_write(stdout, filename, mesh, &analysis, options, json)) {
        fprintf(stderr, "%s: failed to write report\n", filename);
        mesh_free(mesh);
        return 1;
    }
    result = has_issues(&analysis);
    mesh_free(mesh);
    return result;
}

static void free_files(char **files, int file_count)
{
    int i;
    for (i = 0; i < file_count; i++) {
        free(files[i]);
    }
    free(files);
}

static int append_file(char ***files, int *file_count, int *file_capacity,
                       const char *path)
{
    char **new_files;
    char *copy;
    size_t length = strlen(path) + 1;
    if (*file_count == *file_capacity) {
        int new_capacity;
        if (*file_capacity > INT_MAX / 2) {
            return 0;
        }
        new_capacity = *file_capacity ? *file_capacity * 2 : 8;
        if ((size_t)new_capacity > SIZE_MAX / sizeof(**files)) return 0;
        new_files = (char **)realloc(*files,
                                     (size_t)new_capacity * sizeof(**files));
        if (!new_files) {
            return 0;
        }
        *files = new_files;
        *file_capacity = new_capacity;
    }
    copy = (char *)malloc(length);
    if (!copy) {
        return 0;
    }
    memcpy(copy, path, length);
    (*files)[(*file_count)++] = copy;
    return 1;
}

static int append_file_list(char ***files, int *file_count, int *file_capacity,
                            const char *list_path)
{
    FILE *input = fopen(list_path, "r");
    char line[4096];
    unsigned long line_number = 0;
    if (!input) {
        fprintf(stderr, "%s: could not open file list\n", list_path);
        return 0;
    }
    while (fgets(line, sizeof(line), input)) {
        char *start;
        char *end;
        int character;
        line_number++;
        if (!strchr(line, '\n') && !feof(input)) {
            while ((character = fgetc(input)) != '\n' && character != EOF) {
            }
            fprintf(stderr, "%s:%lu: path exceeds the line limit\n",
                    list_path, line_number);
            fclose(input);
            return 0;
        }
        start = line;
        while (*start && isspace((unsigned char)*start)) {
            start++;
        }
        end = start + strlen(start);
        while (end > start && isspace((unsigned char)end[-1])) {
            *--end = '\0';
        }
        if (*start == '\0' || *start == '#') {
            continue;
        }
        if (!append_file(files, file_count, file_capacity, start)) {
            fclose(input);
            return 0;
        }
    }
    if (ferror(input)) {
        fprintf(stderr, "%s: failed while reading file list\n", list_path);
        fclose(input);
        return 0;
    }
    return fclose(input) == 0;
}

int main(int argc, char *argv[])
{
    const char *unit_name = "mm";
    double meters_per_unit = 0.001;
    double merge_tolerance = 0.0;
    ReportOptions options = {0, 0.0, 0, 0.0};
    char **files = NULL;
    int file_count = 0;
    int file_capacity = 0;
    int json = 0;
    int end_options = 0;
    int any_failure = 0;
    int i;

    for (i = 1; i < argc; i++) {
        if (!end_options && strcmp(argv[i], "--") == 0) {
            end_options = 1;
        } else if (!end_options && strcmp(argv[i], "--help") == 0) {
            print_usage(stdout);
            free_files(files, file_count);
            return 0;
        } else if (!end_options && strcmp(argv[i], "--json") == 0) {
            json = 1;
        } else if (!end_options && strcmp(argv[i], "--units") == 0) {
            if (++i >= argc || !set_units(argv[i], &unit_name,
                                          &meters_per_unit)) {
                fputs("--units must be one of mm, cm, m, or in.\n", stderr);
                free_files(files, file_count);
                return 2;
            }
        } else if (!end_options && strcmp(argv[i], "--list") == 0) {
            if (++i >= argc ||
                !append_file_list(&files, &file_count, &file_capacity,
                                  argv[i])) {
                fputs("--list requires a readable file of input paths.\n",
                      stderr);
                free_files(files, file_count);
                return 2;
            }
        } else if (!end_options &&
                   (strcmp(argv[i], "--merge-tolerance") == 0 ||
                    strcmp(argv[i], "--density") == 0 ||
                    strcmp(argv[i], "--cost-per-kg") == 0)) {
            const char *option = argv[i];
            double value;
            if (++i >= argc || !parse_number(argv[i], &value)) {
                fprintf(stderr, "%s requires a finite numeric value.\n", option);
                free_files(files, file_count);
                return 2;
            }
            if (strcmp(option, "--merge-tolerance") == 0) {
                if (value < 0.0) {
                    fputs("--merge-tolerance must not be negative.\n", stderr);
                    free_files(files, file_count);
                    return 2;
                }
                merge_tolerance = value;
            } else if (strcmp(option, "--density") == 0) {
                if (value <= 0.0) {
                    fputs("--density must be greater than zero.\n", stderr);
                    free_files(files, file_count);
                    return 2;
                }
                options.has_density = 1;
                options.density_kg_per_m3 = value;
            } else {
                if (value < 0.0) {
                    fputs("--cost-per-kg must not be negative.\n", stderr);
                    free_files(files, file_count);
                    return 2;
                }
                options.has_cost_per_kg = 1;
                options.cost_per_kg = value;
            }
        } else if (!end_options && argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(stderr);
            free_files(files, file_count);
            return 2;
        } else {
            if (!append_file(&files, &file_count, &file_capacity, argv[i])) {
                fputs("Could not allocate input file list.\n", stderr);
                free_files(files, file_count);
                return 1;
            }
        }
    }
    if (options.has_cost_per_kg && !options.has_density) {
        fputs("--cost-per-kg requires --density.\n", stderr);
        free_files(files, file_count);
        return 2;
    }
    if (file_count == 0) {
        print_usage(stderr);
        free_files(files, file_count);
        return 2;
    }
    if (json) {
        fputs("[\n", stdout);
    }
    for (i = 0; i < file_count; i++) {
        if (json && i != 0) {
            fputs(",\n", stdout);
        }
        if (process_file(files[i], unit_name, meters_per_unit,
                         merge_tolerance, &options, json)) {
            any_failure = 1;
        }
    }
    if (json) {
        fputs("]\n", stdout);
    }
    free_files(files, file_count);
    return any_failure;
}
