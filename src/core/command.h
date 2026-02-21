#ifndef COMMAND_H
#define COMMAND_H

#include "unit.h"
#include "map.h"
#include "pathfinding.h"

// Issue a move command to a unit.
// Builds a path to the target tile and stores it in movement queue.
void Command_MoveUnit(
    Unit *unit,
    Map *map,
    int target_tx,
    int target_ty,
    Path *debug_out,
    bool debug_logging_enabled
);

#endif
