#include "printcheck/volume_properties.h"
#include <stdio.h>
#include <stdlib.h>
#include "printcheck/loadfun.h"

static VolumeProperty *cnstrct_volume_property()
{
    VolumeProperty *volume_property = (VolumeProperty *) malloc(sizeof(VolumeProperty));
    if (!volume_property) {
        return NULL;
    }
    volume_property->entity.id = 0;
    volume_property->entity.type = VOLUME_PROPERTY;
    volume_property->material = NULL;
    return volume_property;
} /* cnstrct_volume_property */

static void free_volume_property(void *ptr)
{
    if (ptr) {
        free(ptr);
    }
} /* free_volume_property */

static void print_volume_property(VolumeProperty *volume_property, FILE *output)
{
    fprintf(output, "VolumeProperty %d: mat %d\n", volume_property->entity.id, volume_property->material->entity.id);
} /* print_volume_property */

static double calculate_volume(VolumeProperty *volume_property)
{
    return 0.0;
} /* calculate_volume */

void sup_volume_property(void)
{
    LoadGroupAlias(VOLUME_PROPERTY, VOLUME_PROPERTY);
    LoadCnstrct(VOLUME_PROPERTY, (A_FUN_NEW) cnstrct_volume_property);
    LoadFree(VOLUME_PROPERTY, (A_FUN_FREE) free_volume_property);
    LoadArea(VOLUME_PROPERTY, (A_FUN_AREA) calculate_volume);
    LoadPrint(VOLUME_PROPERTY, (A_FUN_PRINT) print_volume_property);
} /* sup_volume_property */

