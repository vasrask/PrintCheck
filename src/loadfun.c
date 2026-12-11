#include "printcheck/loadfun.h"
#include <assert.h>
#include "printcheck/surface_properties.h"
#include "printcheck/surfaces.h"
#include "printcheck/points.h"
#include "printcheck/volumes.h"
#include "printcheck/volume_properties.h"
#include "printcheck/materials.h"

static A_FUN_NEW NEW_FUN[ENTITY_TYPE_COUNT];

static A_FUN_FREE FREE_FUN[ENTITY_TYPE_COUNT];

static A_FUN_AREA AREA_FUN[ENTITY_TYPE_COUNT];

static A_FUN_MASS MASS_FUN[ENTITY_TYPE_COUNT];

static A_FUN_PRINT PRINT_FUN[ENTITY_TYPE_COUNT];

static int ALIAS[ENTITY_TYPE_COUNT];

void LoadCnstrct(int type, A_FUN_NEW cnstrct)
{
    NEW_FUN[type] = cnstrct;
} /* LoadCnstrct */

void LoadFree(int type, A_FUN_FREE freeFun)
{
    FREE_FUN[type] = freeFun;
} /* LoadFree */

void LoadArea(int type, A_FUN_AREA areaFun)
{
    AREA_FUN[type] = areaFun;
} /* LoadArea */

void LoadMass(int type, A_FUN_MASS massFun)
{
    MASS_FUN[type] = massFun;
} /* LoadMass */

void LoadPrint(int type, A_FUN_PRINT printFun)
{
    PRINT_FUN[type] = printFun;
} /* LoadPrint */

void LoadGroupAlias(int type1, int type2)
{
    ALIAS[type1] = type2;
} /* LoadGroupAlias */

void *Cnstrct(int type)
{
    assert(type >= 0 && type < ENTITY_TYPE_COUNT);
    if (IS_VALID(type)) {
        return NEW_FUN[type]();
    } else {
        return NULL;
    }
} /* Cnstrct */

A_FUN_FREE GetFreeEnt(int type)
{
    assert(type >= 0 && type < ENTITY_TYPE_COUNT);
    if (IS_VALID(type)) {
        return FREE_FUN[type];
    } else {
        return NULL;
    }
} /* GetFreeEnt */

void FreeEnt(int type, void *item)
{
    assert(type >= 0 && type < ENTITY_TYPE_COUNT);
    if (IS_VALID(type)) {
        FREE_FUN[type](item);
    }
} /* FreeEnt */

double Area(int type, void *item)
{
    assert(type >= 0 && type < ENTITY_TYPE_COUNT);
    if (IS_VALID(type)) {
        return AREA_FUN[type](item);
    } else {
        return -1.0;
    }
} /* Area */

double Mass(int type, void *item)
{
    assert(type >= 0 && type < ENTITY_TYPE_COUNT);
    if (IS_VALID(type)) {
        return MASS_FUN[type](item);
    } else {
        return -1.0;
    }
} /* Mass */

void Print(int type, void *item, FILE *output)
{
    assert(type >= 0 && type < ENTITY_TYPE_COUNT);
    if (IS_VALID(type)) {
        PRINT_FUN[type](item, output);
    }
} /* Print */

int GetGroupAlias(int type)
{
    assert(type >= 0 && type < ENTITY_TYPE_COUNT);
    if (IS_VALID(type)) {
        return ALIAS[type];
    } else {
        return -1;
    }
} /* GetGroupAlias */

void LoadElements(void)
{
    sup_point();
    sup_surface_property();
    sup_surface();
    sup_material();
    sup_volume_property();
    sup_volume();
} /* LoadElements */

