#include "printcheck/surface_properties.h"
#include <stdio.h>
#include <stdlib.h>
#include "printcheck/loadfun.h"

static SurfaceProperty *cnstrct_surface_property()
{
    SurfaceProperty *surface_property = (SurfaceProperty *) malloc(sizeof(SurfaceProperty));
    if (!surface_property) {
        return NULL;
    }
    surface_property->entity.id = 0;
    surface_property->entity.type = SURFACE_PROPERTY;
    surface_property->material = NULL;
    surface_property->thickness = 0.0;
    return surface_property;
} /* cnstrct_surface_property */

static void free_surface_property(void *ptr)
{
    if (ptr) {
        free(ptr);
    }
} /* free_surface_property */

static void print_surface_property(SurfaceProperty *surface_property, FILE *output)
{
    fprintf(output, "SurfaceProperty %d: mat %d\tthickness %.2f\n", surface_property->entity.id, surface_property->material->entity.id, surface_property->thickness);
} /* print_surface_property */

void sup_surface_property(void)
{
    LoadGroupAlias(SURFACE_PROPERTY, SURFACE_PROPERTY);
    LoadCnstrct(SURFACE_PROPERTY, (A_FUN_NEW) cnstrct_surface_property);
    LoadFree(SURFACE_PROPERTY, (A_FUN_FREE) free_surface_property);
    LoadPrint(SURFACE_PROPERTY, (A_FUN_PRINT) print_surface_property);
} /* sup_surface_property */


