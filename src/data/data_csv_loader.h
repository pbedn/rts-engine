#ifndef DATA_CSV_LOADER_H
#define DATA_CSV_LOADER_H

#include <stdbool.h>

#include "data_catalog.h"

/*
    CSV loaders for tabular balance data.

    Format constraints (intentional for simple deterministic parsing):
    - no quoted fields
    - comma-delimited
    - first non-empty line is the header and must match exactly
    - lines starting with '#' are comments
*/

bool DataCsv_LoadUnits(const char *path, DataCatalog *catalog, char *error, int error_cap);
bool DataCsv_LoadBuildings(const char *path, DataCatalog *catalog, char *error, int error_cap);
bool DataCsv_LoadTechnologies(const char *path, DataCatalog *catalog, char *error, int error_cap);

#endif
