#include "printcheck/points.h"
#include <stdio.h>
#include <stdlib.h>
#include "printcheck/loadfun.h"

static Point *cnstrct_point()
{
    Point *point = (Point *) malloc(sizeof(Point));
    if (!point) {
        return NULL;
    }
    point->entity.id = 0;
    point->entity.type = POINT;
    point->x = 0.0;
    point->y = 0.0;
    point->z = 0.0;
    return point;
} /* cnstrct_point */

static void free_point(void *ptr)
{
    if (ptr) {
        free(ptr);
    }
} /* free_point */

static void print_point(Point *point, FILE *output)
{
    fprintf(output, "Point %d: %.2f\t%.2f\t%.2f\n", point->entity.id, point->x, point->y, point->z);
} /*print_point */

void sup_point(void)
{
    LoadGroupAlias(POINT, POINT);
    LoadCnstrct(POINT, (A_FUN_NEW) cnstrct_point);
    LoadFree(POINT, (A_FUN_FREE) free_point);
    LoadPrint(POINT, (A_FUN_PRINT) print_point);
} /* sup_point */

