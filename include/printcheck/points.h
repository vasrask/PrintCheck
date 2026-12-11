#ifndef POINTS_H
#define POINTS_H

#include <stdio.h>
#include "printcheck/trees.h"
#include "printcheck/entity.h"

typedef struct Point{
    Entity entity;
    double x;
    double y;
    double z;
} Point;

void sup_point(void);

#endif /* POINTS_H */
