#ifndef SURFACE_PROPERTIES_H
#define SURFACE_PROPERTIES_H

#include "printcheck/entity.h"
#include "printcheck/materials.h"

typedef struct SurfaceProperty {
    Entity entity;
    Material *material;
    double thickness;
} SurfaceProperty;

void sup_surface_property(void);

#endif /* SURFACE_PROPERTIES_H */

