#ifndef DATA_VALIDATION_H
#define DATA_VALIDATION_H

#include <stdbool.h>

#include "data_catalog.h"

/* Cross-table semantic validation for loaded gameplay data. */
bool DataValidation_ValidateCatalog(const DataCatalog *catalog, char *error, int error_cap);

#endif
