#include <stdio.h>
#include <string.h>
#include "map_io.h"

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

    if (!MapIO_ExpectToken(file, "TERRAIN_TYPE"))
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

    if (!MapIO_ExpectToken(file, "END"))
    {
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

    return MapIO_ValidateV1(map);
}

bool MapIO_ValidateV1(const Map *map)
{
    if (!map)
    {
        return false;
    }

    if (map->header.version != 1)
    {
        return false;
    }
    if (map->header.width != MAP_WIDTH ||
        map->header.height != MAP_HEIGHT ||
        map->header.tile_size != TILE_SIZE)
    {
        return false;
    }

    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            if (map->terrain_type[y][x] >= MAP_TERRAIN_COUNT)
            {
                return false;
            }

            // Move cost zero is invalid in v1.
            if (map->move_cost[y][x] == 0)
            {
                return false;
            }

            // Runtime blockers are not persisted in v1 map files.
            if (map->blocked_building[y][x] != 0 ||
                map->blocked_resource[y][x] != 0)
            {
                return false;
            }
        }
    }

    return true;
}
