typedef struct Vector{
    double x;
    double y;
    double z;
} Vector;

void cross_product(Vector *a, Vector *b, Vector *cross);

double magnitude(Vector *a);

double triangle_area(double *p1, double *p2, double *p3);
