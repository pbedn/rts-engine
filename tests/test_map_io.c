#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "test_common.h"
#include "../src/core/map_io.h"

static void test_map_v1_save_load_roundtrip_preserves_static_layers(void)
{
    const char *path = "/tmp/rts_map_v1_roundtrip.map";

    Map source;
    make_empty_map(&source);
    source.header.seed = 4242;
    strcpy(source.header.name, "roundtrip_meta");
    source.header.rule_flags = MAP_RULE_NO_RUSH;

    Map_SetTerrainType(&source, 2, 3, MAP_TERRAIN_DIRT);
    Map_SetTerrainFlags(&source, 2, 3, MAP_TILEFLAG_WALKABLE | MAP_TILEFLAG_RESOURCE_ALLOWED);
    Map_SetMoveCost(&source, 2, 3, 4);
    Map_SetRegionId(&source, 2, 3, 7);

    Map_SetTerrainType(&source, 9, 5, MAP_TERRAIN_WATER);
    Map_SetRegionId(&source, 9, 5, 11);
    Map_SetTerrainFlags(&source, 9, 5, MAP_TILEFLAG_RESOURCE_ALLOWED);

    // Runtime blockers must not be serialized in v1.
    Map_SetBuildingBlocked(&source, 2, 3, true);
    Map_SetResourceBlocked(&source, 9, 5, true);
    assert(Map_AddPlayerStart(&source, 0, 1, 1));
    assert(Map_AddPlayerStart(&source, 1, 12, 10));
    assert(Map_AddResourceSpawn(&source, 9, 5, 3, 150));
    assert(Map_AddScriptObject(&source, 4, 4, MAP_SCRIPT_OBJECT_WAYPOINT, 9));

    assert(MapIO_SaveV1(&source, path));

    Map loaded;
    assert(MapIO_LoadV1(&loaded, path));
    assert(MapIO_ValidateV1(&loaded));

    assert(loaded.header.version == 1);
    assert(loaded.header.width == MAP_WIDTH);
    assert(loaded.header.height == MAP_HEIGHT);
    assert(loaded.header.tile_size == TILE_SIZE);
    assert(loaded.header.seed == 4242);
    assert(loaded.player_start_count == 2);
    assert(loaded.resource_spawn_count == 1);
    assert(loaded.script_object_count == 1);
    assert(strcmp(loaded.header.name, "roundtrip_meta") == 0);
    assert(loaded.header.rule_flags == MAP_RULE_NO_RUSH);

    assert(loaded.terrain_type[3][2] == MAP_TERRAIN_DIRT);
    assert(loaded.terrain_flags[3][2] == (MAP_TILEFLAG_WALKABLE | MAP_TILEFLAG_RESOURCE_ALLOWED));
    assert(loaded.move_cost[3][2] == 4);
    assert(loaded.region_id[3][2] == 7);

    assert(loaded.terrain_type[5][9] == MAP_TERRAIN_WATER);
    assert(loaded.region_id[5][9] == 11);

    assert(!Map_IsBlockedRuntime(&loaded, 2, 3));
    assert(!Map_IsBlockedRuntime(&loaded, 9, 5));
    assert(loaded.script_objects[0].tx == 4);
    assert(loaded.script_objects[0].type == MAP_SCRIPT_OBJECT_WAYPOINT);
    assert(loaded.script_objects[0].param == 9);
}

static void test_map_v1_load_rejects_invalid_header_dimensions(void)
{
    const char *path = "/tmp/rts_map_v1_invalid_dimensions.map";
    FILE *file = fopen(path, "w");
    assert(file != NULL);

    fprintf(file, "RTSMAP_V1\n");
    fprintf(file, "VERSION 1\n");
    fprintf(file, "WIDTH 1\n");
    fprintf(file, "HEIGHT 1\n");
    fprintf(file, "TILE_SIZE %d\n", TILE_SIZE);
    fprintf(file, "SEED 0\n");

    fprintf(file, "TERRAIN_TYPE\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "0 ");
        }
        fprintf(file, "\n");
    }

    fprintf(file, "TERRAIN_FLAGS\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "%u ", (unsigned int)(MAP_TILEFLAG_WALKABLE | MAP_TILEFLAG_BUILDABLE));
        }
        fprintf(file, "\n");
    }

    fprintf(file, "MOVE_COST\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "1 ");
        }
        fprintf(file, "\n");
    }

    fprintf(file, "REGION_ID\n");
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            fprintf(file, "-1 ");
        }
        fprintf(file, "\n");
    }

    fprintf(file, "END\n");
    fclose(file);

    Map map;
    assert(!MapIO_LoadV1(&map, path));
}

static void test_map_v1_validation_rejects_invalid_cell_data(void)
{
    Map map;
    make_empty_map(&map);
    assert(MapIO_ValidateV1(&map));

    map.terrain_type[0][0] = MAP_TERRAIN_COUNT;
    assert(!MapIO_ValidateV1(&map));

    make_empty_map(&map);
    map.move_cost[0][0] = 0;
    assert(!MapIO_ValidateV1(&map));
}

static void test_map_v1_validation_rejects_unreachable_player_starts(void)
{
    Map map;
    make_empty_map(&map);

    assert(Map_AddPlayerStart(&map, 0, 1, 1));
    assert(Map_AddPlayerStart(&map, 1, 8, 1));
    assert(MapIO_ValidateV1(&map));

    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        Map_SetTerrainFlags(&map, 4, y, MAP_TILEFLAG_BUILDABLE | MAP_TILEFLAG_RESOURCE_ALLOWED);
    }

    assert(!MapIO_ValidateV1(&map));
}

static void test_map_v1_detailed_validation_returns_reason(void)
{
    Map map;
    make_empty_map(&map);
    map.move_cost[0][0] = 0;

    char reason[128] = {0};
    assert(!MapIO_ValidateV1Detailed(&map, reason, (int)sizeof(reason)));
    assert(strstr(reason, "Move cost") != NULL);
}

static void test_map_list_returns_sorted_map_stems_only(void)
{
    const char *dir = "/tmp/rts_map_list_test";
    mkdir(dir, 0700);

    const char *alpha = "/tmp/rts_map_list_test/alpha.map";
    const char *zeta = "/tmp/rts_map_list_test/zeta.map";
    const char *beta = "/tmp/rts_map_list_test/beta.map";
    const char *txt = "/tmp/rts_map_list_test/readme.txt";

    FILE *f = fopen(alpha, "w"); assert(f != NULL); fclose(f);
    f = fopen(zeta, "w"); assert(f != NULL); fclose(f);
    f = fopen(beta, "w"); assert(f != NULL); fclose(f);
    f = fopen(txt, "w"); assert(f != NULL); fclose(f);

    char stems[8][MAPIO_MAP_STEM_CAP] = {{0}};
    int count = MapIO_ListMapStems(dir, stems, 8);
    assert(count == 3);
    assert(strcmp(stems[0], "alpha") == 0);
    assert(strcmp(stems[1], "beta") == 0);
    assert(strcmp(stems[2], "zeta") == 0);

    unlink(alpha);
    unlink(beta);
    unlink(zeta);
    unlink(txt);
    rmdir(dir);
}

void Test_MapIO_Run(void)
{
    test_map_v1_save_load_roundtrip_preserves_static_layers();
    test_map_v1_load_rejects_invalid_header_dimensions();
    test_map_v1_validation_rejects_invalid_cell_data();
    test_map_v1_validation_rejects_unreachable_player_starts();
    test_map_v1_detailed_validation_returns_reason();
    test_map_list_returns_sorted_map_stems_only();
}
