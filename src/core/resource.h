#ifndef RESOURCE_H
#define RESOURCE_H

#include <stdbool.h>

typedef struct
{
    int id;
    int tx;
    int ty;
    int amount;
    bool active;
} ResourceNode;

void Resource_Init(ResourceNode *resource, int id, int tx, int ty, int amount);

#endif
