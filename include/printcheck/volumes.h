#ifndef VOLUMES_H
#define VOLUMES_H

#include "printcheck/entity.h"

struct Point;
struct VolumeProperty;
typedef struct Volume{
    Entity entity;
    union {
        struct {
            struct Point *point1;
            struct Point *point2;
            struct Point *point3;
            struct Point *point4;
            struct Point *point5;
            struct Point *point6;
            struct Point *point7;
            struct Point *point8;
        } points_collection;
        struct Point *point[8];
    } points;
    struct VolumeProperty *volume_property;
} Volume;

void sup_volume(void);

#endif /* VOLUMES_H */
