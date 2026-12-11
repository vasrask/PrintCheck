#include "printcheck/materials.h"
#include <stdio.h>
#include <stdlib.h>
#include "printcheck/loadfun.h"

static Material *cnstrct_material()
{
    Material *material = (Material *) malloc(sizeof(Material));
    if (!material) {
        return NULL;
    }
    material->entity.id = 0;
    material->entity.type = MATERIAL;
    material->rho = 0.0;
    return material;
} /* cnstrct_material */

static void free_material(void *ptr)
{
    if (ptr) {
        free(ptr);
    }
} /* free_material */

static void print_material(Material *material, FILE *output)
{
    fprintf(output, "Material %d: rho %.12f\n", material->entity.id, material->rho);
} /* print_material */

static double calculate_volume(Material *material)
{
    return 0.0;
} /* calculate_volume */

void sup_material(void)
{
    LoadGroupAlias(MATERIAL, MATERIAL);
    LoadCnstrct(MATERIAL, (A_FUN_NEW) cnstrct_material);
    LoadFree(MATERIAL, (A_FUN_FREE) free_material);
    LoadArea(MATERIAL, (A_FUN_AREA) calculate_volume);
    LoadPrint(MATERIAL, (A_FUN_PRINT) print_material);
} /* sup_material */

