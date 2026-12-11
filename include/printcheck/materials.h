#ifndef MATERIALS_H
#define MATERIALS_H

#include "printcheck/entity.h"

typedef struct Material {
    Entity entity;
    double rho;
} Material;

void sup_material(void);

#endif /* MATERIALS_H */
