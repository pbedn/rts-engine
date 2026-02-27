/*
    Resource-node initialization and type-display helpers.
*/
#include "resource.h"

void Resource_Init(ResourceNode *resource, int id, int tx, int ty, int amount, ResourceType type)
{
    resource->id = id;
    resource->tx = tx;
    resource->ty = ty;
    resource->amount = amount;
    resource->type = type;
    resource->active = (amount > 0);
}

const char *Resource_TypeShortName(ResourceType type)
{
    switch (type)
    {
        case RESOURCE_TYPE_FOOD: return "F";
        case RESOURCE_TYPE_WOOD: return "W";
        case RESOURCE_TYPE_STONE: return "S";
        case RESOURCE_TYPE_GOLD: return "G";
        case RESOURCE_TYPE_NONE:
        default: return "-";
    }
}
