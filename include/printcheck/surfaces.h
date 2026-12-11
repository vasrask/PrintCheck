#ifndef SURFACES_H
#define SURFACES_H

#include <stdio.h>
#include "printcheck/entity.h"

struct Point;
typedef struct Surface{
    Entity entity;
    union {
        struct {
            struct Point *point1;
            struct Point *point2;
            struct Point *point3;
            struct Point *point4;
        } points_collection;
        struct Point *point[4];
    } points;
} Surface;

void sup_surface(void);

#endif /* SURFACES_H */
