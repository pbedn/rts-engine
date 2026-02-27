/*
    Command issuance helpers for movement and task assignment.
*/
#include "command.h"

#include "raylib.h"

//Clears the unit's movement queue.
static void ClearMovementQueue(Unit *unit)
{
	unit->movement.count = 0;
	unit->movement.current_index = 0;
	unit->moving = false;
}

void Command_MoveUnit(
    Unit *unit,
    Map *map,
    int target_tx,
    int target_ty,
    Path *debug_out,
    bool debug_logging_enabled
)
{
	ClearMovementQueue(unit);

    Path path = (Path){0};

    bool found = Pathfinding_FindPath(map, unit->tx, unit->ty, target_tx, target_ty, &path);

    if (debug_out) *debug_out = path;  // copy even on failure; clears stale overlay

    if (!found)
    	return;

    // Copy path into movement queue
    // Skip index 0 because that is the unit's current tile

    for (int i = 1; i < path.length; ++i)
    {
    	if (unit->movement.count >= MAX_PATH_LENGTH)
    		break;

    	unit->movement.tiles[unit->movement.count][0] = path.tiles[i][0];
    	unit->movement.tiles[unit->movement.count][1] = path.tiles[i][1];

    	unit->movement.count++;
    }

    if (debug_logging_enabled)
    {
        TraceLog(LOG_INFO, "Path length: %d", path.length);
    }
}
