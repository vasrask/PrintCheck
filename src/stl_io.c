#include "printcheck/stl_io.h"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <sys/stat.h>
#else
#include <sys/stat.h>
#endif

#include "printcheck/error_codes.h"

#define STL_LINE_SIZE 4096

static int get_file_size(const char *filename, uint64_t *size)
{
#ifdef _WIN32
    struct _stat64 info;
    if (_stat64(filename, &info) != 0 || info.st_size < 0) {
#else
    struct stat info;
    if (stat(filename, &info) != 0 || info.st_size < 0) {
#endif
        return 0;
    }
    *size = (uint64_t)info.st_size;
    return 1;
}

static uint32_t read_u32_le(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static double read_f32_le(const unsigned char *bytes)
{
    uint32_t bits = read_u32_le(bytes);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return (double)value;
}

static int add_triangle(Mesh *mesh, const double coordinates[3][3],
                        uint64_t triangle_number)
{
    int result = mesh_add_triangle(mesh, coordinates);
    if (result != SUCCESS) {
        fprintf(stderr, "STL triangle %llu could not be stored.\n",
                (unsigned long long)triangle_number);
    }
    return result;
}

static int read_binary_stl(FILE *input, Mesh *mesh, uint32_t triangle_count)
{
    unsigned char header[84];
    unsigned char record[50];
    uint32_t triangle;
    if (fseek(input, 0, SEEK_SET) != 0 ||
        fread(header, 1, sizeof(header), input) != sizeof(header)) {
        return CONVERSION_ERROR;
    }
    if (triangle_count == 0 || (uint64_t)triangle_count > (uint64_t)INT_MAX) {
        fprintf(stderr, "Binary STL has an unsupported triangle count.\n");
        return CONVERSION_ERROR;
    }
    for (triangle = 0; triangle < triangle_count; triangle++) {
        double coordinates[3][3];
        int vertex;
        if (fread(record, 1, sizeof(record), input) != sizeof(record)) {
            fprintf(stderr, "Binary STL is truncated at triangle %u.\n",
                    (unsigned int)(triangle + 1));
            return CONVERSION_ERROR;
        }
        for (vertex = 0; vertex < 3; vertex++) {
            int axis;
            for (axis = 0; axis < 3; axis++) {
                coordinates[vertex][axis] =
                    read_f32_le(&record[12 + (vertex * 3 + axis) * 4]);
                if (!isfinite(coordinates[vertex][axis])) {
                    fprintf(stderr, "Binary STL has a non-finite vertex coordinate.\n");
                    return CONVERSION_ERROR;
                }
            }
        }
        {
            int result = add_triangle(mesh, coordinates,
                                      (uint64_t)triangle + 1);
            if (result != SUCCESS) {
                return result;
            }
        }
    }
    return ferror(input) ? FILE_ACCESS_ERROR : SUCCESS;
}

static char *skip_space(char *text)
{
    while (*text && isspace((unsigned char)*text)) {
        text++;
    }
    return text;
}

static int is_keyword_line(char *line, const char *keyword)
{
    size_t keyword_length = strlen(keyword);
    char *text = skip_space(line);
    return strncmp(text, keyword, keyword_length) == 0 &&
           *skip_space(text + keyword_length) == '\0';
}

static int is_outer_loop_line(char *line)
{
    char token[16];
    int consumed = 0;
    char *text = skip_space(line);
    if (sscanf(text, "outer %15s %n", token, &consumed) != 1 ||
        strcmp(token, "loop") != 0) {
        return 0;
    }
    return *skip_space(text + consumed) == '\0';
}

static int has_ascii_solid_header(const unsigned char *header, size_t size)
{
    size_t offset = 0;
    while (offset < size && isspace(header[offset])) {
        offset++;
    }
    return size - offset >= 5 && memcmp(header + offset, "solid", 5) == 0;
}

static int read_ascii_line(FILE *input, char *line, size_t capacity,
                           unsigned int *line_number)
{
    if (!fgets(line, (int)capacity, input)) {
        return ferror(input) ? -1 : 0;
    }
    (*line_number)++;
    if (!strchr(line, '\n') && !feof(input)) {
        int character;
        while ((character = fgetc(input)) != '\n' && character != EOF) {
        }
        return -2;
    }
    return 1;
}

static int read_nonblank_line(FILE *input, char *line, size_t capacity,
                              unsigned int *line_number)
{
    int result;
    do {
        result = read_ascii_line(input, line, capacity, line_number);
        if (result != 1) {
            return result;
        }
    } while (*skip_space(line) == '\0');
    return 1;
}

static int parse_normal_line(char *line)
{
    double x, y, z;
    int consumed = 0;
    char *text = skip_space(line);
    if (sscanf(text, "facet normal %lf %lf %lf %n", &x, &y, &z,
               &consumed) != 3 ||
        *skip_space(text + consumed) != '\0') {
        return 0;
    }
    return isfinite(x) && isfinite(y) && isfinite(z);
}

static int parse_vertex_line(char *line, double coordinates[3])
{
    int consumed = 0;
    char *text = skip_space(line);
    if (sscanf(text, "vertex %lf %lf %lf %n", &coordinates[0],
               &coordinates[1], &coordinates[2], &consumed) != 3 ||
        *skip_space(text + consumed) != '\0') {
        return 0;
    }
    return isfinite(coordinates[0]) && isfinite(coordinates[1]) &&
           isfinite(coordinates[2]);
}

static int parse_ascii_stl(FILE *input, Mesh *mesh)
{
    char line[STL_LINE_SIZE];
    unsigned int line_number = 0;
    int result;
    uint64_t triangles = 0;
    char *text;

    rewind(input);
    result = read_nonblank_line(input, line, sizeof(line), &line_number);
    if (result != 1) {
        return CONVERSION_ERROR;
    }
    text = skip_space(line);
    if (strncmp(text, "solid", 5) != 0 ||
        (text[5] != '\0' && !isspace((unsigned char)text[5]))) {
        return CONVERSION_ERROR;
    }

    for (;;) {
        double coordinates[3][3];
        int vertex;

        result = read_nonblank_line(input, line, sizeof(line), &line_number);
        if (result != 1) {
            fprintf(stderr, "ASCII STL ended before endsolid.\n");
            return result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
        }
        text = skip_space(line);
        if (strncmp(text, "endsolid", 8) == 0 &&
            (text[8] == '\0' || isspace((unsigned char)text[8]))) {
            while ((result = read_ascii_line(input, line, sizeof(line),
                                              &line_number)) == 1) {
                if (*skip_space(line) != '\0') {
                    fprintf(stderr, "Unexpected data after endsolid at line %u.\n",
                            line_number);
                    return CONVERSION_ERROR;
                }
            }
            if (result < 0) {
                return result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
            }
            break;
        }
        if (!parse_normal_line(line)) {
            fprintf(stderr, "Expected facet normal at line %u.\n", line_number);
            return CONVERSION_ERROR;
        }
        result = read_nonblank_line(input, line, sizeof(line), &line_number);
        if (result != 1) {
            fprintf(stderr, "Expected outer loop after facet at line %u.\n",
                    line_number);
            return result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
        }
        if (!is_outer_loop_line(line)) {
            fprintf(stderr, "Expected outer loop after facet at line %u.\n",
                    line_number);
            return result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
        }
        for (vertex = 0; vertex < 3; vertex++) {
            result = read_nonblank_line(input, line, sizeof(line), &line_number);
            if (result != 1 || !parse_vertex_line(line, coordinates[vertex])) {
                fprintf(stderr, "Invalid vertex at line %u.\n", line_number);
                return result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
            }
        }
        result = read_nonblank_line(input, line, sizeof(line), &line_number);
        if (result != 1 || !is_keyword_line(line, "endloop")) {
            fprintf(stderr, "Expected endloop at line %u.\n", line_number);
            return result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
        }
        result = read_nonblank_line(input, line, sizeof(line), &line_number);
        if (result != 1 || !is_keyword_line(line, "endfacet")) {
            fprintf(stderr, "Expected endfacet at line %u.\n", line_number);
            return result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
        }
        {
            int add_result = add_triangle(mesh, coordinates, triangles + 1);
            if (add_result != SUCCESS) {
                return add_result;
            }
        }
        triangles++;
    }
    if (triangles == 0) {
        fprintf(stderr, "ASCII STL contains no triangles.\n");
        return CONVERSION_ERROR;
    }
    return SUCCESS;
}

int stl_read_file(const char *filename, Mesh *mesh)
{
    FILE *input;
    unsigned char header[84];
    size_t header_size;
    uint64_t file_size;
    uint64_t expected_size;
    uint32_t triangle_count;
    int result;

    if (!filename || !mesh) {
        return CONVERSION_ERROR;
    }
    if (sizeof(float) != 4) {
        fprintf(stderr, "Binary STL requires a 32-bit float representation.\n");
        return CONVERSION_ERROR;
    }
    if (!get_file_size(filename, &file_size)) {
        return FILE_ACCESS_ERROR;
    }
    input = fopen(filename, "rb");
    if (!input) {
        return FILE_ACCESS_ERROR;
    }
    header_size = fread(header, 1, sizeof(header), input);
    triangle_count = header_size >= sizeof(header) ? read_u32_le(&header[80]) : 0;
    expected_size = UINT64_C(84) + (uint64_t)triangle_count * UINT64_C(50);

    if (header_size == sizeof(header) && expected_size == file_size) {
        result = read_binary_stl(input, mesh, triangle_count);
    } else if (has_ascii_solid_header(header, header_size)) {
        result = parse_ascii_stl(input, mesh);
    } else if (header_size >= sizeof(header) && expected_size > file_size) {
        fprintf(stderr, "Binary STL is truncated.\n");
        result = CONVERSION_ERROR;
    } else if (header_size >= sizeof(header) && expected_size < file_size) {
        fprintf(stderr, "Binary STL has trailing or inconsistent data.\n");
        result = CONVERSION_ERROR;
    } else {
        fprintf(stderr, "Input is not a valid ASCII or binary STL file.\n");
        result = CONVERSION_ERROR;
    }
    if (fclose(input) != 0 && result == SUCCESS) {
        return FILE_ACCESS_ERROR;
    }
    return result;
}
