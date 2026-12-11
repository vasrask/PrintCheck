#ifndef VOLUME_PROPERTIES_H
#define VOLUME_PROPERTIES_H

#include "printcheck/entity.h"
#include "printcheck/materials.h"

typedef struct VolumeProperty {
    Entity entity;
    Material *material;
} VolumeProperty;

void sup_volume_property(void);

#endif /* VOLUME_PROPERTIES_H */
