/* Runtime loading and access for gameplay data catalog. */

#include "data_runtime.h"

#include <stdio.h>
#include <string.h>
#include "data_csv_loader.h"
#include "data_toml_loader.h"
#include "data_validation.h"

static DataCatalog g_catalog;
static bool g_loaded = false;

static void DataRuntime_BuildPath(char *out, int out_cap, const char *dir, const char *name);

bool DataRuntime_LoadFromDirectory(const char *dir, char *error, int error_cap)
{
    if (!dir)
    {
        if (error && error_cap > 0)
        {
            snprintf(error, (size_t)error_cap, "data runtime: null dir");
        }
        return false;
    }

    DataCatalog catalog;
    DataCatalog_Reset(&catalog);

    char path[256];
    char parse_error[256] = {0};

    DataRuntime_BuildPath(path, (int)sizeof(path), dir, "units.csv");
    if (!DataCsv_LoadUnits(path, &catalog, parse_error, (int)sizeof(parse_error)))
    {
        if (error && error_cap > 0)
        {
            snprintf(error, (size_t)error_cap, "data runtime: %s", parse_error);
        }
        return false;
    }

    DataRuntime_BuildPath(path, (int)sizeof(path), dir, "buildings.csv");
    if (!DataCsv_LoadBuildings(path, &catalog, parse_error, (int)sizeof(parse_error)))
    {
        if (error && error_cap > 0)
        {
            snprintf(error, (size_t)error_cap, "data runtime: %s", parse_error);
        }
        return false;
    }

    DataRuntime_BuildPath(path, (int)sizeof(path), dir, "technologies.csv");
    if (!DataCsv_LoadTechnologies(path, &catalog, parse_error, (int)sizeof(parse_error)))
    {
        if (error && error_cap > 0)
        {
            snprintf(error, (size_t)error_cap, "data runtime: %s", parse_error);
        }
        return false;
    }

    DataRuntime_BuildPath(path, (int)sizeof(path), dir, "game_rules.toml");
    if (!DataToml_LoadGameRules(path, &catalog, parse_error, (int)sizeof(parse_error)))
    {
        if (error && error_cap > 0)
        {
            snprintf(error, (size_t)error_cap, "data runtime: %s", parse_error);
        }
        return false;
    }

    if (!DataValidation_ValidateCatalog(&catalog, parse_error, (int)sizeof(parse_error)))
    {
        if (error && error_cap > 0)
        {
            snprintf(error, (size_t)error_cap, "data runtime: %s", parse_error);
        }
        return false;
    }

    g_catalog = catalog;
    g_loaded = true;
    if (error && error_cap > 0)
    {
        error[0] = '\0';
    }
    return true;
}

const DataCatalog *DataRuntime_GetCatalog(void)
{
    return g_loaded ? &g_catalog : NULL;
}

const GameRulesData *DataRuntime_GetGameRules(void)
{
    return g_loaded ? &g_catalog.rules : NULL;
}

bool DataRuntime_IsLoaded(void)
{
    return g_loaded;
}

void DataRuntime_ResetForTests(void)
{
    g_loaded = false;
    DataCatalog_Reset(&g_catalog);
}

static void DataRuntime_BuildPath(char *out, int out_cap, const char *dir, const char *name)
{
    if (!out || out_cap <= 0)
    {
        return;
    }
    snprintf(out, (size_t)out_cap, "%s/%s", dir, name);
}
