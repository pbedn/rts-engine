#include "map.h"
#include <string.h>

/*
    Map module owns spatial grid.
    It provides:
    - Initialization
    - Boundary checks
    - Coordinate conversions

    It does NOT:
    - Move units
    - Handle input
*/

static uint8_t Map_DefaultFlagsForTerrain(MapTerrainType terrain_type)
{
    switch (terrain_type)
    {
        case MAP_TERRAIN_WATER:
        case MAP_TERRAIN_CLIFF:
            return MAP_TILEFLAG_RESOURCE_ALLOWED;
        case MAP_TERRAIN_DIRT:
        case MAP_TERRAIN_GRASS:
        case MAP_TERRAIN_COUNT:
        default:
            return MAP_TILEFLAG_WALKABLE | MAP_TILEFLAG_BUILDABLE | MAP_TILEFLAG_RESOURCE_ALLOWED;
    }
}

void Map_Init(Map *map)
{
    map->header.version = 1;
    map->header.width = MAP_WIDTH;
    map->header.height = MAP_HEIGHT;
    map->header.tile_size = TILE_SIZE;
    map->header.seed = 0;
    strncpy(map->header.name, "default_v1", sizeof(map->header.name) - 1);
    map->header.name[sizeof(map->header.name) - 1] = '\0';
    map->header.rule_flags = MAP_RULE_NONE;
    map->player_start_count = 0;
    map->resource_spawn_count = 0;
    map->script_object_count = 0;

    for (int y = 0; y < MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAP_WIDTH; x++)
        {
            map->terrain_type[y][x] = MAP_TERRAIN_GRASS;
            map->terrain_flags[y][x] = Map_DefaultFlagsForTerrain(MAP_TERRAIN_GRASS);
            map->move_cost[y][x] = 1;
            map->region_id[y][x] = -1;
            map->blocked_building[y][x] = 0;
            map->blocked_resource[y][x] = 0;

            map->tiles[y][x].walkable = 1;
            map->tiles[y][x].occupied = 0;
        }
    }
}

bool Map_IsInside(const Map *map, int tx, int ty)
{
    // map currently unused, but kept for future flexibility
    (void)map;

    return tx >= 0 && tx < MAP_WIDTH &&
           ty >= 0 && ty < MAP_HEIGHT;
}

bool Map_IsWalkable(const Map *map, int tx, int ty)
{
    return Map_IsWalkableStatic(map, tx, ty);
}

bool Map_IsOccupied(const Map *map, int tx, int ty)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return true;
    }

    // Keep legacy occupied field valid while layering runtime blockers.
    if (map->tiles[ty][tx].occupied != 0)
    {
        return true;
    }

    return Map_IsBlockedRuntime(map, tx, ty);
}

void Map_SetOccupied(Map *map, int tx, int ty, bool value)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return;
    }

    map->tiles[ty][tx].occupied = value ? 1 : 0;
    map->blocked_building[ty][tx] = value ? 1 : 0;
}

bool Map_IsWalkableStatic(const Map *map, int tx, int ty)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return false;
    }

    // Legacy manual test writes to tiles[y][x].walkable still have effect.
    if (map->tiles[ty][tx].walkable == 0)
    {
        return false;
    }

    return (map->terrain_flags[ty][tx] & MAP_TILEFLAG_WALKABLE) != 0;
}

bool Map_IsBuildableStatic(const Map *map, int tx, int ty)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return false;
    }

    return (map->terrain_flags[ty][tx] & MAP_TILEFLAG_BUILDABLE) != 0;
}

int Map_GetMoveCostStatic(const Map *map, int tx, int ty)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return 255;
    }

    int cost = map->move_cost[ty][tx];
    if (cost <= 0)
    {
        return 1;
    }
    return cost;
}

bool Map_IsBlockedRuntime(const Map *map, int tx, int ty)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return true;
    }

    return map->blocked_building[ty][tx] != 0 ||
           map->blocked_resource[ty][tx] != 0;
}

bool Map_IsWalkableNow(const Map *map, int tx, int ty)
{
    return Map_IsWalkableStatic(map, tx, ty) &&
           !Map_IsBlockedRuntime(map, tx, ty);
}

bool Map_IsBuildableNow(const Map *map, int tx, int ty)
{
    return Map_IsBuildableStatic(map, tx, ty) &&
           !Map_IsBlockedRuntime(map, tx, ty);
}

void Map_SetTerrainType(Map *map, int tx, int ty, MapTerrainType terrain_type)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return;
    }
    if (terrain_type < 0 || terrain_type >= MAP_TERRAIN_COUNT)
    {
        terrain_type = MAP_TERRAIN_GRASS;
    }

    map->terrain_type[ty][tx] = (uint8_t)terrain_type;
    map->terrain_flags[ty][tx] = Map_DefaultFlagsForTerrain(terrain_type);
    map->tiles[ty][tx].walkable = (map->terrain_flags[ty][tx] & MAP_TILEFLAG_WALKABLE) != 0 ? 1 : 0;

    if (!Map_IsWalkableStatic(map, tx, ty))
    {
        map->move_cost[ty][tx] = 255;
    }
    else if (map->move_cost[ty][tx] == 255)
    {
        map->move_cost[ty][tx] = 1;
    }
}

void Map_SetTerrainFlags(Map *map, int tx, int ty, uint8_t terrain_flags)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return;
    }

    map->terrain_flags[ty][tx] = terrain_flags;
    map->tiles[ty][tx].walkable = (terrain_flags & MAP_TILEFLAG_WALKABLE) != 0 ? 1 : 0;
}

void Map_SetMoveCost(Map *map, int tx, int ty, uint8_t move_cost)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return;
    }

    map->move_cost[ty][tx] = (move_cost == 0) ? 1 : move_cost;
}

void Map_SetRegionId(Map *map, int tx, int ty, int16_t region_id)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return;
    }
    map->region_id[ty][tx] = region_id;
}

void Map_SetBuildingBlocked(Map *map, int tx, int ty, bool value)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return;
    }

    map->blocked_building[ty][tx] = value ? 1 : 0;
    map->tiles[ty][tx].occupied = Map_IsBlockedRuntime(map, tx, ty) ? 1 : 0;
}

void Map_SetResourceBlocked(Map *map, int tx, int ty, bool value)
{
    if (!Map_IsInside(map, tx, ty))
    {
        return;
    }

    map->blocked_resource[ty][tx] = value ? 1 : 0;
    map->tiles[ty][tx].occupied = Map_IsBlockedRuntime(map, tx, ty) ? 1 : 0;
}

void Map_ClearRuntimeBlockers(Map *map)
{
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            map->blocked_building[y][x] = 0;
            map->blocked_resource[y][x] = 0;
            map->tiles[y][x].occupied = 0;
        }
    }
}

bool Map_AddPlayerStart(Map *map, int player_slot, int tx, int ty)
{
    if (!map || !Map_IsInside(map, tx, ty))
    {
        return false;
    }
    if (player_slot < 0 || player_slot >= MAX_PLAYERS)
    {
        return false;
    }
    if (map->player_start_count >= MAX_PLAYERS)
    {
        return false;
    }

    MapPlayerStart *start = &map->player_starts[map->player_start_count];
    start->player_slot = player_slot;
    start->tx = tx;
    start->ty = ty;
    map->player_start_count++;
    return true;
}

bool Map_AddResourceSpawn(Map *map, int tx, int ty, int type, int amount)
{
    if (!map || !Map_IsInside(map, tx, ty))
    {
        return false;
    }
    if (amount <= 0)
    {
        return false;
    }
    if (map->resource_spawn_count >= MAX_RESOURCES)
    {
        return false;
    }

    MapResourceSpawn *spawn = &map->resource_spawns[map->resource_spawn_count];
    spawn->tx = tx;
    spawn->ty = ty;
    spawn->type = type;
    spawn->amount = amount;
    map->resource_spawn_count++;
    return true;
}

bool Map_AddScriptObject(Map *map, int tx, int ty, int type, int param)
{
    if (!map || !Map_IsInside(map, tx, ty))
    {
        return false;
    }
    if (type < 0 || type >= MAP_SCRIPT_OBJECT_COUNT)
    {
        return false;
    }
    if (map->script_object_count >= MAX_RESOURCES)
    {
        return false;
    }

    MapScriptObject *obj = &map->script_objects[map->script_object_count];
    obj->tx = tx;
    obj->ty = ty;
    obj->type = type;
    obj->param = param;
    map->script_object_count++;
    return true;
}

void Map_ClearAuthoredEntities(Map *map)
{
    if (!map)
    {
        return;
    }

    map->player_start_count = 0;
    map->resource_spawn_count = 0;
    map->script_object_count = 0;
}
