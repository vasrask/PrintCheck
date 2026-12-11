#ifndef PRINTCHECK_REPORT_H
#define PRINTCHECK_REPORT_H

#include <stdio.h>

#include "printcheck/mesh_analysis.h"

typedef struct ReportOptions {
    int has_density;
    double density_kg_per_m3;
    int has_cost_per_kg;
    double cost_per_kg;
} ReportOptions;

int report_write(FILE *output, const char *filename, const Mesh *mesh,
                 const MeshAnalysis *analysis, const ReportOptions *options,
                 int json);

#endif
