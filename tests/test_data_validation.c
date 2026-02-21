#include <assert.h>
#include <string.h>

#include "../src/data/data_catalog.h"
#include "../src/data/data_csv_loader.h"
#include "../src/data/data_toml_loader.h"
#include "../src/data/data_validation.h"

static void test_data_validation_accepts_repo_data(void)
{
    DataCatalog catalog;
    DataCatalog_Reset(&catalog);

    char error[128] = {0};
    assert(DataCsv_LoadUnits("data/units.csv", &catalog, error, (int)sizeof(error)));
    assert(DataCsv_LoadBuildings("data/buildings.csv", &catalog, error, (int)sizeof(error)));
    assert(DataCsv_LoadTechnologies("data/technologies.csv", &catalog, error, (int)sizeof(error)));
    assert(DataToml_LoadGameRules("data/game_rules.toml", &catalog, error, (int)sizeof(error)));

    assert(DataValidation_ValidateCatalog(&catalog, error, (int)sizeof(error)));
}

static void test_data_validation_rejects_missing_technology_row(void)
{
    DataCatalog catalog;
    DataCatalog_Reset(&catalog);

    char error[128] = {0};
    assert(DataCsv_LoadUnits("data/units.csv", &catalog, error, (int)sizeof(error)));
    assert(DataCsv_LoadBuildings("data/buildings.csv", &catalog, error, (int)sizeof(error)));
    assert(DataCsv_LoadTechnologies("data/technologies.csv", &catalog, error, (int)sizeof(error)));
    assert(DataToml_LoadGameRules("data/game_rules.toml", &catalog, error, (int)sizeof(error)));

    catalog.has_technology[TECHNOLOGY_PACK_FRAMES] = false;
    assert(!DataValidation_ValidateCatalog(&catalog, error, (int)sizeof(error)));
    assert(strstr(error, "missing row") != NULL);
}

void Test_DataValidation_Run(void)
{
    test_data_validation_accepts_repo_data();
    test_data_validation_rejects_missing_technology_row();
}
