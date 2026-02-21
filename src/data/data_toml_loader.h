#ifndef DATA_TOML_LOADER_H
#define DATA_TOML_LOADER_H

#include <stdbool.h>

#include "data_catalog.h"

/* Loads global/non-tabular gameplay settings from TOML. */
bool DataToml_LoadGameRules(const char *path, DataCatalog *catalog, char *error, int error_cap);

#endif
