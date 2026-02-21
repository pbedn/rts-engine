#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/data/data_catalog.h"
#include "../src/data/data_toml_loader.h"

static void test_toml_loader_reads_repo_rules(void)
{
    DataCatalog catalog;
    DataCatalog_Reset(&catalog);

    char error[128] = {0};
    assert(DataToml_LoadGameRules("data/game_rules.toml", &catalog, error, (int)sizeof(error)));
    assert(catalog.has_rules);
    assert(catalog.rules.max_steps_per_frame == 8);
    assert(catalog.rules.unit_carry_capacity == 30);
    assert(catalog.rules.gather_per_cycle[RESOURCE_TYPE_WOOD] == 10);
    assert(catalog.rules.age_up_cost_by_age[PLAYER_AGE_2].stone == 50);
}

static void test_toml_loader_rejects_missing_keys(void)
{
    const char *path = "/tmp/rts_bad_rules.toml";
    FILE *file = fopen(path, "w");
    assert(file != NULL);

    fprintf(file, "[simulation]\n");
    fprintf(file, "fixed_dt_seconds = 0.033\n");
    fclose(file);

    DataCatalog catalog;
    DataCatalog_Reset(&catalog);

    char error[128] = {0};
    assert(!DataToml_LoadGameRules(path, &catalog, error, (int)sizeof(error)));
    assert(strstr(error, "missing required keys") != NULL);
}

void Test_DataTomlLoader_Run(void)
{
    test_toml_loader_reads_repo_rules();
    test_toml_loader_rejects_missing_keys();
}
