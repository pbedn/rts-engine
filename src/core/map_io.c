/*
    Map file I/O and map list discovery.
*/
#include "map_io.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>

static void MapIO_SetReason(char *out_reason, int out_reason_size, const char *text)
{
    if (!out_reason || out_reason_size <= 0 || !text)
    {
        return;
    }
    strncpy(out_reason, text, (size_t)out_reason_size - 1);
    out_reason[out_reason_size - 1] = '\0';
}

static bool MapIO_ExpectToken(FILE *file, const char *expected)
{
    char token[64];
    if (fscanf(file, "%63s", token) != 1)
    {
        return false;
    }
    return strcmp(token, expected) == 0;
}

static bool MapIO_ReadInt(FILE *file, int *out_value)
{
    return fscanf(file, "%d", out_value) == 1;
}

static bool MapIO_ReadUnsigned(FILE *file, unsigned int *out_value)
{
    return fscanf(file, "%u", out_value) == 1;
}

static bool MapIO_HasStaticPath(const Map *map, int start_tx, int start_ty, int goal_tx, int goal_ty)
{
    if (!Map_IsInside(map, start_tx, start_ty) ||
        !Map_IsInside(map, goal_tx, goal_ty))
    {
        return false;
    }
    if (!Map_IsWalkableStatic(map, start_tx, start_ty) ||
        !Map_IsWalkableStatic(map, goal_tx, goal_ty))
    {
        return false;
    }

    bool visited[MAP_HEIGHT][MAP_WIDTH] = {false};
    int queue[MAP_WIDTH * MAP_HEIGHT][2];
    int head = 0;
    int tail = 0;

    visited[start_ty][start_tx] = true;
    queue[tail][0] = start_tx;
    queue[tail][1] = start_ty;
    tail++;

    const int offsets[4][2] = {
        {0, -1}, {1, 0}, {0, 1}, {-1, 0}
    };

    while (head < tail)
    {
        int cx = queue[head][0];
        int cy = queue[head][1];
        head++;

        if (cx == goal_tx && cy == goal_ty)
        {
            return true;
        }

        for (int i = 0; i < 4; ++i)
        {
            int nx = cx + offsets[i][0];
            int ny = cy + offsets[i][1];
            if (!Map_IsInside(map, nx, ny))
            {
                continue;
            }
            if (visited[ny][nx] || !Map_IsWalkableStatic(map, nx, ny))
            {
                continue;
            }

            visited[ny][nx] = true;
            queue[tail][0] = nx;
            queue[tail][1] = ny;
            tail++;
        }
    }

    return false;
}

bool MapIO_SaveV1(const Map *map, const char *path)
{
    if (!map || !path)
    {
        return false;
    }

    FILE *file = fopen(path, "w");
    if (!file)
    {
        return false;
    }

    fprintf(file, "RTSMAP_V1\n");
    fprintf(file, "VERSION %u\n", map->header.version);
    fprintf(file, "WIDTH %d\n", map->header.width);
    fprintf(file, "HEIGHT %d\n", map->header.height);
    fprintf(file, "TILE_SIZE %d\n", map->header.tile_size);
    fprintf(file, "SEED %u\n", map->header.seed);
    fprintf(file, "MAP_NAME %s\n", map->header.name);
    fprintf(file, "RULE_FLAGS %u\n", map->header.rule_flags);

    fprintf(file, "TERRAIN_TYPE\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "%u ", (unsigned int)map->terrain_type[y][x]);
        }
        fprintf(file, "\n");
    }

    fprintf(file, "TERRAIN_FLAGS\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "%u ", (unsigned int)map->terrain_flags[y][x]);
        }
        fprintf(file, "\n");
    }

    fprintf(file, "MOVE_COST\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "%u ", (unsigned int)map->move_cost[y][x]);
        }
        fprintf(file, "\n");
    }

    fprintf(file, "REGION_ID\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "%d ", (int)map->region_id[y][x]);
        }
        fprintf(file, "\n");
    }

    fprintf(file, "PLAYER_STARTS %d\n", map->player_start_count);
    for (int i = 0; i < map->player_start_count; ++i)
    {
        const MapPlayerStart *start = &map->player_starts[i];
        fprintf(file, "%d %d %d\n", start->player_slot, start->tx, start->ty);
    }

    fprintf(file, "RESOURCE_SPAWNS %d\n", map->resource_spawn_count);
    for (int i = 0; i < map->resource_spawn_count; ++i)
    {
        const MapResourceSpawn *spawn = &map->resource_spawns[i];
        fprintf(file, "%d %d %d %d\n", spawn->tx, spawn->ty, spawn->type, spawn->amount);
    }

    fprintf(file, "SCRIPT_OBJECTS %d\n", map->script_object_count);
    for (int i = 0; i < map->script_object_count; ++i)
    {
        const MapScriptObject *obj = &map->script_objects[i];
        fprintf(file, "%d %d %d %d\n", obj->tx, obj->ty, obj->type, obj->param);
    }

    fprintf(file, "END\n");

    int close_result = fclose(file);
    return close_result == 0;
}

bool MapIO_LoadV1(Map *map, const char *path)
{
    if (!map || !path)
    {
        return false;
    }

    FILE *file = fopen(path, "r");
    if (!file)
    {
        return false;
    }

    Map_Init(map);

    if (!MapIO_ExpectToken(file, "RTSMAP_V1"))
    {
        fclose(file);
        return false;
    }
    if (!MapIO_ExpectToken(file, "VERSION") || !MapIO_ReadUnsigned(file, &map->header.version))
    {
        fclose(file);
        return false;
    }
    if (!MapIO_ExpectToken(file, "WIDTH") || !MapIO_ReadInt(file, &map->header.width))
    {
        fclose(file);
        return false;
    }
    if (!MapIO_ExpectToken(file, "HEIGHT") || !MapIO_ReadInt(file, &map->header.height))
    {
        fclose(file);
        return false;
    }
    if (!MapIO_ExpectToken(file, "TILE_SIZE") || !MapIO_ReadInt(file, &map->header.tile_size))
    {
        fclose(file);
        return false;
    }
    if (!MapIO_ExpectToken(file, "SEED") || !MapIO_ReadUnsigned(file, &map->header.seed))
    {
        fclose(file);
        return false;
    }

    char section[64];
    if (fscanf(file, "%63s", section) != 1)
    {
        fclose(file);
        return false;
    }

    if (strcmp(section, "MAP_NAME") == 0)
    {
        if (fscanf(file, "%63s", map->header.name) != 1)
        {
            fclose(file);
            return false;
        }
        if (fscanf(file, "%63s", section) != 1)
        {
            fclose(file);
            return false;
        }
    }
    else
    {
        strncpy(map->header.name, "default_v1", sizeof(map->header.name) - 1);
        map->header.name[sizeof(map->header.name) - 1] = '\0';
    }

    if (strcmp(section, "RULE_FLAGS") == 0)
    {
        if (!MapIO_ReadUnsigned(file, &map->header.rule_flags))
        {
            fclose(file);
            return false;
        }
        if (fscanf(file, "%63s", section) != 1)
        {
            fclose(file);
            return false;
        }
    }
    else
    {
        map->header.rule_flags = MAP_RULE_NONE;
    }

    if (strcmp(section, "TERRAIN_TYPE") != 0)
    {
        fclose(file);
        return false;
    }
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            int value = 0;
            if (!MapIO_ReadInt(file, &value))
            {
                fclose(file);
                return false;
            }
            map->terrain_type[y][x] = (uint8_t)value;
        }
    }

    if (!MapIO_ExpectToken(file, "TERRAIN_FLAGS"))
    {
        fclose(file);
        return false;
    }
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            int value = 0;
            if (!MapIO_ReadInt(file, &value))
            {
                fclose(file);
                return false;
            }
            map->terrain_flags[y][x] = (uint8_t)value;
        }
    }

    if (!MapIO_ExpectToken(file, "MOVE_COST"))
    {
        fclose(file);
        return false;
    }
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            int value = 0;
            if (!MapIO_ReadInt(file, &value))
            {
                fclose(file);
                return false;
            }
            map->move_cost[y][x] = (uint8_t)value;
        }
    }

    if (!MapIO_ExpectToken(file, "REGION_ID"))
    {
        fclose(file);
        return false;
    }
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            int value = 0;
            if (!MapIO_ReadInt(file, &value))
            {
                fclose(file);
                return false;
            }
            map->region_id[y][x] = (int16_t)value;
        }
    }

    Map_ClearAuthoredEntities(map);
    while (true)
    {
        if (fscanf(file, "%63s", section) != 1)
        {
            fclose(file);
            return false;
        }

        if (strcmp(section, "END") == 0)
        {
            break;
        }

        if (strcmp(section, "PLAYER_STARTS") == 0)
        {
            int count = 0;
            if (!MapIO_ReadInt(file, &count))
            {
                fclose(file);
                return false;
            }
            if (count < 0 || count > MAX_PLAYERS)
            {
                fclose(file);
                return false;
            }

            for (int i = 0; i < count; ++i)
            {
                int slot = 0;
                int tx = 0;
                int ty = 0;
                if (!MapIO_ReadInt(file, &slot) ||
                    !MapIO_ReadInt(file, &tx) ||
                    !MapIO_ReadInt(file, &ty))
                {
                    fclose(file);
                    return false;
                }
                if (!Map_AddPlayerStart(map, slot, tx, ty))
                {
                    fclose(file);
                    return false;
                }
            }
            continue;
        }

        if (strcmp(section, "RESOURCE_SPAWNS") == 0)
        {
            int count = 0;
            if (!MapIO_ReadInt(file, &count))
            {
                fclose(file);
                return false;
            }
            if (count < 0 || count > MAX_RESOURCES)
            {
                fclose(file);
                return false;
            }

            for (int i = 0; i < count; ++i)
            {
                int tx = 0;
                int ty = 0;
                int type = 0;
                int amount = 0;
                if (!MapIO_ReadInt(file, &tx) ||
                    !MapIO_ReadInt(file, &ty) ||
                    !MapIO_ReadInt(file, &type) ||
                    !MapIO_ReadInt(file, &amount))
                {
                    fclose(file);
                    return false;
                }
                if (!Map_AddResourceSpawn(map, tx, ty, type, amount))
                {
                    fclose(file);
                    return false;
                }
            }
            continue;
        }

        if (strcmp(section, "SCRIPT_OBJECTS") == 0)
        {
            int count = 0;
            if (!MapIO_ReadInt(file, &count))
            {
                fclose(file);
                return false;
            }
            if (count < 0 || count > MAX_RESOURCES)
            {
                fclose(file);
                return false;
            }

            for (int i = 0; i < count; ++i)
            {
                int tx = 0;
                int ty = 0;
                int type = 0;
                int param = 0;
                if (!MapIO_ReadInt(file, &tx) ||
                    !MapIO_ReadInt(file, &ty) ||
                    !MapIO_ReadInt(file, &type) ||
                    !MapIO_ReadInt(file, &param))
                {
                    fclose(file);
                    return false;
                }
                if (!Map_AddScriptObject(map, tx, ty, type, param))
                {
                    fclose(file);
                    return false;
                }
            }
            continue;
        }

        fclose(file);
        return false;
    }

    fclose(file);

    Map_ClearRuntimeBlockers(map);
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            map->tiles[y][x].walkable = (map->terrain_flags[y][x] & MAP_TILEFLAG_WALKABLE) != 0 ? 1 : 0;
        }
    }

    return MapIO_ValidateV1Detailed(map, NULL, 0);
}

bool MapIO_ValidateV1(const Map *map)
{
    return MapIO_ValidateV1Detailed(map, NULL, 0);
}

bool MapIO_ValidateV1Detailed(const Map *map, char *out_reason, int out_reason_size)
{
    if (!map)
    {
        MapIO_SetReason(out_reason, out_reason_size, "Map pointer is null.");
        return false;
    }

    if (map->header.version != 1)
    {
        MapIO_SetReason(out_reason, out_reason_size, "Header version must be 1.");
        return false;
    }
    if (map->header.width != MAP_WIDTH ||
        map->header.height != MAP_HEIGHT ||
        map->header.tile_size != TILE_SIZE)
    {
        MapIO_SetReason(out_reason, out_reason_size, "Header width/height/tile_size mismatch fixed runtime grid.");
        return false;
    }

    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            if (map->terrain_type[y][x] >= MAP_TERRAIN_COUNT)
            {
                MapIO_SetReason(out_reason, out_reason_size, "Terrain type is out of range.");
                return false;
            }

            // Move cost zero is invalid in v1.
            if (map->move_cost[y][x] == 0)
            {
                MapIO_SetReason(out_reason, out_reason_size, "Move cost cannot be zero.");
                return false;
            }

            // Runtime blockers are not persisted in v1 map files.
            if (map->blocked_building[y][x] != 0 ||
                map->blocked_resource[y][x] != 0)
            {
                MapIO_SetReason(out_reason, out_reason_size, "Runtime blockers must not be serialized.");
                return false;
            }
        }
    }

    for (int i = 0; i < map->player_start_count; ++i)
    {
        const MapPlayerStart *start = &map->player_starts[i];
        if (start->player_slot < 0 || start->player_slot >= MAX_PLAYERS)
        {
            MapIO_SetReason(out_reason, out_reason_size, "Player start slot out of range.");
            return false;
        }
        if (!Map_IsInside(map, start->tx, start->ty))
        {
            MapIO_SetReason(out_reason, out_reason_size, "Player start out of bounds.");
            return false;
        }
        if (!Map_IsWalkableStatic(map, start->tx, start->ty) ||
            !Map_IsBuildableStatic(map, start->tx, start->ty))
        {
            MapIO_SetReason(out_reason, out_reason_size, "Player start must be walkable and buildable.");
            return false;
        }
    }

    for (int i = 0; i < map->resource_spawn_count; ++i)
    {
        const MapResourceSpawn *spawn = &map->resource_spawns[i];
        if (!Map_IsInside(map, spawn->tx, spawn->ty))
        {
            MapIO_SetReason(out_reason, out_reason_size, "Resource spawn out of bounds.");
            return false;
        }
        if (spawn->amount <= 0)
        {
            MapIO_SetReason(out_reason, out_reason_size, "Resource amount must be positive.");
            return false;
        }
        if ((map->terrain_flags[spawn->ty][spawn->tx] & MAP_TILEFLAG_RESOURCE_ALLOWED) == 0)
        {
            MapIO_SetReason(out_reason, out_reason_size, "Resource spawn must be on resource-allowed tile.");
            return false;
        }
    }

    for (int i = 0; i < map->script_object_count; ++i)
    {
        const MapScriptObject *obj = &map->script_objects[i];
        if (!Map_IsInside(map, obj->tx, obj->ty))
        {
            MapIO_SetReason(out_reason, out_reason_size, "Script object out of bounds.");
            return false;
        }
        if (obj->type < 0 || obj->type >= MAP_SCRIPT_OBJECT_COUNT)
        {
            MapIO_SetReason(out_reason, out_reason_size, "Script object type out of range.");
            return false;
        }
    }

    // Critical spawn reachability check: all starts must be mutually reachable.
    for (int i = 0; i < map->player_start_count; ++i)
    {
        for (int j = i + 1; j < map->player_start_count; ++j)
        {
            const MapPlayerStart *a = &map->player_starts[i];
            const MapPlayerStart *b = &map->player_starts[j];
            if (!MapIO_HasStaticPath(map, a->tx, a->ty, b->tx, b->ty))
            {
                MapIO_SetReason(out_reason, out_reason_size, "Player starts are not mutually reachable.");
                return false;
            }
        }
    }

    MapIO_SetReason(out_reason, out_reason_size, "Validation OK.");
    return true;
}

int MapIO_ListMapStems(const char *dir_path, char out_stems[][MAPIO_MAP_STEM_CAP], int max_stems)
{
    if (!dir_path || !out_stems || max_stems <= 0)
    {
        return 0;
    }

    DIR *dir = opendir(dir_path);
    if (!dir)
    {
        return 0;
    }

    int count = 0;
    struct dirent *entry = NULL;
    while ((entry = readdir(dir)) != NULL)
    {
        const char *name = entry->d_name;
        size_t len = strlen(name);
        if (len <= 4)
        {
            continue;
        }
        if (strcmp(name + len - 4, ".map") != 0)
        {
            continue;
        }
        if (count >= max_stems)
        {
            break;
        }

        size_t stem_len = len - 4;
        if (stem_len >= MAPIO_MAP_STEM_CAP)
        {
            stem_len = MAPIO_MAP_STEM_CAP - 1;
        }

        memcpy(out_stems[count], name, stem_len);
        out_stems[count][stem_len] = '\0';
        count++;
    }

    closedir(dir);

    for (int i = 0; i < count - 1; ++i)
    {
        for (int j = i + 1; j < count; ++j)
        {
            if (strcmp(out_stems[i], out_stems[j]) > 0)
            {
                char tmp[MAPIO_MAP_STEM_CAP];
                strncpy(tmp, out_stems[i], sizeof(tmp) - 1);
                tmp[sizeof(tmp) - 1] = '\0';
                strncpy(out_stems[i], out_stems[j], MAPIO_MAP_STEM_CAP - 1);
                out_stems[i][MAPIO_MAP_STEM_CAP - 1] = '\0';
                strncpy(out_stems[j], tmp, MAPIO_MAP_STEM_CAP - 1);
                out_stems[j][MAPIO_MAP_STEM_CAP - 1] = '\0';
            }
        }
    }

    return count;
}
