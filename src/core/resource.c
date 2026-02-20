#include "resource.h"

void Resource_Init(ResourceNode *resource, int id, int tx, int ty, int amount)
{
    resource->id = id;
    resource->tx = tx;
    resource->ty = ty;
    resource->amount = amount;
    resource->active = (amount > 0);
}
