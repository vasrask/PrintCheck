#include <math.h>
#include <stdio.h>
#include <string.h>

#include "printcheck/loadfun.h"
#include "printcheck/points.h"
#include "printcheck/volumes.h"

static Point make_point(int id, double x, double y, double z)
{
    Point point;
    memset(&point, 0, sizeof(point));
    point.entity.id = id;
    point.entity.type = POINT;
    point.x = x;
    point.y = y;
    point.z = z;
    return point;
}

static int close_to(double actual, double expected)
{
    return fabs(actual - expected) < 1e-12;
}

int main(void)
{
    Point points[8];
    Volume tetrahedron, pentahedron, hexahedron;
    int i;
    LoadElements();
    points[0] = make_point(1, 0, 0, 0);
    points[1] = make_point(2, 1, 0, 0);
    points[2] = make_point(3, 0, 1, 0);
    points[3] = make_point(4, 0, 0, 1);
    points[4] = make_point(5, 1, 0, 1);
    points[5] = make_point(6, 0, 1, 1);
    points[6] = make_point(7, 1, 1, 0);
    points[7] = make_point(8, 1, 1, 1);

    memset(&tetrahedron, 0, sizeof(tetrahedron));
    tetrahedron.entity.type = VOLUME_TETRAHEDRON;
    tetrahedron.points.point[0] = &points[0];
    tetrahedron.points.point[1] = &points[1];
    tetrahedron.points.point[2] = &points[2];
    tetrahedron.points.point[3] = &points[3];

    memset(&pentahedron, 0, sizeof(pentahedron));
    pentahedron.entity.type = VOLUME_PENTAHEDRON;
    for (i = 0; i < 6; i++) {
        pentahedron.points.point[i] = &points[i];
    }

    memset(&hexahedron, 0, sizeof(hexahedron));
    hexahedron.entity.type = VOLUME_HEXAHEDRON;
    hexahedron.points.point[0] = &points[0];
    hexahedron.points.point[1] = &points[1];
    hexahedron.points.point[2] = &points[6];
    hexahedron.points.point[3] = &points[2];
    hexahedron.points.point[4] = &points[3];
    hexahedron.points.point[5] = &points[4];
    hexahedron.points.point[6] = &points[7];
    hexahedron.points.point[7] = &points[5];

    if (!close_to(Area(VOLUME_TETRAHEDRON, &tetrahedron), 1.0 / 6.0) ||
        !close_to(Area(VOLUME_PENTAHEDRON, &pentahedron), 0.5) ||
        !close_to(Area(VOLUME_HEXAHEDRON, &hexahedron), 1.0)) {
        fputs("volumetric primitive calculations failed\n", stderr);
        return 1;
    }
    puts("volumetric primitive calculations: Pass");
    return 0;
}
