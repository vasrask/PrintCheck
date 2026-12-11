#ifndef LOADFUN_H
#define LOADFUN_H

#include <stdio.h>
#include "printcheck/entity.h"

typedef void* (*A_FUN_NEW)(void);

typedef void (*A_FUN_FREE)(void *);

typedef double (*A_FUN_AREA)(void *);

typedef double (*A_FUN_MASS)(void *);

typedef void (*A_FUN_PRINT)(void *, FILE *);

void LoadCnstrct(int type, A_FUN_NEW cnstrct);

void LoadFree(int type, A_FUN_FREE freeFun);

void LoadArea(int type, A_FUN_AREA areaFun);

void LoadMass(int type, A_FUN_MASS massFun);

void LoadPrint(int type, A_FUN_PRINT printFun);

void LoadGroupAlias(int type1, int type2);

void *Cnstrct(int type);

void FreeEnt(int type, void *item);

A_FUN_FREE GetFreeEnt(int type);

double Area(int type, void *item);

double Mass(int type, void *item);

void Print(int type, void *item, FILE *output);

int GetGroupAlias(int type);

void LoadElements(void);

#endif /* LOADFUN_H */
