#ifndef DATA_IDS_H
#define DATA_IDS_H

#include <stdbool.h>

#include "../core/unit.h"
#include "../core/building.h"
#include "../core/player.h"

/* String <-> enum conversions for flat data files. */

bool Data_ParseUnitType(const char *text, UnitType *out_type);
bool Data_ParseBuildingType(const char *text, BuildingType *out_type);
bool Data_ParseTechnologyType(const char *text, TechnologyType *out_type);

#endif
