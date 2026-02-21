/*
    Data catalog storage.

    Keeps all loaded gameplay definitions in one deterministic in-memory block.
*/

#include <string.h>
#include "data_catalog.h"

void DataCatalog_Reset(DataCatalog *catalog)
{
    if (!catalog)
    {
        return;
    }

    memset(catalog, 0, sizeof(*catalog));
}
