#ifndef DATA_RUNTIME_H
#define DATA_RUNTIME_H

#include <stdbool.h>

#include "data_catalog.h"

/*
    Runtime data access facade.

    Loads CSV/TOML files into a shared catalog and exposes read-only access
    for simulation systems.
*/

bool DataRuntime_LoadFromDirectory(const char *dir, char *error, int error_cap);
const DataCatalog *DataRuntime_GetCatalog(void);
const GameRulesData *DataRuntime_GetGameRules(void);
bool DataRuntime_IsLoaded(void);

/* Test hook to reset loader state between deterministic test cases. */
void DataRuntime_ResetForTests(void);

#endif
