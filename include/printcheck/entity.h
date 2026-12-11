#ifndef ENTITY_H
#define ENTITY_H

typedef enum EntityType {
    POINT,
    MATERIAL,
    SURFACE_PROPERTY,
    VOLUME_PROPERTY,
    SURFACE_TRIANGLE,
    SURFACE_QUADRILATERAL,
    VOLUME_TETRAHEDRON,
    VOLUME_PENTAHEDRON,
    VOLUME_HEXAHEDRON,
    ENTITY_TYPE_COUNT
} EntityType;

#define IS_VALID(type) ((type) < ENTITY_TYPE_COUNT && (type) >= 0)

typedef struct Entity {
    int id;
    EntityType type;
} Entity;

#endif /* ENTITY_H */
