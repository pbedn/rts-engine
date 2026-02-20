#ifndef RESOURCE_H
#define RESOURCE_H

#include <stdbool.h>

typedef enum
{
    RESOURCE_TYPE_NONE = 0,
    RESOURCE_TYPE_FOOD,
    RESOURCE_TYPE_WOOD,
    RESOURCE_TYPE_STONE,
    RESOURCE_TYPE_GOLD,
    RESOURCE_TYPE_COUNT
} ResourceType;

typedef struct
{
    int food;
    int wood;
    int stone;
    int gold;
} ResourceStockpile;

typedef struct
{
    int id;
    int tx;
    int ty;
    int amount;
    ResourceType type;
    bool active;
} ResourceNode;

void Resource_Init(ResourceNode *resource, int id, int tx, int ty, int amount, ResourceType type);
const char *Resource_TypeShortName(ResourceType type);

#endif
