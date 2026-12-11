#include<stdio.h>
#include<stdlib.h>
#include<math.h>
#include "printcheck/vectors.h"


void cross_product(Vector *a, Vector *b, Vector *cross){
    cross->x = a->y * b->z - a->z * b->y;
    cross->y = a->z * b->x - a->x * b->z;
    cross->z = a->x * b->y - a->y * b->x;
}

double magnitude(Vector *a){
    return sqrt(a->x * a->x + a->y * a->y + a->z * a->z);
}

double triangle_area(double *p1, double *p2, double *p3){
    Vector a = {p2[0] - p1[0], p2[1] - p1[1], p2[2] - p1[2]};
    Vector b = {p3[0] - p1[0], p3[1] - p1[1], p3[2] - p1[2]};
    Vector cross = {0, 0, 0};
    cross_product(&a, &b, &cross);
    return magnitude(&cross) / 2.0;
}
