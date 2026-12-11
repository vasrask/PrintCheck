#include "printcheck/surfaces.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "printcheck/vectors.h"
#include "printcheck/points.h"
#include "printcheck/loadfun.h"

static Surface *cnstrct_tria()
{
    int i = 0;
    Surface *surface = (Surface *) malloc(sizeof(Surface));
    if (!surface) {
        return NULL;
    }
    surface->entity.id = 0;
    surface->entity.type = SURFACE_TRIANGLE;
    for (i = 0; i < 4; i++) {
        surface->points.point[i] = NULL;
    }
    return surface;
} /* cnstrct_tria */

static Surface *cnstrct_quad()
{
    int i = 0;
    Surface *surface = (Surface *) malloc(sizeof(Surface));
    if (!surface) {
        return NULL;
    }
    surface->entity.id = 0;
    surface->entity.type = SURFACE_QUADRILATERAL;
    for (i = 0; i < 4; i++) {
        surface->points.point[i] = NULL;
    }
    return surface;
} /* cnstrct_quad */

static void free_surface(void *ptr)
{
    if (ptr) {
        Surface *surface = (Surface *) ptr;
        free(surface);
    }
} /* free_surface */

static double surface_area(double *p1, double *p2, double *p3, double *p4)
{
    double a1 = triangle_area(p1, p2, p3);
    double a2 = triangle_area(p1, p3, p4);
    return a1 + a2;
} /* surface_area */

static double calculate_area(Surface *surface)
{
    if (surface->entity.type == SURFACE_TRIANGLE) {
        return triangle_area(&surface->points.points_collection.point1->x, &surface->points.points_collection.point2->x, &surface->points.points_collection.point3->x);
    } else if (surface->entity.type == SURFACE_QUADRILATERAL){
        return surface_area(&surface->points.point[0]->x, &surface->points.point[1]->x, &surface->points.point[2]->x, &surface->points.point[3]->x);
    }
    return 0.0;
} /* calculate_area */

static void print_surface(Surface *surface, FILE *output)
{
    int i = 0;
    fprintf(output, "Surface %d: ", surface->entity.id);
    for (i = 0; i < 4; i++) {
        fprintf(output, "%d\t", surface->points.point[i]->entity.id);
    }
    fprintf(output, "\n");
} /* print_surface */

void sup_surface(void)
{
    LoadGroupAlias(SURFACE_TRIANGLE, SURFACE_TRIANGLE);
    LoadGroupAlias(SURFACE_QUADRILATERAL, SURFACE_TRIANGLE);

    LoadCnstrct(SURFACE_TRIANGLE, (A_FUN_NEW) cnstrct_tria);
    LoadCnstrct(SURFACE_QUADRILATERAL, (A_FUN_NEW) cnstrct_quad);
    LoadFree(SURFACE_TRIANGLE, (A_FUN_FREE) free_surface);
    LoadFree(SURFACE_QUADRILATERAL, (A_FUN_FREE) free_surface);
    LoadArea(SURFACE_TRIANGLE, (A_FUN_AREA) calculate_area);
    LoadArea(SURFACE_QUADRILATERAL, (A_FUN_AREA) calculate_area);
    LoadPrint(SURFACE_TRIANGLE, (A_FUN_PRINT) print_surface);
    LoadPrint(SURFACE_QUADRILATERAL, (A_FUN_PRINT) print_surface);
} /* sup_surface */

