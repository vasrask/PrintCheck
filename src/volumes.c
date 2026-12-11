#include "printcheck/volumes.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "printcheck/points.h"
#include "printcheck/vectors.h"
#include "printcheck/volume_properties.h"
#include "printcheck/loadfun.h"

static Volume *cnstrct_tetra()
{
    int i = 0;
    Volume *volume = (Volume *) malloc(sizeof(Volume));
    if (!volume) {
        return NULL;
    }
    volume->entity.id = 0;
    volume->entity.type = VOLUME_TETRAHEDRON;
    for (i = 0; i < 8; i++) {
        volume->points.point[i] = NULL;
    }
    return volume;
} /* cnstrct_tetra */

static Volume *cnstrct_penta()
{
    int i = 0;
    Volume *volume = (Volume *) malloc(sizeof(Volume));
    if (!volume) {
        return NULL;
    }
    volume->entity.id = 0;
    volume->entity.type = VOLUME_PENTAHEDRON;
    for (i = 0; i < 8; i++) {
        volume->points.point[i] = NULL;
    }
    return volume;
} /* cnstrct_penta */

static Volume *cnstrct_hexa()
{
    int i = 0;
    Volume *volume = (Volume *) malloc(sizeof(Volume));
    if (!volume) {
        return NULL;
    }
    volume->entity.id = 0;
    volume->entity.type = VOLUME_HEXAHEDRON;
    for (i = 0; i < 8; i++) {
        volume->points.point[i] = NULL;
    }
    return volume;
} /* cnstrct_hexa */

static void free_volume(void *ptr)
{
    if (ptr) {
        free(ptr);
    }
} /* free_volume */

static void print_volume(Volume *volume, FILE *output)
{
    int i = 0;
    fprintf(output, "Volume %d: ", volume->entity.id);
    for (i = 0; i < 8; i++) {
        fprintf(output, "%d\t", volume->points.point[i]->entity.id);
    }
    fprintf(output, "\n");
} /* print_volume */

static void calculate_factor(double v[4][4], double tmp[4][4], int p, int q, int n)
{
    int i = 0, j = 0, k = 0, l = 0;
    for (i = 0; i < n; i ++) {
        for (j = 0; j < n; j++) {
            if (i != p && j != q) {
                tmp[k][l++] = v[i][j];
                if (l == n - 1) {
                    l = 0;
                    k++;
                }
            }
        }
    }
} /* calculate_factor */

static double calculate_determinant(double v[4][4], int n)
{
    int sign = 1, i = 0;
    double D = 0.0;
    double tmp[4][4];
    if (n == 1) return v[0][0];
    for (i = 0; i < n; i++) {
        calculate_factor(v, tmp, 0, i, n);
        D += sign * v[0][i] * calculate_determinant(tmp, n - 1);
        sign = -sign;
    }
    return D;
} /* calculate_determinant */

static double tetra_volume(Point *point1, Point *point2, Point *point3, Point *point4)
{
    double v[4][4] = {{point1->x, point1->y, point1->z, 1}, {point2->x, point2->y, point2->z, 1}, {point3->x, point3->y, point3->z, 1}, {point4->x, point4->y, point4->z, 1}};
    return fabs(calculate_determinant(v, 4)) / 6.0;
} /* tetra_volume */

static double calculate_tetra_volume(Volume *volume)
{
    return tetra_volume(volume->points.point[0], volume->points.point[1], volume->points.point[2], volume->points.point[3]);
} /* calculate_tetra_volume */

static double penta_volume(Point *point1, Point *point2, Point *point3, Point *point4, Point *point5, Point *point6)
{
    return tetra_volume(point1, point2, point3, point6) + tetra_volume(point4, point5, point6, point1) + tetra_volume(point1, point2, point5, point6);
} /* penta_volume */

static double calculate_penta_volume(Volume *volume)
{
    return penta_volume(volume->points.point[0], volume->points.point[1], volume->points.point[2], volume->points.point[3], volume->points.point[4], volume->points.point[5]);
} /* calculate_penta_volume */

static double hexa_volume(Point *point1, Point *point2, Point *point3, Point *point4, Point *point5, Point *point6, Point *point7, Point *point8)
{
    return penta_volume(point1, point2, point5, point4, point3, point8) + penta_volume(point5, point6, point2, point8, point7, point3);
} /* hexa_volume */

static double calculate_hexa_volume(Volume *volume)
{
    return hexa_volume(volume->points.point[0], volume->points.point[1], volume->points.point[2], volume->points.point[3], volume->points.point[4], volume->points.point[5], volume->points.point[6], volume->points.point[7]);
} /* calculate_hexa_volume */

static double calculate_mass(Volume *volume)
{
    return volume->volume_property->material->rho * Area(volume->entity.type, (void *) volume);
}

void sup_volume(void)
{
    LoadGroupAlias(VOLUME_TETRAHEDRON, VOLUME_TETRAHEDRON);
    LoadGroupAlias(VOLUME_PENTAHEDRON, VOLUME_TETRAHEDRON);
    LoadGroupAlias(VOLUME_HEXAHEDRON, VOLUME_TETRAHEDRON);

    LoadCnstrct(VOLUME_TETRAHEDRON, (A_FUN_NEW) cnstrct_tetra);
    LoadCnstrct(VOLUME_PENTAHEDRON, (A_FUN_NEW) cnstrct_penta);
    LoadCnstrct(VOLUME_HEXAHEDRON, (A_FUN_NEW) cnstrct_hexa);
    LoadFree(VOLUME_TETRAHEDRON, (A_FUN_FREE) free_volume);
    LoadFree(VOLUME_PENTAHEDRON, (A_FUN_FREE) free_volume);
    LoadFree(VOLUME_HEXAHEDRON, (A_FUN_FREE) free_volume);
    LoadArea(VOLUME_TETRAHEDRON, (A_FUN_AREA) calculate_tetra_volume);
    LoadArea(VOLUME_PENTAHEDRON, (A_FUN_AREA) calculate_penta_volume);
    LoadArea(VOLUME_HEXAHEDRON, (A_FUN_AREA) calculate_hexa_volume);
    LoadMass(VOLUME_TETRAHEDRON, (A_FUN_MASS) calculate_mass);
    LoadMass(VOLUME_PENTAHEDRON, (A_FUN_MASS) calculate_mass);
    LoadMass(VOLUME_HEXAHEDRON, (A_FUN_MASS) calculate_mass);
    LoadPrint(VOLUME_TETRAHEDRON, (A_FUN_PRINT) print_volume);
    LoadPrint(VOLUME_PENTAHEDRON, (A_FUN_PRINT) print_volume);
    LoadPrint(VOLUME_HEXAHEDRON, (A_FUN_PRINT) print_volume);
} /* sup_volume */

