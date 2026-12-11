#include "printcheck/obj_io.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "printcheck/error_codes.h"

#define OBJ_LINE_SIZE 4096

static char *skip_space(char *text)
{
    while (*text && isspace((unsigned char)*text)) {
        text++;
    }
    return text;
}

static int read_obj_line(FILE *input, char *line, size_t capacity,
                         unsigned long line_number)
{
    if (!fgets(line, (int)capacity, input)) {
        return ferror(input) ? -1 : 0;
    }
    if (!strchr(line, '\n') && !feof(input)) {
        int character;
        while ((character = fgetc(input)) != '\n' && character != EOF) {
        }
        fprintf(stderr, "OBJ line %lu exceeds the maximum record length.\n",
                line_number);
        return -2;
    }
    return 1;
}

static int parse_double(char **cursor, double *value)
{
    char *end;
    errno = 0;
    *value = strtod(*cursor, &end);
    if (end == *cursor || errno == ERANGE || !isfinite(*value)) {
        return 0;
    }
    *cursor = skip_space(end);
    return 1;
}

static int append_vertex(double (**vertices)[3], size_t *capacity,
                         size_t *count, const double coordinates[3])
{
    double (*new_vertices)[3];
    size_t new_capacity;
    if (*count == INT_MAX) {
        return CONVERSION_ERROR;
    }
    if (*count == *capacity) {
        new_capacity = *capacity ? *capacity * 2 : 64;
        if (new_capacity < *capacity ||
            new_capacity > SIZE_MAX / sizeof(**vertices)) {
            return MEMORY_ALLOCATION_ERROR;
        }
        new_vertices = (double (*)[3])realloc(
            *vertices, new_capacity * sizeof(**vertices));
        if (!new_vertices) {
            return MEMORY_ALLOCATION_ERROR;
        }
        *vertices = new_vertices;
        *capacity = new_capacity;
    }
    memcpy((*vertices)[*count], coordinates, sizeof((*vertices)[*count]));
    (*count)++;
    return SUCCESS;
}

static int parse_vertex_index(char *token, size_t vertex_count,
                              size_t *index)
{
    char *end;
    char *slash = strchr(token, '/');
    long value;
    if (slash) {
        *slash = '\0';
    }
    errno = 0;
    value = strtol(token, &end, 10);
    if (errno == ERANGE || end == token || *end != '\0' || value == 0) {
        return 0;
    }
    if (value > 0) {
        if ((unsigned long)value > vertex_count) {
            return 0;
        }
        *index = (size_t)value - 1;
    } else {
        if (value < -(long)vertex_count) {
            return 0;
        }
        *index = vertex_count - (size_t)(-value);
    }
    return 1;
}

static int add_obj_face(Mesh *mesh, double (*vertices)[3], size_t vertex_count,
                        char *record, unsigned long line_number)
{
    size_t indices[5];
    int count = 0;
    char *cursor = record;
    while (*cursor) {
        char *token;
        while (*cursor && isspace((unsigned char)*cursor)) {
            cursor++;
        }
        if (!*cursor) {
            break;
        }
        token = cursor;
        while (*cursor && !isspace((unsigned char)*cursor)) {
            cursor++;
        }
        if (*cursor) {
            *cursor++ = '\0';
        }
        if (count == 4 || !parse_vertex_index(token, vertex_count,
                                              &indices[count])) {
            fprintf(stderr, "OBJ face has an invalid vertex index at line %lu.\n",
                    line_number);
            return CONVERSION_ERROR;
        }
        count++;
    }
    if (count != 3 && count != 4) {
        fprintf(stderr, "OBJ supports triangular and quadrilateral faces "
                        "(line %lu).\n", line_number);
        return CONVERSION_ERROR;
    }
    {
        double triangle[3][3];
        int i;
        int result;
        for (i = 0; i < 3; i++) {
            memcpy(triangle[i], vertices[indices[i]], sizeof(triangle[i]));
        }
        result = mesh_add_triangle(mesh, triangle);
        if (result != SUCCESS) {
            return result;
        }
        if (count == 4) {
            memcpy(triangle[1], vertices[indices[2]], sizeof(triangle[1]));
            memcpy(triangle[2], vertices[indices[3]], sizeof(triangle[2]));
            result = mesh_add_triangle(mesh, triangle);
            if (result != SUCCESS) {
                return result;
            }
        }
    }
    return SUCCESS;
}

static int ignored_obj_record(const char *keyword)
{
    return strcmp(keyword, "vt") == 0 || strcmp(keyword, "vn") == 0 ||
           strcmp(keyword, "vp") == 0 || strcmp(keyword, "o") == 0 ||
           strcmp(keyword, "g") == 0 || strcmp(keyword, "s") == 0 ||
           strcmp(keyword, "usemtl") == 0 || strcmp(keyword, "mtllib") == 0;
}

int obj_read_file(const char *filename, Mesh *mesh)
{
    FILE *input;
    char line[OBJ_LINE_SIZE];
    double (*vertices)[3] = NULL;
    size_t vertex_count = 0;
    size_t vertex_capacity = 0;
    unsigned long line_number = 0;
    size_t initial_faces;
    int result = SUCCESS;

    if (!filename || !mesh) {
        return CONVERSION_ERROR;
    }
    input = fopen(filename, "r");
    if (!input) {
        return FILE_ACCESS_ERROR;
    }
    initial_faces = mesh_face_count(mesh);
    while (1) {
        char *comment;
        char *cursor;
        char *keyword_end;
        char keyword[16];
        int line_result;
        line_number++;
        line_result = read_obj_line(input, line, sizeof(line), line_number);
        if (line_result == 0) {
            break;
        }
        if (line_result < 0) {
            result = line_result == -1 ? FILE_ACCESS_ERROR : CONVERSION_ERROR;
            break;
        }
        comment = strchr(line, '#');
        if (comment) {
            *comment = '\0';
        }
        cursor = skip_space(line);
        if (*cursor == '\0') {
            continue;
        }
        keyword_end = cursor;
        while (*keyword_end && !isspace((unsigned char)*keyword_end)) {
            keyword_end++;
        }
        if ((size_t)(keyword_end - cursor) >= sizeof(keyword)) {
            fprintf(stderr, "OBJ record keyword is too long at line %lu.\n",
                    line_number);
            result = CONVERSION_ERROR;
            break;
        }
        memcpy(keyword, cursor, (size_t)(keyword_end - cursor));
        keyword[keyword_end - cursor] = '\0';
        cursor = skip_space(keyword_end);

        if (strcmp(keyword, "v") == 0) {
            double coordinates[3];
            if (!parse_double(&cursor, &coordinates[0]) ||
                !parse_double(&cursor, &coordinates[1]) ||
                !parse_double(&cursor, &coordinates[2]) ||
                *cursor != '\0') {
                fprintf(stderr, "Invalid OBJ vertex at line %lu.\n", line_number);
                result = CONVERSION_ERROR;
                break;
            }
            result = append_vertex(&vertices, &vertex_capacity, &vertex_count,
                                   coordinates);
            if (result != SUCCESS) {
                break;
            }
        } else if (strcmp(keyword, "f") == 0) {
            result = add_obj_face(mesh, vertices, vertex_count, cursor,
                                  line_number);
            if (result != SUCCESS) {
                break;
            }
        } else if (!ignored_obj_record(keyword)) {
            fprintf(stderr, "Unsupported OBJ record '%s' at line %lu.\n",
                    keyword, line_number);
            result = CONVERSION_ERROR;
            break;
        }
    }
    if (result == SUCCESS && ferror(input)) {
        result = FILE_ACCESS_ERROR;
    }
    if (result == SUCCESS &&
        (vertex_count == 0 || mesh_face_count(mesh) == initial_faces)) {
        fprintf(stderr, "OBJ contains no mesh faces.\n");
        result = CONVERSION_ERROR;
    }
    free(vertices);
    if (fclose(input) != 0 && result == SUCCESS) {
        result = FILE_ACCESS_ERROR;
    }
    return result;
}
