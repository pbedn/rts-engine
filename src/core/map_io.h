#ifndef MAP_IO_H
#define MAP_IO_H

#include <stdbool.h>
#include "map.h"

/*
    Map I/O v1 uses a simple deterministic text format.
    It persists authored/static map layers and header metadata.
    Runtime blockers are intentionally not serialized.
*/

bool MapIO_SaveV1(const Map *map, const char *path);
bool MapIO_LoadV1(Map *map, const char *path);
bool MapIO_ValidateV1(const Map *map);

#endif
