#ifndef MAP_H
#define MAP_H 

#include <stdbool.h>
#include <stdint.h>
#include "../game/constants.h"

/*
    Map module now uses layered data:
    - static authored cell properties (terrain/flags/move cost)
    - runtime hard blockers (buildings/resources)

    Legacy `Tile` fields are kept for compatibility while systems migrate.
*/

typedef struct {
	int walkable;  // 1 - walkable, 0 - blocked
	int occupied;  // 1 - unit present, 0 - free
} Tile;

typedef struct
{
    int player_slot;
    int tx;
    int ty;
} MapPlayerStart;

typedef struct
{
    int tx;
    int ty;
    int type;
    int amount;
} MapResourceSpawn;

typedef enum
{
    MAP_TERRAIN_GRASS = 0,
    MAP_TERRAIN_DIRT,
    MAP_TERRAIN_WATER,
    MAP_TERRAIN_CLIFF,
    MAP_TERRAIN_COUNT
} MapTerrainType;

typedef enum
{
    MAP_TILEFLAG_WALKABLE = 1 << 0,
    MAP_TILEFLAG_BUILDABLE = 1 << 1,
    MAP_TILEFLAG_RESOURCE_ALLOWED = 1 << 2
} MapTileFlags;

typedef struct
{
    uint32_t version;
    int width;
    int height;
    int tile_size;
    uint32_t seed;
    char name[64];
    uint32_t rule_flags;
} MapHeader;

typedef enum
{
    MAP_RULE_NONE = 0,
    MAP_RULE_NO_RUSH = 1 << 0
} MapRuleFlags;

typedef enum
{
    MAP_SCRIPT_OBJECT_WAYPOINT = 0,
    MAP_SCRIPT_OBJECT_TRIGGER_ZONE,
    MAP_SCRIPT_OBJECT_AMBIENT_SPAWNER,
    MAP_SCRIPT_OBJECT_COUNT
} MapScriptObjectType;

typedef struct
{
    int tx;
    int ty;
    int type;
    int param;
} MapScriptObject;

typedef struct {
    MapHeader header;

    // Legacy compatibility view.
	Tile tiles[MAP_HEIGHT][MAP_WIDTH];

    // Static/authored layers.
    uint8_t terrain_type[MAP_HEIGHT][MAP_WIDTH];
    uint8_t terrain_flags[MAP_HEIGHT][MAP_WIDTH];
    uint8_t move_cost[MAP_HEIGHT][MAP_WIDTH];
    int16_t region_id[MAP_HEIGHT][MAP_WIDTH];

    // Runtime hard blockers.
    uint8_t blocked_building[MAP_HEIGHT][MAP_WIDTH];
    uint8_t blocked_resource[MAP_HEIGHT][MAP_WIDTH];

    // Authored entities.
    MapPlayerStart player_starts[MAX_PLAYERS];
    int player_start_count;
    MapResourceSpawn resource_spawns[MAX_RESOURCES];
    int resource_spawn_count;
    MapScriptObject script_objects[MAX_RESOURCES];
    int script_object_count;
} Map;

void Map_Init(Map *map);

// Returns true if tile coordinates are inside map bounds
bool Map_IsInside(const Map *map, int tx, int ty);

// Returns true if tile is walkable (terrain-based)
bool Map_IsWalkable(const Map *map, int tx, int ty);

bool Map_IsOccupied(const Map *map, int tx, int ty);
void Map_SetOccupied(Map *map, int tx, int ty, bool value);

// Layered map queries used by upgraded map systems.
bool Map_IsWalkableStatic(const Map *map, int tx, int ty);
bool Map_IsBuildableStatic(const Map *map, int tx, int ty);
int Map_GetMoveCostStatic(const Map *map, int tx, int ty);
bool Map_IsBlockedRuntime(const Map *map, int tx, int ty);
bool Map_IsWalkableNow(const Map *map, int tx, int ty);
bool Map_IsBuildableNow(const Map *map, int tx, int ty);

// Static layer mutation helpers.
void Map_SetTerrainType(Map *map, int tx, int ty, MapTerrainType terrain_type);
void Map_SetTerrainFlags(Map *map, int tx, int ty, uint8_t terrain_flags);
void Map_SetMoveCost(Map *map, int tx, int ty, uint8_t move_cost);
void Map_SetRegionId(Map *map, int tx, int ty, int16_t region_id);

// Runtime hard-blocker mutation helpers.
void Map_SetBuildingBlocked(Map *map, int tx, int ty, bool value);
void Map_SetResourceBlocked(Map *map, int tx, int ty, bool value);
void Map_ClearRuntimeBlockers(Map *map);

// Authored entity helpers for map files/editor.
bool Map_AddPlayerStart(Map *map, int player_slot, int tx, int ty);
bool Map_AddResourceSpawn(Map *map, int tx, int ty, int type, int amount);
bool Map_AddScriptObject(Map *map, int tx, int ty, int type, int param);
void Map_ClearAuthoredEntities(Map *map);

#endif
