#ifndef MODEL_H
#define MODEL_H

#include "printcheck/loadfun.h"
#include "printcheck/entity.h"

struct Tree;

typedef struct Model{
    struct Tree *entities[ENTITY_TYPE_COUNT];
}Model;

Model *init_model(void);

void free_model(Model *model);

int add_to_model(Model *model, Entity *entity);

Entity *get_from_model(Model *model, int id, int type);

int delete_from_model(Model *model, Entity *entity, void(*freeFunc)(void *ptr));

#endif /* MODEL_H */
