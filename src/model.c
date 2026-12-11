#include "printcheck/model.h"
#include <stdlib.h>
#include "printcheck/trees.h"
#include "printcheck/error_codes.h"

Model *init_model(void)
{
    Model *model = (Model *) malloc(sizeof(Model));
    int i = POINT;
    if (!model) {
        return NULL;
    }
    for (i = POINT; i < ENTITY_TYPE_COUNT; i++) {
        if (i == GetGroupAlias(i)) {
            model->entities[i] = NewTree();
            if (!model->entities[i]) {
                while (--i >= POINT) {
                    if (i == GetGroupAlias(i) && model->entities[i]) {
                        FreeTree(model->entities[i], GetFreeEnt(i));
                    }
                }
                free(model);
                return NULL;
            }
        } else {
            model->entities[i] = model->entities[GetGroupAlias(i)];
        }
    }
    return model;
} /* init_model */

void free_model(Model *model)
{
    int i = POINT;
    if (!model) {
        return;
    }
    for (i = POINT; i < ENTITY_TYPE_COUNT; i++) {
        if (i == GetGroupAlias(i)) {
            FreeTree(model->entities[i], GetFreeEnt(i));
        }
    }
    free(model);
} /* free_model */

int add_to_model(Model *model, Entity *entity)
{
    void *old_value = NULL;
    if (!model || !entity || !IS_VALID(entity->type)) {
        return UNKNOWN_ERROR;
    }
    return SetNodeData(model->entities[GetGroupAlias(entity->type)],
                          entity->id, entity, &old_value);
} /* add_to_model */

Entity *get_from_model(Model *model, int id, int type)
{
    Entity *value = NULL;
    GetNodeData(model->entities[type], id, (void *) &value);
    return value;
} /* get_from_model */

int delete_from_model(Model *model, Entity *entity, void(*freeFunc)(void *ptr))
{
    return DelNode(model->entities[entity->type], entity->id, freeFunc);
} /* delete_from_model */
