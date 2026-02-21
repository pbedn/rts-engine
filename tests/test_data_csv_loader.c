#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/data/data_catalog.h"
#include "../src/data/data_csv_loader.h"

static void test_csv_loader_reads_repo_tables(void)
{
    DataCatalog catalog;
    DataCatalog_Reset(&catalog);

    char error[128] = {0};
    assert(DataCsv_LoadUnits("data/units.csv", &catalog, error, (int)sizeof(error)));
    assert(DataCsv_LoadBuildings("data/buildings.csv", &catalog, error, (int)sizeof(error)));
    assert(DataCsv_LoadTechnologies("data/technologies.csv", &catalog, error, (int)sizeof(error)));

    assert(catalog.has_unit[UNIT_TYPE_VILLAGER]);
    assert(catalog.units[UNIT_TYPE_VILLAGER].max_health == 100);
    assert(catalog.units[UNIT_TYPE_VILLAGER].train_cost.food == 50);

    assert(catalog.has_building[BUILDING_TYPE_TOWN_CENTER]);
    assert(catalog.buildings[BUILDING_TYPE_STORAGE_PIT].min_age == 2);

    assert(catalog.has_technology[TECHNOLOGY_LOGISTICS]);
    assert(catalog.technologies[TECHNOLOGY_PACK_FRAMES].carry_capacity_bonus == 8);
}

static void test_csv_loader_rejects_unknown_id(void)
{
    const char *path = "/tmp/rts_bad_units.csv";
    FILE *file = fopen(path, "w");
    assert(file != NULL);

    fprintf(file, "id,name,population_cost,max_health,attack_damage,attack_range_tiles,attack_cooldown_seconds,train_time_seconds,cost_food,cost_wood,cost_stone,cost_gold\n");
    fprintf(file, "bad_unit,Bad,1,10,1,1,1.0,1.0,1,0,0,0\n");
    fclose(file);

    DataCatalog catalog;
    DataCatalog_Reset(&catalog);

    char error[128] = {0};
    assert(!DataCsv_LoadUnits(path, &catalog, error, (int)sizeof(error)));
    assert(strstr(error, "unknown unit id") != NULL);
}

void Test_DataCsvLoader_Run(void)
{
    test_csv_loader_reads_repo_tables();
    test_csv_loader_rejects_unknown_id();
}
